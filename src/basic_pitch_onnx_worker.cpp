#include "basic_pitch_onnx_worker.hpp"

#include <algorithm>
#include <chrono>

namespace mao {

BasicPitchOnnxWorker::BasicPitchOnnxWorker(std::string runtime_library_path, std::string model_path)
	: runtime_library_path_(std::move(runtime_library_path)), model_path_(std::move(model_path))
{
}

BasicPitchOnnxWorker::~BasicPitchOnnxWorker()
{
	stop();
}

bool BasicPitchOnnxWorker::start()
{
	std::lock_guard<std::mutex> lifecycle_lock(lifecycle_mutex_);
	std::unique_lock<std::mutex> lock(mutex_);
	if (running_)
		return true;
	if (worker_.joinable()) {
		lock.unlock();
		worker_.join();
		lock.lock();
	}
	if (runtime_library_path_.empty() || model_path_.empty()) {
		last_error_ = "runtime library and model paths are required";
		return false;
	}
	stop_requested_ = false;
	reset_context_locked();
	last_error_.clear();
	running_ = true;
	worker_ = std::thread(&BasicPitchOnnxWorker::run, this);
	return true;
}

void BasicPitchOnnxWorker::stop()
{
	std::lock_guard<std::mutex> lifecycle_lock(lifecycle_mutex_);
	{
		std::lock_guard<std::mutex> lock(mutex_);
		if (!running_ && !worker_.joinable())
			return;
		if (running_)
			stop_requested_ = true;
	}
	condition_.notify_all();
	if (worker_.joinable())
		worker_.join();
	std::lock_guard<std::mutex> lock(mutex_);
	running_ = false;
	stop_requested_ = false;
}

void BasicPitchOnnxWorker::reset_context_locked()
{
	latest_ = {};
	result_sequence_ = 0;
	processed_sequence_ = pending_sequence_;
	first_valid_sequence_ = pending_sequence_ + 1;
}

void BasicPitchOnnxWorker::reset_context()
{
	{
		std::lock_guard<std::mutex> lock(mutex_);
		reset_context_locked();
	}
	condition_.notify_all();
}

bool BasicPitchOnnxWorker::submit(const float *waveform, std::size_t count, uint64_t *sequence)
{
	if (!waveform || count != BasicPitchOnnxRuntime::kInputSamples)
		return false;
	{
		std::lock_guard<std::mutex> lock(mutex_);
		if (!running_ || stop_requested_)
			return false;
		if (pending_sequence_ > processed_sequence_ && pending_sequence_ != in_flight_sequence_)
			++superseded_submissions_;
		std::copy(waveform, waveform + count, pending_.begin());
		++pending_sequence_;
		if (sequence)
			*sequence = pending_sequence_;
	}
	condition_.notify_one();
	return true;
}

bool BasicPitchOnnxWorker::wait_for_result(uint32_t timeout_ms)
{
	std::unique_lock<std::mutex> lock(mutex_);
	const uint64_t sequence = pending_sequence_;
	condition_.wait_for(lock, std::chrono::milliseconds(timeout_ms), [this, sequence] {
		return sequence < first_valid_sequence_ || result_sequence_ >= sequence ||
		       processed_sequence_ >= sequence || !running_;
	});
	return sequence >= first_valid_sequence_ && result_sequence_ >= sequence;
}

bool BasicPitchOnnxWorker::wait_for_result(uint64_t sequence, uint32_t timeout_ms)
{
	std::unique_lock<std::mutex> lock(mutex_);
	condition_.wait_for(lock, std::chrono::milliseconds(timeout_ms), [this, sequence] {
		return sequence < first_valid_sequence_ || result_sequence_ >= sequence ||
		       processed_sequence_ >= sequence || !running_;
	});
	return sequence >= first_valid_sequence_ && result_sequence_ >= sequence;
}

bool BasicPitchOnnxWorker::copy_latest(BasicPitchCausalNotes &notes, uint64_t *sequence) const
{
	std::lock_guard<std::mutex> lock(mutex_);
	if (result_sequence_ == 0 || result_sequence_ < first_valid_sequence_)
		return false;
	notes = latest_;
	if (sequence)
		*sequence = result_sequence_;
	return true;
}

BasicPitchOnnxWorker::Stats BasicPitchOnnxWorker::stats() const
{
	std::lock_guard<std::mutex> lock(mutex_);
	Stats result;
	if (running_ && !stop_requested_ && pending_sequence_ > processed_sequence_ &&
	    pending_sequence_ != in_flight_sequence_)
		result.pending_sequence = pending_sequence_;
	result.in_flight_sequence = in_flight_sequence_;
	result.superseded_submissions = superseded_submissions_;
	result.discarded_results = discarded_results_;
	result.result_sequence = result_sequence_;
	return result;
}

std::string BasicPitchOnnxWorker::last_error() const
{
	std::lock_guard<std::mutex> lock(mutex_);
	return last_error_;
}

void BasicPitchOnnxWorker::run()
{
	BasicPitchOnnxRuntime runtime;
	if (!runtime.load(runtime_library_path_.c_str(), model_path_.c_str())) {
		std::lock_guard<std::mutex> lock(mutex_);
		last_error_ = runtime.last_error();
		running_ = false;
		condition_.notify_all();
		return;
	}
	condition_.notify_all();

	BasicPitchOnnxDecoder decoder;
	for (;;) {
		std::array<float, BasicPitchOnnxRuntime::kInputSamples> waveform = {};
		uint64_t sequence = 0;
		{
			std::unique_lock<std::mutex> lock(mutex_);
			condition_.wait(lock, [this] { return stop_requested_ || pending_sequence_ > processed_sequence_; });
			if (stop_requested_)
				break;
			waveform = pending_;
			sequence = pending_sequence_;
			in_flight_sequence_ = sequence;
		}
		BasicPitchOnnxOutput output;
		if (!runtime.infer(waveform.data(), waveform.size(), output)) {
			std::lock_guard<std::mutex> lock(mutex_);
			if (sequence >= first_valid_sequence_ && sequence == pending_sequence_)
				last_error_ = runtime.last_error();
			processed_sequence_ = std::max(processed_sequence_, sequence);
			in_flight_sequence_ = 0;
			condition_.notify_all();
			continue;
		}
		const BasicPitchCausalNotes notes = decoder.decode(output);
		{
			std::lock_guard<std::mutex> lock(mutex_);
			processed_sequence_ = std::max(processed_sequence_, sequence);
			in_flight_sequence_ = 0;
			if (sequence >= first_valid_sequence_ && sequence == pending_sequence_) {
				latest_ = notes;
				result_sequence_ = sequence;
				last_error_.clear();
			} else {
				++discarded_results_;
			}
		}
		condition_.notify_all();
	}
	{
		std::lock_guard<std::mutex> lock(mutex_);
		running_ = false;
	}
	condition_.notify_all();
}

} // namespace mao

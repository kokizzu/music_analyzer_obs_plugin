#include "basic_pitch_onnx_worker.hpp"

#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

static bool wait_for_worker_error(mao::BasicPitchOnnxWorker &worker)
{
	for (int attempt = 0; attempt < 100; ++attempt) {
		if (!worker.last_error().empty())
			return true;
		std::this_thread::sleep_for(std::chrono::milliseconds(10));
	}
	return !worker.last_error().empty();
}

int main(int argc, char **argv)
{
	if (argc != 3) {
		std::fprintf(stderr, "usage: basic_pitch_onnx_worker_tests ONNXRUNTIME_LIBRARY BASIC_PITCH_MODEL\n");
		return 2;
	}
	{
		mao::BasicPitchOnnxWorker failed_worker(std::string(argv[1]) + ".missing-worker-test", argv[2]);
		std::vector<float> failed_waveform(mao::BasicPitchOnnxRuntime::kInputSamples, 0.0f);
		uint64_t failed_sequence = 0;
		if (!failed_worker.start()) {
			std::fprintf(stderr, "worker did not start its asynchronous load attempt\n");
			return 1;
		}
		const bool submitted_during_startup =
			failed_worker.submit(failed_waveform.data(), failed_waveform.size(), &failed_sequence);
		if (!wait_for_worker_error(failed_worker)) {
			std::fprintf(stderr, "worker startup failure was not reported\n");
			failed_worker.stop();
			return 1;
		}
		if (submitted_during_startup && failed_worker.wait_for_result(failed_sequence, 20)) {
			std::fprintf(stderr, "failed inference was reported as a result\n");
			failed_worker.stop();
			return 1;
		}
		if (failed_worker.wait_for_result(20)) {
			std::fprintf(stderr, "failed worker reported a result without inference output\n");
			failed_worker.stop();
			return 1;
		}
		if (failed_worker.submit(failed_waveform.data(), failed_waveform.size())) {
			std::fprintf(stderr, "failed worker accepted an inference request\n");
			failed_worker.stop();
			return 1;
		}
		failed_worker.stop();
		if (!failed_worker.start() || !wait_for_worker_error(failed_worker)) {
			std::fprintf(stderr, "worker could not restart after a failed load\n");
			failed_worker.stop();
			return 1;
		}
		failed_worker.stop();
	}
	mao::BasicPitchOnnxWorker worker(argv[1], argv[2]);
	if (!worker.start()) {
		std::fprintf(stderr, "worker start failed: %s\n", worker.last_error().c_str());
		return 1;
	}
	std::vector<float> waveform(mao::BasicPitchOnnxRuntime::kInputSamples, 0.0f);
	uint64_t first_sequence = 0;
	if (!worker.submit(waveform.data(), waveform.size(), &first_sequence) ||
	    !worker.wait_for_result(first_sequence, 5000)) {
		std::fprintf(stderr, "worker did not publish an inference result: %s\n", worker.last_error().c_str());
		return 1;
	}
	mao::BasicPitchCausalNotes notes;
	uint64_t sequence = 0;
	if (!worker.copy_latest(notes, &sequence) || sequence != first_sequence) {
		std::fprintf(stderr, "worker result sequence is invalid\n");
		return 1;
	}
	float peak = 0.0f;
	for (float confidence : notes.confidence)
		peak = confidence > peak ? confidence : peak;
	if (peak > 1.0e-6f) {
		std::fprintf(stderr, "zero waveform produced a causal note confidence\n");
		return 1;
	}
	uint64_t second_sequence = 0;
	if (!worker.submit(waveform.data(), waveform.size(), &second_sequence) ||
	    second_sequence <= first_sequence || !worker.wait_for_result(second_sequence, 5000) ||
	    !worker.copy_latest(notes, &sequence) || sequence < second_sequence) {
		std::fprintf(stderr, "worker returned a stale result for a later request: %s\n", worker.last_error().c_str());
		return 1;
	}
	worker.stop();
	if (!worker.start()) {
		std::fprintf(stderr, "worker restart failed\n");
		return 1;
	}
	if (worker.copy_latest(notes, &sequence)) {
		std::fprintf(stderr, "worker restart exposed the previous context's model result\n");
		return 1;
	}
	uint64_t restarted_sequence = 0;
	if (!worker.submit(waveform.data(), waveform.size(), &restarted_sequence) ||
	    restarted_sequence <= second_sequence || !worker.wait_for_result(restarted_sequence, 5000) ||
	    !worker.copy_latest(notes, &sequence) || sequence < restarted_sequence) {
		std::fprintf(stderr, "worker restart failed to publish a fresh monotonic result\n");
		return 1;
	}
	worker.reset_context();
	if (worker.copy_latest(notes) || worker.wait_for_result(restarted_sequence, 1)) {
		std::fprintf(stderr, "context reset retained or accepted an old result\n");
		return 1;
	}
	uint64_t canceled_sequence = 0, fresh_sequence = 0;
	if (!worker.submit(waveform.data(), waveform.size(), &canceled_sequence)) return 1;
	worker.reset_context();
	if (!worker.submit(waveform.data(), waveform.size(), &fresh_sequence) ||
	    fresh_sequence <= canceled_sequence || worker.wait_for_result(canceled_sequence, 1)) {
		std::fprintf(stderr, "invalidated request was accepted in a later context\n");
		return 1;
	}
	bool fresh = false;
	for (int attempt = 0; attempt < 500; ++attempt) {
		worker.wait_for_result(fresh_sequence, 10);
		if (!worker.copy_latest(notes, &sequence)) continue;
		if (sequence < fresh_sequence) {
			std::fprintf(stderr, "old inference published after context reset\n");
			return 1;
		}
		fresh = true;
		break;
	}
	if (!fresh) {
		std::fprintf(stderr, "fresh context failed to publish a result\n");
		return 1;
	}
	worker.stop();
	std::printf("basic_pitch_onnx_worker: sequence=%llu peak=%.2f\n",
		    static_cast<unsigned long long>(sequence), peak);
	return 0;
}

#include "basic_pitch_onnx_worker.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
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

static bool wait_for_worker_inference(mao::BasicPitchOnnxWorker &worker, uint64_t sequence)
{
	for (int attempt = 0; attempt < 500; ++attempt) {
		if (worker.stats().in_flight_sequence == sequence)
			return true;
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
	}
	return false;
}

static uint64_t process_peak_rss_kib()
{
#if defined(__linux__)
	std::ifstream status("/proc/self/status");
	for (std::string line; std::getline(status, line);) {
		if (line.compare(0, 6, "VmHWM:") != 0)
			continue;
		std::istringstream fields(line.substr(6));
		uint64_t value = 0;
		fields >> value;
		return value;
	}
#endif
	return 0;
}

static double percentile_ms(const std::vector<double> &sorted, double fraction)
{
	if (sorted.empty())
		return 0.0;
	const auto index = static_cast<std::size_t>(std::ceil(sorted.size() * fraction)) - 1;
	return sorted[std::min(index, sorted.size() - 1)];
}

static bool stress_concurrent_lifecycle(const std::string &runtime_library, const std::string &model,
					const std::vector<float> &waveform, uint32_t producer_iterations,
					uint32_t stop_start_cycles, bool collect_soak_metrics)
{
	mao::BasicPitchOnnxWorker worker(runtime_library, model);
	if (!worker.start())
		return false;
	uint64_t startup_sequence = 0;
	if (!worker.submit(waveform.data(), waveform.size(), &startup_sequence) ||
	    !wait_for_worker_inference(worker, startup_sequence)) {
		std::fprintf(stderr, "worker stress could not seed an in-flight inference\n");
		worker.stop();
		return false;
	}
	const uint64_t rss_baseline_kib = collect_soak_metrics ? process_peak_rss_kib() : 0;
	uint64_t rss_peak_kib = rss_baseline_kib;
	std::atomic<bool> failed{false};
	std::atomic<uint32_t> accepted_submissions{0};
	auto submit_and_observe = [&](uint32_t seed) {
		mao::BasicPitchCausalNotes notes;
		uint64_t previous_sequence = 0;
		for (uint32_t i = 0; i < producer_iterations; ++i) {
			uint64_t sequence = 0;
			if (worker.submit(waveform.data(), waveform.size(), &sequence)) {
				if (sequence <= previous_sequence)
					failed.store(true, std::memory_order_relaxed);
				previous_sequence = sequence;
				accepted_submissions.fetch_add(1, std::memory_order_relaxed);
			}
			if ((i + seed) % 11 == 0)
				worker.reset_context();
			(void)worker.stats();
			(void)worker.copy_latest(notes);
			if (collect_soak_metrics)
				std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
	};
	std::thread first_producer(submit_and_observe, 0);
	std::thread second_producer(submit_and_observe, 5);
	std::thread lifecycle_controller([&]() {
		for (uint32_t i = 0; i < stop_start_cycles; ++i) {
			worker.stop();
			if (!worker.start()) {
				failed.store(true, std::memory_order_relaxed);
				return;
			}
			if (collect_soak_metrics && i % 4 == 0)
				rss_peak_kib = std::max(rss_peak_kib, process_peak_rss_kib());
		}
	});
	first_producer.join();
	second_producer.join();
	lifecycle_controller.join();
	if (failed.load(std::memory_order_relaxed) || accepted_submissions.load(std::memory_order_relaxed) == 0) {
		std::fprintf(stderr, "concurrent worker lifecycle stress failed\n");
		worker.stop();
		return false;
	}
	uint64_t final_sequence = 0;
	const auto final_submit_started = std::chrono::steady_clock::now();
	if (!worker.submit(waveform.data(), waveform.size(), &final_sequence) ||
	    !worker.wait_for_result(final_sequence, 10000)) {
		std::fprintf(stderr, "worker did not settle after concurrent reset/stop/start stress: %s\n",
			     worker.last_error().c_str());
		worker.stop();
		return false;
	}
	mao::BasicPitchCausalNotes notes;
	uint64_t result_sequence = 0;
	const bool fresh_result = worker.copy_latest(notes, &result_sequence) && result_sequence >= final_sequence;
	std::vector<double> result_latency_ms;
	if (collect_soak_metrics && fresh_result) {
		result_latency_ms.push_back(std::chrono::duration<double, std::milli>(
					    std::chrono::steady_clock::now() - final_submit_started)
					    .count());
		for (uint32_t i = 0; i < stop_start_cycles; ++i) {
			worker.reset_context();
			uint64_t sequence = 0;
			const auto begin = std::chrono::steady_clock::now();
			if (!worker.submit(waveform.data(), waveform.size(), &sequence) ||
			    !worker.wait_for_result(sequence, 10000) || !worker.copy_latest(notes, &result_sequence) ||
			    result_sequence < sequence) {
				std::fprintf(stderr, "worker soak failed to publish a fresh result in latency round %u: %s\n",
					     i, worker.last_error().c_str());
				worker.stop();
				return false;
			}
			const auto end = std::chrono::steady_clock::now();
			result_latency_ms.push_back(std::chrono::duration<double, std::milli>(end - begin).count());
			rss_peak_kib = std::max(rss_peak_kib, process_peak_rss_kib());
		}
	}
	if (collect_soak_metrics)
		rss_peak_kib = std::max(rss_peak_kib, process_peak_rss_kib());
	worker.stop();
	if (!fresh_result)
		std::fprintf(stderr, "worker exposed stale output after concurrent lifecycle stress\n");
	else if (collect_soak_metrics)
		std::printf("basic_pitch_onnx_worker_lifecycle_stress: producer_threads=2 accepted=%u stop_start_cycles=%u "
			    "producer_iterations=%u fresh_result=pass\n",
			    accepted_submissions.load(std::memory_order_relaxed), stop_start_cycles, producer_iterations);
	else
		std::printf("basic_pitch_onnx_worker_lifecycle_stress: producer_threads=2 accepted=%u stop_start_cycles=%u "
			    "fresh_result=pass\n",
			    accepted_submissions.load(std::memory_order_relaxed), stop_start_cycles);
	if (collect_soak_metrics && fresh_result) {
		for (double latency : result_latency_ms) {
			if (!std::isfinite(latency) || latency < 0.0) {
				std::fprintf(stderr, "worker soak measured invalid completion latency\n");
				return false;
			}
		}
		std::sort(result_latency_ms.begin(), result_latency_ms.end());
		const uint64_t rss_growth_kib = rss_peak_kib >= rss_baseline_kib ? rss_peak_kib - rss_baseline_kib : 0;
		if (rss_baseline_kib != 0 && rss_growth_kib > 96 * 1024) {
			std::fprintf(stderr, "worker soak resident memory grew by %llu KiB after warmup (limit 98304 KiB)\n",
				     static_cast<unsigned long long>(rss_growth_kib));
			return false;
		}
		std::printf("basic_pitch_onnx_worker_soak: fresh_results=%zu rss_baseline_kib=%llu rss_peak_kib=%llu "
			    "rss_growth_kib=%llu latency_p50_ms=%.3f latency_p95_ms=%.3f latency_p99_ms=%.3f "
			    "latency_max_ms=%.3f\n",
			    result_latency_ms.size(), static_cast<unsigned long long>(rss_baseline_kib),
			    static_cast<unsigned long long>(rss_peak_kib), static_cast<unsigned long long>(rss_growth_kib),
			    percentile_ms(result_latency_ms, 0.50), percentile_ms(result_latency_ms, 0.95),
			    percentile_ms(result_latency_ms, 0.99),
			    result_latency_ms.empty() ? 0.0 : result_latency_ms.back());
	}
	return fresh_result;
}

int main(int argc, char **argv)
{
	const bool soak_mode = argc == 6 && std::strcmp(argv[3], "--soak") == 0;
	uint32_t producer_iterations = 192;
	uint32_t stop_start_cycles = 3;
	if (soak_mode) {
		char *cycles_end = nullptr;
		char *submissions_end = nullptr;
		const unsigned long cycles = std::strtoul(argv[4], &cycles_end, 10);
		const unsigned long submissions = std::strtoul(argv[5], &submissions_end, 10);
		if (!cycles_end || *cycles_end != '\0' || cycles == 0 || cycles > 1000 || !submissions_end ||
		    *submissions_end != '\0' || submissions == 0 || submissions > 100000) {
			std::fprintf(stderr, "worker soak cycles/submissions must be positive bounded integers\n");
			return 2;
		}
		stop_start_cycles = static_cast<uint32_t>(cycles);
		producer_iterations = static_cast<uint32_t>(submissions);
	}
	if (argc != 3 && !soak_mode) {
		std::fprintf(stderr, "usage: basic_pitch_onnx_worker_tests ONNXRUNTIME_LIBRARY BASIC_PITCH_MODEL [--soak CYCLES SUBMISSIONS]\n");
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
	uint64_t slow_sequence = 0;
	if (!worker.submit(waveform.data(), waveform.size(), &slow_sequence) ||
	    !wait_for_worker_inference(worker, slow_sequence)) {
		std::fprintf(stderr, "worker never entered the slow inference fixture\n");
		return 1;
	}
	const auto before_burst = worker.stats();
	uint64_t newest_sequence = 0;
	for (int i = 0; i < 32; ++i) {
		if (!worker.submit(waveform.data(), waveform.size(), &newest_sequence)) {
			std::fprintf(stderr, "worker rejected a bounded latest-only submission\n");
			return 1;
		}
	}
	const auto burst = worker.stats();
	if (burst.pending_sequence != newest_sequence ||
	    burst.superseded_submissions <= before_burst.superseded_submissions) {
		std::fprintf(stderr, "slow worker did not coalesce queued submissions to the newest sequence\n");
		return 1;
	}
	if (!worker.wait_for_result(newest_sequence, 5000)) {
		std::fprintf(stderr, "worker did not publish the newest coalesced result: %s\n", worker.last_error().c_str());
		return 1;
	}
	const auto settled = worker.stats();
	if (settled.result_sequence != newest_sequence ||
	    settled.discarded_results <= before_burst.discarded_results) {
		std::fprintf(stderr, "worker published stale inference output instead of the latest sequence\n");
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
	if (!worker.submit(waveform.data(), waveform.size(), &canceled_sequence) ||
	    !wait_for_worker_inference(worker, canceled_sequence)) {
		std::fprintf(stderr, "worker did not enter inference before context invalidation\n");
		worker.stop();
		return 1;
	}
	worker.reset_context();
	if (!worker.submit(waveform.data(), waveform.size(), &fresh_sequence) ||
	    fresh_sequence <= canceled_sequence || worker.wait_for_result(canceled_sequence, 1) ||
	    !worker.wait_for_result(fresh_sequence, 5000) || !worker.copy_latest(notes, &sequence) ||
	    sequence < fresh_sequence) {
		std::fprintf(stderr, "in-flight inference published stale output after context invalidation\n");
		worker.stop();
		return 1;
	}
	worker.stop();
	if (!stress_concurrent_lifecycle(argv[1], argv[2], waveform, producer_iterations, stop_start_cycles, soak_mode))
		return 1;
	std::printf("basic_pitch_onnx_worker: sequence=%llu peak=%.2f\n",
		    static_cast<unsigned long long>(sequence), peak);
	return 0;
}

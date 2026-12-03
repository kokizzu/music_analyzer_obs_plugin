#include "pcm_tempo_history.hpp"
#include <cstdio>
#include <limits>

int main()
{
	int checks = 0;
	auto check = [&](bool valid, const char *message) {
		++checks;
		if (!valid) std::fprintf(stderr, "history check %d failed: %s\n", checks, message);
		return valid;
	};
	mao::pcm_tempo::History history;
	std::vector<float> out = {123};
	if (!check(!history.copy_recent(out) && out.empty(), "empty history clears stale output")) return 1;
	const uint32_t rate = 8000;
	const std::size_t hop = 400;
	std::vector<float> window(hop * 2, -999);
	for (std::size_t step = 0; step < 64; ++step) {
		for (std::size_t i = 0; i < hop; ++i) window[hop + i] = static_cast<float>(step * hop + i);
		if (!check(history.push_window(window.data(), window.size(), rate, .05), "valid fresh hop accepted")) return 1;
		if (step < 59) {
			if (!check(!history.copy_recent(out) && out.empty(), "cannot use incomplete history")) return 1;
			if (!check(history.copy_available(out) && out.size() == (step + 1) * hop,
				"partial cache warmup retains only actual samples")) return 1;
			for (std::size_t i = 0; i < out.size(); ++i) if (out[i] != static_cast<float>(i)) return 1;
		} else {
			if (!check(history.copy_recent(out) && out.size() == rate * 3, "bounded trailing interval available")) return 1;
			for (std::size_t i = 0; i < out.size(); ++i)
				if (out[i] != static_cast<float>((step + 1) * hop - rate * 3 + i)) {
					std::fprintf(stderr, "overlap/expiry/order error step=%zu sample=%zu\n", step, i);
					return 1;
				}
		}
	}
	if (!check(history.samples() == rate * 3, "storage never exceeds three seconds")) return 1;
	history.reset();
	if (!check(history.samples() == 0 && history.sample_rate() == 0 && !history.copy_recent(out) && out.empty(), "context reset invalidates all PCM")) return 1;
	if (!history.push_window(window.data(), window.size(), rate, .05)) return 1;
	if (!check(history.push_window(window.data(), window.size(), 16000, .025) && history.samples() == hop &&
		   history.sample_rate() == 16000, "rate change discards old history")) return 1;
	window.back() = std::numeric_limits<float>::quiet_NaN();
	if (!check(!history.push_window(window.data(), window.size(), 16000, .025) && history.samples() == 0,
		   "invalid fresh PCM clears history atomically")) return 1;
	window.back() = 0;
	if (!check(!history.push_window(window.data(), hop, 16000, .05) && history.samples() == 0,
		   "short window cannot masquerade as a contiguous full hop")) return 1;
	if (!check(!history.push_window(window.data(), window.size(), 7999, .05), "unsupported rate rejected")) return 1;
	if (!check(!history.push_window(window.data(), window.size(), 8000, 0), "invalid interval rejected")) return 1;
	if (!check(!history.push_window(nullptr, 0, 8000, .05), "missing input rejected")) return 1;
	std::printf("pcm_tempo_history: %d checks passed; every retained sample verified\n", checks);
	return 0;
}

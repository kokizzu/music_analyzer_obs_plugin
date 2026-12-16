#include "standalone_audio_recovery.hpp"
#include "capture_diagnostics.hpp"

#include <cstdio>
#include <string>
#include <vector>

namespace {

struct Source {
	int kind = 0;
	std::string name;
};

bool same_source(const Source &left, const Source &right)
{
	return left.kind == right.kind && left.name == right.name;
}

bool expect_order(const std::vector<std::size_t> &actual, std::vector<std::size_t> expected,
		  const char *name)
{
	if (actual == expected)
		return true;
	std::fprintf(stderr, "%s: recovery order mismatch\n", name);
	return false;
}

} // namespace

int main()
{
	int checks = 0;
	int failures = 0;
	const auto expect = [&](bool passed, const char *name) {
		++checks;
		if (!passed) {
			++failures;
			std::fprintf(stderr, "standalone audio recovery: %s failed\n", name);
		}
	};
	expect(mao::standalone_audio::active_sdl_capture_was_removed(true, 9, 9),
	       "matching capture removal");
	expect(!mao::standalone_audio::active_sdl_capture_was_removed(false, 9, 9),
	       "playback removal ignored");
	expect(!mao::standalone_audio::active_sdl_capture_was_removed(true, 8, 9),
	       "unrelated capture removal ignored");
	expect(!mao::standalone_audio::active_sdl_capture_was_removed(true, 0, 0),
	       "inactive capture ignored");
	expect(mao::standalone_audio::recovery_retry_delay_ms(0) == 250 &&
	       mao::standalone_audio::recovery_retry_delay_ms(1) == 500 &&
	       mao::standalone_audio::recovery_retry_delay_ms(2) == 1000 &&
	       mao::standalone_audio::recovery_retry_delay_ms(3) == 2000 &&
	       mao::standalone_audio::recovery_retry_delay_ms(8) == 2000,
	       "bounded reconnect backoff");

	const std::vector<Source> available = {
		{0, "default"}, {1, "monitor"}, {2, "headset"}, {3, "usb"},
	};
	const std::vector<std::size_t> active_kept =
		mao::standalone_audio::recovery_attempt_order(available, Source{2, "headset"}, 0, same_source);
	expect(expect_order(active_kept, {2, 0, 1, 3}, "retained source first"),
	       "retained source fallback order");
	const std::vector<std::size_t> active_missing =
		mao::standalone_audio::recovery_attempt_order(available, Source{2, "removed"}, 1, same_source);
	expect(expect_order(active_missing, {1, 0, 2, 3}, "preferred fallback first"),
	       "removed source fallback order");
	const std::vector<std::size_t> invalid_preferred =
		mao::standalone_audio::recovery_attempt_order(available, Source{8, "missing"}, 8, same_source);
	expect(expect_order(invalid_preferred, {0, 1, 2, 3}, "all sources fallback"),
	       "invalid preferred fallback order");
	const std::vector<std::size_t> no_sources =
		mao::standalone_audio::recovery_attempt_order({}, Source{0, "default"}, 0, same_source);
	expect(no_sources.empty(), "empty source list");
	std::vector<std::size_t> attempted;
	const bool recovered = mao::standalone_audio::try_reopen_source(
		available, Source{2, "removed"}, 1, same_source, [&](std::size_t index) {
			attempted.push_back(index);
			return index == 0;
		});
	expect(recovered, "fallback opens after selected candidate fails");
	expect(expect_order(attempted, {1, 0}, "open callback retries fallback"),
	       "open callback retry order");
	mao::CaptureDiagnostics diagnostics;
	if (recovered)
		diagnostics.record_reconnects();
	expect(diagnostics.reconnects() == 1, "successful recovery is counted once");
	const bool failed_recovery = mao::standalone_audio::try_reopen_source(
		available, Source{2, "removed"}, 1, same_source,
		[](std::size_t) { return false; });
	if (failed_recovery)
		diagnostics.record_reconnects();
	expect(!failed_recovery && diagnostics.reconnects() == 1,
	       "failed recovery attempts do not change successful count");

	if (failures != 0) {
		std::fprintf(stderr, "standalone audio recovery: %d/%d checks failed\n", failures, checks);
		return 1;
	}
	std::printf("standalone audio recovery: %d checks passed\n", checks);
	return 0;
}

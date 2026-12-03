#include "pcm_spectral_tempo.hpp"
#include <cstdio>
#include <limits>

int main()
{
	unsigned checks = 0;
	auto check = [&](bool value) { ++checks; if (!value) { std::fprintf(stderr, "cache check %u failed\n", checks); std::exit(1); } };
	mao::pcm_tempo::SpectralCache cache;
	for (uint32_t rate : {8000u, 44100u, 48000u}) {
		std::vector<float> audio(rate * 4);
		for (std::size_t i = 0; i < audio.size(); ++i) {
			const double time = static_cast<double>(i) / rate;
			audio[i] = static_cast<float>((std::fmod(time * 2, 1.) < .16 ? .5 : .05) *
				(std::sin(time * 691.1503837897545) + .2 * std::sin(time * 4146.902302738527)));
		}
		cache.reset();
		// Actual 50 ms cadence: warmup cannot hide a full-window FFT burst.
		for (std::size_t step = 1; step <= 60; ++step) {
			const auto count = step * (rate / 20);
			const auto result = mao::pcm_tempo::spectral_tempos(audio.data(), count, rate, true, &cache);
			check(cache.computed_frames <= 5);
			if (step % 10 == 0)
				check(result == mao::pcm_tempo::spectral_tempos(audio.data(), count, rate, true));
		}
		cache.reset();
		for (std::size_t count : {std::size_t(rate / 20), std::size_t(rate / 10), std::size_t(rate / 2), std::size_t(rate * 3)}) {
			check(mao::pcm_tempo::spectral_tempos(audio.data(), count, rate, true, &cache) ==
				mao::pcm_tempo::spectral_tempos(audio.data(), count, rate, true));
		}
		cache.reset();
		for (std::size_t offset : {std::size_t(0), std::size_t(rate / 20), std::size_t(rate / 5)}) {
			const auto *pcm = audio.data() + offset;
			const auto reference = mao::pcm_tempo::spectral_tempos(pcm, rate * 3, rate, true);
			check(mao::pcm_tempo::spectral_tempos(pcm, rate * 3, rate, true, &cache) == reference);
			check(offset == 0 ? cache.reused_frames == 0 : cache.reused_frames > 250);
			check(offset == 0 ? cache.computed_frames > 250 : cache.computed_frames <= 15);
		}
		// A single altered sample forbids treating the entire slice as identical.
		audio[rate] += .1f;
		const auto *pcm = audio.data() + rate / 5;
		check(mao::pcm_tempo::spectral_tempos(pcm, rate * 3, rate, true, &cache) ==
			mao::pcm_tempo::spectral_tempos(pcm, rate * 3, rate, true));
		check(cache.reused_frames == 0);
		// A non-grid shift must recompute rather than reuse adjacent frames.
		check(mao::pcm_tempo::spectral_tempos(pcm + 1, rate * 3, rate, true, &cache) ==
			mao::pcm_tempo::spectral_tempos(pcm + 1, rate * 3, rate, true));
		check(cache.reused_frames == 0);
		// Full-band and confirmation transforms cannot share cached magnitudes.
		check(mao::pcm_tempo::spectral_tempos(pcm + 1, rate * 3, rate, false, &cache) ==
			mao::pcm_tempo::spectral_tempos(pcm + 1, rate * 3, rate, false));
		check(cache.reused_frames == 0);
	}
	float invalid = std::numeric_limits<float>::quiet_NaN();
	check(mao::pcm_tempo::spectral_tempos(&invalid, 1, 48000, true, &cache) == mao::pcm_tempo::BandTempos{});
	check(cache.pcm.empty() && cache.magnitudes.empty());
	cache.reset();
	check(cache.rate == 0 && cache.pcm.empty());
	std::printf("pcm_spectral_cache: %u checks passed\n", checks);
}

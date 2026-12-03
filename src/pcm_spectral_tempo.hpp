#pragma once

#include "pcm_tempo_evidence.hpp"
#include <complex>
#include <cstring>

namespace mao {
namespace pcm_tempo {
// Owned by one analysis stream. Reuse requires byte-identical overlapping
// PCM on the same FFT-hop grid; timestamps and detector decisions are not cached.
struct SpectralCache {
	uint32_t rate = 0;
	bool confirmation = false;
	std::vector<float> pcm;
	std::vector<std::vector<double>> magnitudes;
	std::size_t reused_frames = 0, computed_frames = 0;
	void reset() { rate = 0; pcm.clear(); magnitudes.clear(); reused_frames = computed_frames = 0; }
};
// Complete Hann frames only; all observations stay within the supplied slice.
// Band normalization uses total spectrum energy to reject empty-band leakage.
inline BandTempos spectral_tempos(const float *samples, std::size_t count, uint32_t rate,
				 bool confirmation_only = false, SpectralCache *cache = nullptr)
{
	if (!samples || rate < 8000 || rate > 192000 || count > static_cast<std::size_t>(rate) * 3) {
		if (cache) cache->reset();
		return {};
	}
	for (std::size_t i = 0; i < count; ++i) if (!std::isfinite(samples[i])) {
		if (cache) cache->reset();
		return {};
	}
	std::size_t size = 1;
	while (size < static_cast<std::size_t>(std::lround(rate * .046))) size *= 2;
	const std::size_t hop = static_cast<std::size_t>(std::lround(rate * .01));
	const std::size_t first_bin = std::max<std::size_t>(1, static_cast<std::size_t>(std::ceil(20.0 * size / rate)));
	const std::size_t last_bin = std::min<std::size_t>(size / 2, static_cast<std::size_t>(std::floor(8000.0 * size / rate)));
	std::size_t overlap_shift = count;
	std::vector<std::vector<double>> current_magnitudes;
	if (cache) {
		cache->reused_frames = cache->computed_frames = 0;
		if (cache->rate == rate && cache->confirmation == confirmation_only) {
			for (std::size_t shift = 0; shift + size <= cache->pcm.size(); shift += hop) {
				const auto overlap = std::min(count, cache->pcm.size() - shift);
				if (overlap >= size && std::memcmp(samples, cache->pcm.data() + shift, overlap * sizeof(float)) == 0) {
					overlap_shift = shift;
					break;
				}
			}
		}
	}
	constexpr double pi = 3.14159265358979323846;
	std::vector<double> window(size), previous(size / 2 + 1), times;
	const std::size_t transform_size = confirmation_only ? size / 2 : size;
	std::vector<std::complex<double>> spectrum(transform_size), split;
	std::vector<std::size_t> reversed(transform_size, 0);
	std::vector<std::vector<std::complex<double>>> twiddles;
	std::array<std::vector<double>, 4> novelty;
	const std::size_t band_count = confirmation_only ? 2 : 4;
	for (std::size_t i = 0; i < size; ++i)
		window[i] = .5 - .5 * std::cos(2 * pi * i / (size - 1));
	for (std::size_t i = 1, j = 0; i < transform_size; ++i) {
		std::size_t bit = transform_size >> 1;
		for (; j & bit; bit >>= 1) j ^= bit;
		j ^= bit;
		reversed[i] = j;
	}
	// Use the reference's same recurrence, but calculate each stage once for
	// the whole interval rather than for every block in every FFT frame.
	for (std::size_t length = 2; length <= transform_size; length *= 2) {
		const std::complex<double> rotation = std::polar(1.0, -2 * pi / length);
		std::vector<std::complex<double>> stage(length / 2);
		std::complex<double> phase = 1.0;
		for (auto &value : stage) { value = phase; phase *= rotation; }
		twiddles.push_back(std::move(stage));
	}
	if (confirmation_only) {
		// Pack even/odd real samples into a half-sized complex transform, then
		// reconstruct the positive real-input spectrum with conjugate symmetry.
		split.resize(size / 2);
		const auto rotation = std::polar(1.0, -2 * pi / size);
		std::complex<double> phase = 1.0;
		for (auto &value : split) { value = phase; phase *= rotation; }
	}
	bool has_previous = false;
	for (std::size_t end = size; end <= count; end += hop) {
		const std::size_t cached_index = (end - size + overlap_shift) / hop;
		const bool reuse = cache && overlap_shift < count && end + overlap_shift <= cache->pcm.size() &&
			cached_index < cache->magnitudes.size();
		if (!reuse) {
		if (confirmation_only) {
			for (std::size_t i = 0; i < transform_size; ++i)
				spectrum[i] = {samples[end - size + 2 * i] * window[2 * i],
					samples[end - size + 2 * i + 1] * window[2 * i + 1]};
		} else for (std::size_t i = 0; i < size; ++i) spectrum[i] = samples[end - size + i] * window[i];
		for (std::size_t i = 1; i < transform_size; ++i)
			if (i < reversed[i]) std::swap(spectrum[i], spectrum[reversed[i]]);
		std::size_t stage = 0;
		for (std::size_t length = 2; length <= transform_size; length *= 2, ++stage) {
			for (std::size_t start = 0; start < transform_size; start += length) {
				for (std::size_t j = 0; j < length / 2; ++j) {
					const auto even = spectrum[start + j];
					const auto &input = spectrum[start + j + length / 2];
					const auto &twiddle = twiddles[stage][j];
					// Inputs are finite float PCM and bounded unit coefficients;
					// their transform fits comfortably in double. Explicit finite
					// arithmetic avoids complex multiplication's NaN recovery path
					// in every butterfly while preserving its operation order.
					const std::complex<double> odd{
						input.real() * twiddle.real() - input.imag() * twiddle.imag(),
						input.real() * twiddle.imag() + input.imag() * twiddle.real()};
					spectrum[start + j] = even + odd;
					spectrum[start + j + length / 2] = even - odd;
				}
			}
		}
		}
		std::array<double, 4> flux = {};
		double total = 0;
		std::vector<double> frame(cache ? last_bin - first_bin + 1 : 0);
		// Out-of-band magnitudes never enter a novelty band or its denominator.
		// Avoid their expensive magnitude/log calculation, preserving bin order.
		for (std::size_t bin = first_bin; bin <= last_bin; ++bin) {
			const double frequency = static_cast<double>(bin) * rate / size;
			double magnitude;
			if (reuse) magnitude = cache->magnitudes[cached_index][bin - first_bin];
			else {
			std::complex<double> value;
			if (!confirmation_only) value = spectrum[bin];
			else if (bin == size / 2) value = {spectrum[0].real() - spectrum[0].imag(), 0};
			else {
				const auto a = spectrum[bin];
				const auto b = std::conj(spectrum[transform_size - bin]);
				const auto sum = a + b, difference = a - b;
				const auto &w = split[bin];
				const double real = difference.real() * w.real() - difference.imag() * w.imag();
				const double imag = difference.real() * w.imag() + difference.imag() * w.real();
				value = {.5 * (sum.real() + imag), .5 * (sum.imag() - real)};
			}
			magnitude = std::log1p(std::abs(value) * 100 / size);
			}
			if (cache) frame[bin - first_bin] = magnitude;
			const int band = frequency < 250 ? 1 : frequency < 2000 ? 2 : 3;
			const double change = has_previous ? std::max(0.0, magnitude - previous[bin]) : 0;
			flux[0] += change;
			if (static_cast<std::size_t>(band) < band_count) flux[band] += change;
			total += magnitude;
			previous[bin] = magnitude;
		}
		if (cache) {
			current_magnitudes.push_back(std::move(frame));
			if (reuse) ++cache->reused_frames; else ++cache->computed_frames;
		}
		// The validated reference scores its nine-decimal TSV observations.
		// Preserve that precision: tiny differences can break tied peak ranks
		// and change the refractory merge, even in an almost empty band.
		times.push_back(std::nearbyint(static_cast<double>(end) / rate * 1e9) / 1e9);
		for (std::size_t b = 0; b < band_count; ++b) {
			const double relative = total > 1e-8 ? flux[b] / total : 0;
			novelty[b].push_back(relative >= .01 ? std::nearbyint(relative * 1e9) / 1e9 : 0);
		}
		has_previous = true;
	}
	BandTempos result = {};
	for (std::size_t b = 0; b < band_count; ++b) {
		const auto &values = novelty[b];
		const double maximum = values.empty() ? 0 : *std::max_element(values.begin(), values.end());
		std::vector<Peak> peaks;
		if (maximum > 1e-6) for (std::size_t i = 1; i + 1 < values.size(); ++i) {
			const double strength = values[i] / maximum;
			if (strength < .20 || values[i] < values[i - 1] || values[i] < values[i + 1]) continue;
			const Peak peak{times[i], strength};
			if (!peaks.empty() && peak.time - peaks.back().time < .16) {
				if (peak.strength > peaks.back().strength) peaks.back() = peak;
			} else peaks.push_back(peak);
		}
		result[b] = estimate_tempo(peaks);
	}
	if (cache) {
		cache->pcm.assign(samples, samples + count);
		cache->magnitudes = std::move(current_magnitudes);
		cache->rate = rate;
		cache->confirmation = confirmation_only;
	}
	return result;
}
} // namespace pcm_tempo
} // namespace mao

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <vector>

// Test-only bounded spectral novelty extractor. PCM enters through stdin;
// Python handles the already-tested WAV boundaries and corpus provenance.
int main(int argc, char **argv)
{
	if (argc != 2) return 2;
	const int rate = std::atoi(argv[1]);
	if (rate < 8000 || rate > 192000) return 2;
	std::vector<float> pcm;
	std::array<float, 4096> block;
	for (std::size_t count; (count = std::fread(block.data(), sizeof(float), block.size(), stdin));) {
		pcm.insert(pcm.end(), block.begin(), block.begin() + count);
		if (pcm.size() > static_cast<std::size_t>(rate) * 3) return 2;
	}
	for (float value : pcm) if (!std::isfinite(value)) return 2;
	std::size_t size = 1;
	while (size < static_cast<std::size_t>(std::lround(rate * .046))) size *= 2;
	const std::size_t hop = static_cast<std::size_t>(std::lround(rate * .01));
	constexpr double pi = 3.14159265358979323846;
	std::vector<double> window(size), previous(size / 2 + 1);
	std::vector<std::complex<double>> spectrum(size);
	for (std::size_t i = 0; i < size; ++i)
		window[i] = .5 - .5 * std::cos(2 * pi * i / (size - 1));
	std::puts("time\tfull\tlow\tmid\thigh");
	bool has_previous = false;
	for (std::size_t end = size; end <= pcm.size(); end += hop) {
		for (std::size_t i = 0; i < size; ++i) spectrum[i] = pcm[end - size + i] * window[i];
		for (std::size_t i = 1, j = 0; i < size; ++i) {
			std::size_t bit = size >> 1;
			for (; j & bit; bit >>= 1) j ^= bit;
			j ^= bit;
			if (i < j) std::swap(spectrum[i], spectrum[j]);
		}
		for (std::size_t length = 2; length <= size; length *= 2) {
			const std::complex<double> rotation = std::polar(1.0, -2 * pi / length);
			for (std::size_t start = 0; start < size; start += length) {
				std::complex<double> phase = 1.0;
				for (std::size_t j = 0; j < length / 2; ++j) {
					const auto even = spectrum[start + j];
					const auto odd = spectrum[start + j + length / 2] * phase;
					spectrum[start + j] = even + odd;
					spectrum[start + j + length / 2] = even - odd;
					phase *= rotation;
				}
			}
		}
		std::array<double, 4> flux = {}, total = {};
		for (std::size_t bin = 1; bin <= size / 2; ++bin) {
			const double frequency = static_cast<double>(bin) * rate / size;
			const double magnitude = std::log1p(std::abs(spectrum[bin]) * 100 / size);
			if (frequency >= 20 && frequency <= 8000) {
				const int band = frequency < 250 ? 1 : frequency < 2000 ? 2 : 3;
				const double change = has_previous ? std::max(0.0, magnitude - previous[bin]) : 0;
				flux[0] += change;
				flux[band] += change;
				total[0] += magnitude;
				total[band] += magnitude;
			}
			previous[bin] = magnitude;
		}
		std::printf("%.9f", static_cast<double>(end) / rate);
		for (std::size_t band = 0; band < flux.size(); ++band) {
			// A nearly empty band must not magnify numerical/window leakage.
			// Normalize all bands against the same observed spectral energy.
			const double relative = total[0] > 1e-8 ? flux[band] / total[0] : 0;
			std::printf("\t%.9f", relative >= .01 ? relative : 0);
		}
		std::putchar('\n');
		has_previous = true;
	}
	return std::ferror(stdin) ? 1 : 0;
}

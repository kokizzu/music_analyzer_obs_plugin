#include "native_timbre_features.hpp"
#include <cassert>
#include <chrono>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

int main()
{
	mao::timbre::CepstralExtractor cached;
	std::vector<float> shared_audio(4800);
	for (std::size_t i = 0; i < shared_audio.size(); ++i)
		shared_audio[i] = static_cast<float>(.5 * std::sin(i * 440. * 6.283185307179586 / 48000));
	mao::timbre::FrameCepstralCache frame(cached, shared_audio.data(), shared_audio.size(), 48000);
	const auto *shared = frame.get();
	assert(shared && frame.computation_count() == 1);
	assert(frame.get() == shared && frame.get() == shared && frame.computation_count() == 1);
	mao::timbre::CepstralExtractor fresh_for_frame;
	mao::timbre::Cepstra frame_reference{};
	assert(fresh_for_frame.extract(shared_audio.data(), shared_audio.size(), 48000, frame_reference));
	assert(*shared == frame_reference);
	mao::timbre::FrameCepstralCache invalid_frame(cached, nullptr, 0, 48000);
	assert(!invalid_frame.get() && invalid_frame.computation_count() == 1);
	assert(!invalid_frame.get() && invalid_frame.computation_count() == 1);
	constexpr int benchmark_iterations = 250;
	mao::timbre::CepstralExtractor duplicate_extractor, shared_extractor;
	mao::timbre::Cepstra duplicate_output{};
	const auto duplicate_start = std::chrono::steady_clock::now();
	for (int i = 0; i < benchmark_iterations; ++i) {
		assert(duplicate_extractor.extract(shared_audio.data(), shared_audio.size(), 48000, duplicate_output));
		assert(duplicate_extractor.extract(shared_audio.data(), shared_audio.size(), 48000, duplicate_output));
	}
	const double duplicate_ms = std::chrono::duration<double, std::milli>(
		std::chrono::steady_clock::now() - duplicate_start).count();
	const auto shared_start = std::chrono::steady_clock::now();
	for (int i = 0; i < benchmark_iterations; ++i) {
		mao::timbre::FrameCepstralCache current(shared_extractor, shared_audio.data(), shared_audio.size(), 48000);
		assert(current.get());
		assert(current.get());
		assert(current.computation_count() == 1);
	}
	const double shared_ms = std::chrono::duration<double, std::milli>(
		std::chrono::steady_clock::now() - shared_start).count();
	int cases = 0;
	for (unsigned rate : {16000u, 44100u, 48000u, 44100u}) {
		std::vector<float> audio(static_cast<std::size_t>(std::lround(rate * .1)));
		for (int seed = 0; seed < 8; ++seed) {
			for (std::size_t i = 0; i < audio.size(); ++i)
				audio[i] = static_cast<float>(.5 * std::sin((i + seed * 37) * (100. + seed * 91.) / rate * 6.283185307179586));
			mao::timbre::Cepstra warm{}, cold{};
			mao::timbre::CepstralExtractor fresh;
			assert(cached.extract(audio.data(), audio.size(), rate, warm));
			assert(fresh.extract(audio.data(), audio.size(), rate, cold));
			assert(warm == cold); // Exact values: no audio or prediction history.
			++cases;
		}
	}
	std::vector<float> invalid(4800, std::numeric_limits<float>::quiet_NaN());
	mao::timbre::Cepstra values;
	values.fill(42.);
	assert(!cached.extract(invalid.data(), invalid.size(), 48000, values));
	for (double value : values) assert(value == 0.);
	std::cout << "Cepstral cache: " << cases << " exact warm/cold parity cases, frame reuse and invalid input passed; "
		  << benchmark_iterations << " duplicate requests " << duplicate_ms << " ms, shared " << shared_ms << " ms\n";
}

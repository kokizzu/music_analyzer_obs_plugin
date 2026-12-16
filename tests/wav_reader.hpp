#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mao_test {

struct WavFormat {
	uint16_t audio_format = 0;
	uint16_t channels = 0;
	uint32_t sample_rate = 0;
	uint16_t block_align = 0;
	uint16_t bits_per_sample = 0;
	uint64_t data_offset = 0;
	uint64_t data_size = 0;
	uint64_t frame_count = 0;
};

bool read_wav_format(const std::string &path, WavFormat &format, std::string &error);
bool read_wav_mono(const std::string &path, std::vector<float> &samples, uint32_t &sample_rate,
		   std::string &error);
bool read_wav_window(const std::string &path, uint64_t center_sample, float *samples, std::size_t sample_count,
		     uint32_t &sample_rate, std::string &error);
bool read_wav_window_at_seconds(const std::string &path, double center_seconds, float *samples,
				std::size_t sample_count, uint32_t &sample_rate, std::string &error);

template <typename Buffer>
bool read_wav_window(const std::string &path, uint64_t center_sample, Buffer &buffer, uint32_t &sample_rate,
		     std::string &error)
{
	return read_wav_window(path, center_sample, buffer.data(), buffer.size(), sample_rate, error);
}

template <typename Buffer>
bool read_wav_window_at_seconds(const std::string &path, double center_seconds, Buffer &buffer,
				uint32_t &sample_rate, std::string &error)
{
	return read_wav_window_at_seconds(path, center_seconds, buffer.data(), buffer.size(), sample_rate, error);
}

} // namespace mao_test

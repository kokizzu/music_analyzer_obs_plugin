#include "wav_reader.hpp"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <limits>

namespace mao_test {
namespace {

uint16_t read_u16(const unsigned char *bytes)
{
	return static_cast<uint16_t>(bytes[0]) | static_cast<uint16_t>(static_cast<uint16_t>(bytes[1]) << 8);
}

uint32_t read_u32(const unsigned char *bytes)
{
	return static_cast<uint32_t>(bytes[0]) | (static_cast<uint32_t>(bytes[1]) << 8) |
	       (static_cast<uint32_t>(bytes[2]) << 16) | (static_cast<uint32_t>(bytes[3]) << 24);
}

bool read_exact(std::ifstream &file, char *destination, std::size_t size)
{
	if (size > static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max()))
		return false;
	file.read(destination, static_cast<std::streamsize>(size));
	return file.gcount() == static_cast<std::streamsize>(size);
}

bool seek_to(std::ifstream &file, uint64_t offset)
{
	if (offset > static_cast<uint64_t>(std::numeric_limits<std::streamoff>::max()))
		return false;
	file.clear();
	file.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
	return static_cast<bool>(file);
}

bool valid_sample_layout(const WavFormat &format, std::string &error)
{
	if (!format.channels || !format.sample_rate || !format.block_align || !format.bits_per_sample) {
		error = "invalid WAV format fields";
		return false;
	}
	if (format.audio_format != 1 && format.audio_format != 3) {
		error = "unsupported WAV format";
		return false;
	}
	if (format.bits_per_sample % 8 != 0 ||
	    (format.audio_format == 1 && format.bits_per_sample != 8 && format.bits_per_sample != 16 &&
	     format.bits_per_sample != 24 && format.bits_per_sample != 32) ||
	    (format.audio_format == 3 && format.bits_per_sample != 32)) {
		error = "unsupported WAV sample width";
		return false;
	}
	const uint32_t bytes_per_sample = format.bits_per_sample / 8;
	const uint32_t minimum_alignment = static_cast<uint32_t>(format.channels) * bytes_per_sample;
	if (minimum_alignment > format.block_align) {
		error = "invalid block alignment";
		return false;
	}
	return true;
}

float decode_sample(const unsigned char *bytes, const WavFormat &format)
{
	if (format.audio_format == 3) {
		const uint32_t bits = read_u32(bytes);
		float value = 0.0f;
		std::memcpy(&value, &bits, sizeof(value));
		return std::clamp(value, -1.0f, 1.0f);
	}
	if (format.bits_per_sample == 8)
		return (static_cast<float>(bytes[0]) - 128.0f) / 128.0f;
	if (format.bits_per_sample == 16) {
		int32_t value = read_u16(bytes);
		if (value & 0x8000)
			value -= 0x10000;
		return static_cast<float>(value) / 32768.0f;
	}
	if (format.bits_per_sample == 24) {
		int32_t value = static_cast<int32_t>(bytes[0]) | (static_cast<int32_t>(bytes[1]) << 8) |
				(static_cast<int32_t>(bytes[2]) << 16);
		if (value & 0x00800000)
			value |= ~0x00ffffff;
		return static_cast<float>(value) / 8388608.0f;
	}
	const uint32_t raw = read_u32(bytes);
	const int64_t value = (raw & 0x80000000U) ? static_cast<int64_t>(raw) - 0x100000000LL : raw;
	return static_cast<float>(value) / 2147483648.0f;
}

bool read_window_with_format(const std::string &path, const WavFormat &format, uint64_t center_sample,
			     float *samples, std::size_t sample_count, uint32_t &sample_rate, std::string &error)
{
	if (!samples || !sample_count) {
		error = "invalid WAV window buffer";
		return false;
	}
	if (format.frame_count < sample_count) {
		error = "audio shorter than analyzer window";
		return false;
	}
	const uint64_t window = static_cast<uint64_t>(sample_count);
	uint64_t start_frame = center_sample > window / 2 ? center_sample - window / 2 : 0;
	const uint64_t maximum_start = format.frame_count - window;
	if (start_frame > maximum_start)
		start_frame = maximum_start;
	if (window > std::numeric_limits<std::size_t>::max() / format.block_align) {
		error = "WAV window is too large";
		return false;
	}
	const std::size_t byte_count = sample_count * format.block_align;
	if (byte_count > static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max())) {
		error = "WAV window is too large";
		return false;
	}
	if (start_frame > (std::numeric_limits<uint64_t>::max() - format.data_offset) / format.block_align) {
		error = "WAV window offset overflow";
		return false;
	}
	const uint64_t offset = format.data_offset + start_frame * format.block_align;
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		error = "open failed";
		return false;
	}
	if (!seek_to(file, offset)) {
		error = "WAV window seek failed";
		return false;
	}
	std::vector<unsigned char> bytes(byte_count);
	if (!read_exact(file, reinterpret_cast<char *>(bytes.data()), bytes.size())) {
		error = "short read";
		return false;
	}
	const std::size_t bytes_per_sample = format.bits_per_sample / 8;
	for (std::size_t frame = 0; frame < sample_count; ++frame) {
		const unsigned char *frame_bytes = bytes.data() + frame * format.block_align;
		float sum = 0.0f;
		for (uint16_t channel = 0; channel < format.channels; ++channel)
			sum += decode_sample(frame_bytes + channel * bytes_per_sample, format);
		samples[frame] = sum / static_cast<float>(format.channels);
	}
	sample_rate = format.sample_rate;
	return true;
}

} // namespace

bool read_wav_format(const std::string &path, WavFormat &format, std::string &error)
{
	error.clear();
	format = {};
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		error = "open failed";
		return false;
	}
	file.seekg(0, std::ios::end);
	const std::streamoff file_end = file.tellg();
	if (file_end < 12) {
		error = "truncated RIFF/WAVE header";
		return false;
	}
	const uint64_t file_size = static_cast<uint64_t>(file_end);
	if (!seek_to(file, 0)) {
		error = "WAV header seek failed";
		return false;
	}
	unsigned char header[12] = {};
	if (!read_exact(file, reinterpret_cast<char *>(header), sizeof(header)) ||
	    std::memcmp(header, "RIFF", 4) != 0 || std::memcmp(header + 8, "WAVE", 4) != 0) {
		error = "not a RIFF/WAVE file";
		return false;
	}
	const uint64_t riff_size = read_u32(header + 4);
	if (riff_size < 4 || riff_size > file_size - 8) {
		error = "invalid RIFF size";
		return false;
	}
	const uint64_t riff_end = 8 + riff_size;
	uint64_t offset = 12;
	bool has_format = false;
	bool has_data = false;
	while (offset < riff_end) {
		if (riff_end - offset < 8) {
			error = "truncated WAV chunk header";
			return false;
		}
		if (!seek_to(file, offset)) {
			error = "WAV chunk seek failed";
			return false;
		}
		unsigned char chunk_header[8] = {};
		if (!read_exact(file, reinterpret_cast<char *>(chunk_header), sizeof(chunk_header))) {
			error = "truncated WAV chunk header";
			return false;
		}
		const uint64_t chunk_size = read_u32(chunk_header + 4);
		const uint64_t chunk_data = offset + 8;
		if (chunk_size > riff_end - chunk_data) {
			error = "WAV chunk exceeds RIFF boundary";
			return false;
		}
		const uint64_t chunk_end = chunk_data + chunk_size;
		if (std::memcmp(chunk_header, "fmt ", 4) == 0) {
			if (chunk_size < 16) {
				error = "short WAV fmt chunk";
				return false;
			}
			unsigned char fmt[40] = {};
			const std::size_t fmt_size = static_cast<std::size_t>(std::min<uint64_t>(chunk_size, sizeof(fmt)));
			if (!seek_to(file, chunk_data) || !read_exact(file, reinterpret_cast<char *>(fmt), fmt_size)) {
				error = "truncated WAV fmt chunk";
				return false;
			}
			format.audio_format = read_u16(fmt);
			format.channels = read_u16(fmt + 2);
			format.sample_rate = read_u32(fmt + 4);
			format.block_align = read_u16(fmt + 12);
			format.bits_per_sample = read_u16(fmt + 14);
			if (format.audio_format == 0xfffe) {
				const uint16_t extension_size = read_u16(fmt + 16);
				const uint32_t subformat = read_u32(fmt + 24);
				const unsigned char guid_tail[] = {0, 0, 0x10, 0, 0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71};
				if (chunk_size < 40 || extension_size < 22 || extension_size > chunk_size - 18 ||
				    subformat > UINT16_MAX || read_u16(fmt + 18) != format.bits_per_sample ||
				    std::memcmp(fmt + 28, guid_tail, sizeof(guid_tail)) != 0) {
					error = "invalid WAVE_FORMAT_EXTENSIBLE fmt chunk";
					return false;
				}
				format.audio_format = static_cast<uint16_t>(subformat);
			}
			has_format = true;
		} else if (std::memcmp(chunk_header, "data", 4) == 0) {
			format.data_offset = chunk_data;
			format.data_size = chunk_size;
			has_data = true;
		}
		const uint64_t padded_end = chunk_end + (chunk_size & 1);
		if (padded_end > riff_end) {
			error = "truncated WAV chunk padding";
			return false;
		}
		offset = padded_end;
	}
	if (!has_format || !has_data || !format.data_size) {
		error = "missing fmt or data chunk";
		return false;
	}
	if (!valid_sample_layout(format, error))
		return false;
	if (format.data_size % format.block_align != 0) {
		error = "WAV data ends inside a sample frame";
		return false;
	}
	format.frame_count = format.data_size / format.block_align;
	if (!format.frame_count) {
		error = "empty WAV audio";
		return false;
	}
	return true;
}

bool read_wav_mono(const std::string &path, std::vector<float> &samples, uint32_t &sample_rate,
		   std::string &error)
{
	error.clear();
	samples.clear();
	sample_rate = 0;
	WavFormat format;
	if (!read_wav_format(path, format, error))
		return false;
	if (format.data_size > std::numeric_limits<std::size_t>::max() ||
	    format.frame_count > std::numeric_limits<std::size_t>::max() ||
	    format.data_size > static_cast<uint64_t>(std::numeric_limits<std::streamsize>::max())) {
		error = "WAV audio is too large";
		return false;
	}
	std::ifstream file(path, std::ios::binary);
	if (!file || !seek_to(file, format.data_offset)) {
		error = "open or seek failed";
		return false;
	}
	std::vector<unsigned char> bytes(static_cast<std::size_t>(format.data_size));
	if (!read_exact(file, reinterpret_cast<char *>(bytes.data()), bytes.size())) {
		error = "short read";
		return false;
	}
	samples.resize(static_cast<std::size_t>(format.frame_count));
	const std::size_t bytes_per_sample = format.bits_per_sample / 8;
	for (std::size_t frame = 0; frame < samples.size(); ++frame) {
		const unsigned char *frame_bytes = bytes.data() + frame * format.block_align;
		float sum = 0.0f;
		for (uint16_t channel = 0; channel < format.channels; ++channel)
			sum += decode_sample(frame_bytes + channel * bytes_per_sample, format);
		samples[frame] = sum / static_cast<float>(format.channels);
	}
	sample_rate = format.sample_rate;
	return true;
}

bool read_wav_window(const std::string &path, uint64_t center_sample, float *samples, std::size_t sample_count,
		     uint32_t &sample_rate, std::string &error)
{
	error.clear();
	sample_rate = 0;
	WavFormat format;
	if (!read_wav_format(path, format, error))
		return false;
	return read_window_with_format(path, format, center_sample, samples, sample_count, sample_rate, error);
}

bool read_wav_window_at_seconds(const std::string &path, double center_seconds, float *samples,
				std::size_t sample_count, uint32_t &sample_rate, std::string &error)
{
	error.clear();
	sample_rate = 0;
	WavFormat format;
	if (!read_wav_format(path, format, error))
		return false;
	uint64_t center_sample = 0;
	if (center_seconds > 0.0) {
		const double requested_sample = center_seconds * static_cast<double>(format.sample_rate);
		if (requested_sample >= static_cast<double>(format.frame_count))
			center_sample = format.frame_count;
		else
			center_sample = static_cast<uint64_t>(requested_sample + 0.5);
	}
	return read_window_with_format(path, format, center_sample, samples, sample_count, sample_rate, error);
}

} // namespace mao_test

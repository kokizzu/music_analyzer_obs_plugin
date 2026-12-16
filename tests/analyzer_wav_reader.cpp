#include "wav_reader.hpp"

#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace {

using Bytes = std::vector<unsigned char>;

struct Runner {
	int checks = 0;
	int failures = 0;

	void expect(bool condition, const std::string &message)
	{
		++checks;
		if (!condition) {
			++failures;
			std::fprintf(stderr, "wav_reader: %s\n", message.c_str());
		}
	}
};

void append_u16(Bytes &bytes, uint16_t value)
{
	bytes.push_back(static_cast<unsigned char>(value & 0xff));
	bytes.push_back(static_cast<unsigned char>((value >> 8) & 0xff));
}

void append_u32(Bytes &bytes, uint32_t value)
{
	bytes.push_back(static_cast<unsigned char>(value & 0xff));
	bytes.push_back(static_cast<unsigned char>((value >> 8) & 0xff));
	bytes.push_back(static_cast<unsigned char>((value >> 16) & 0xff));
	bytes.push_back(static_cast<unsigned char>((value >> 24) & 0xff));
}

void append_text(Bytes &bytes, const std::string &text)
{
	bytes.insert(bytes.end(), text.begin(), text.end());
}

Bytes make_fmt(uint16_t audio_format = 1, uint16_t channels = 2, uint32_t sample_rate = 8000,
	       uint16_t bits = 16, uint16_t block_align = 4)
{
	Bytes fmt;
	append_u16(fmt, audio_format);
	append_u16(fmt, channels);
	append_u32(fmt, sample_rate);
	append_u32(fmt, sample_rate * block_align);
	append_u16(fmt, block_align);
	append_u16(fmt, bits);
	return fmt;
}

Bytes make_extensible_pcm16_fmt()
{
	Bytes fmt = make_fmt(0xfffe, 1, 8000, 16, 2);
	append_u16(fmt, 22); // extension size
	append_u16(fmt, 16); // valid bits
	append_u32(fmt, 1);  // front-left channel mask
	append_u32(fmt, 1);  // PCM GUID Data1
	const unsigned char guid_tail[] = {0, 0, 0x10, 0, 0x80, 0, 0, 0xaa, 0, 0x38, 0x9b, 0x71};
	fmt.insert(fmt.end(), std::begin(guid_tail), std::end(guid_tail));
	return fmt;
}

Bytes make_chunk(const std::string &id, const Bytes &payload, bool include_padding = true,
		 uint32_t declared_size = UINT32_MAX)
{
	Bytes chunk;
	append_text(chunk, id);
	append_u32(chunk, declared_size == UINT32_MAX ? static_cast<uint32_t>(payload.size()) : declared_size);
	chunk.insert(chunk.end(), payload.begin(), payload.end());
	if (include_padding && (payload.size() & 1))
		chunk.push_back(0);
	return chunk;
}

Bytes make_wav(const std::vector<Bytes> &chunks, uint32_t declared_riff_size = UINT32_MAX)
{
	Bytes body;
	append_text(body, "WAVE");
	for (const Bytes &chunk : chunks)
		body.insert(body.end(), chunk.begin(), chunk.end());
	Bytes wav;
	append_text(wav, "RIFF");
	append_u32(wav, declared_riff_size == UINT32_MAX ? static_cast<uint32_t>(body.size()) : declared_riff_size);
	wav.insert(wav.end(), body.begin(), body.end());
	return wav;
}

Bytes pcm16_stereo_samples()
{
	Bytes data;
	append_u16(data, 0x8000); append_u16(data, 0x0000);
	append_u16(data, 0x4000); append_u16(data, 0x4000);
	append_u16(data, 0xc000); append_u16(data, 0x0000);
	append_u16(data, 0x0000); append_u16(data, 0x7fff);
	append_u16(data, 0x2000); append_u16(data, 0x0000);
	append_u16(data, 0x0000); append_u16(data, 0xe000);
	return data;
}

bool write_fixture(const std::filesystem::path &path, const Bytes &bytes)
{
	std::ofstream file(path, std::ios::binary);
	if (!file)
		return false;
	file.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
	return static_cast<bool>(file);
}

bool near(float actual, float expected, float tolerance = 0.00002f)
{
	return std::abs(actual - expected) <= tolerance;
}

void check_rejected(Runner &runner, const std::filesystem::path &root, const std::string &name, const Bytes &bytes)
{
	const std::filesystem::path path = root / (name + ".wav");
	runner.expect(write_fixture(path, bytes), name + ": fixture write failed");
	mao_test::WavFormat format;
	std::string error;
	runner.expect(!mao_test::read_wav_format(path.string(), format, error), name + ": malformed WAV accepted");
	runner.expect(!error.empty(), name + ": malformed WAV did not report an error");
}

void test_valid_pcm_and_window_edges(Runner &runner, const std::filesystem::path &root)
{
	const Bytes wav = make_wav({make_chunk("JUNK", {1, 2, 3}), make_chunk("fmt ", make_fmt()),
				    make_chunk("data", pcm16_stereo_samples())});
	const std::filesystem::path path = root / "pcm_stereo.wav";
	runner.expect(write_fixture(path, wav), "PCM stereo: fixture write failed");
	mao_test::WavFormat format;
	std::string error;
	runner.expect(mao_test::read_wav_format(path.string(), format, error), "PCM stereo: format rejected: " + error);
	runner.expect(format.channels == 2 && format.sample_rate == 8000 && format.frame_count == 6,
		      "PCM stereo: parsed format or frame count differs");
	std::vector<float> mono;
	uint32_t sample_rate = 0;
	runner.expect(mao_test::read_wav_mono(path.string(), mono, sample_rate, error),
		      "PCM stereo: mono read failed: " + error);
	runner.expect(sample_rate == 8000 && mono.size() == 6 && near(mono[0], -0.5f) && near(mono[1], 0.5f) &&
			      near(mono[2], -0.25f) && near(mono[5], -0.125f),
		      "PCM stereo: decoded samples or channel average differs");
	std::array<float, 4> window = {};
	runner.expect(mao_test::read_wav_window(path.string(), 0, window, sample_rate, error),
		      "PCM stereo: first-edge window failed: " + error);
	runner.expect(near(window[0], -0.5f) && near(window[3], 0.5f), "PCM stereo: first-edge window is misplaced");
	runner.expect(mao_test::read_wav_window(path.string(), UINT64_MAX, window, sample_rate, error),
		      "PCM stereo: last-edge window failed: " + error);
	runner.expect(near(window[0], -0.25f) && near(window[1], 0.5f) && near(window[3], -0.125f),
		      "PCM stereo: last-edge window is misplaced");
	runner.expect(mao_test::read_wav_window_at_seconds(path.string(), 1000.0, window, sample_rate, error),
		      "PCM stereo: late time window failed: " + error);
	runner.expect(near(window[0], -0.25f) && near(window[3], -0.125f),
		      "PCM stereo: late time window was not clamped to the final frames");
}

void test_sample_formats(Runner &runner, const std::filesystem::path &root)
{
	std::string error;
	uint32_t sample_rate = 0;
	std::vector<float> samples;
	Bytes pcm8 = {0, 128, 255};
	auto pcm8_path = root / "pcm8.wav";
	runner.expect(write_fixture(pcm8_path, make_wav({make_chunk("fmt ", make_fmt(1, 1, 8000, 8, 1)),
							    make_chunk("data", pcm8)})),
		      "PCM8: fixture write failed");
	runner.expect(mao_test::read_wav_mono(pcm8_path.string(), samples, sample_rate, error),
		      "PCM8: mono read failed: " + error);
	runner.expect(samples.size() == 3 && near(samples[0], -1.0f) && near(samples[1], 0.0f) &&
			      near(samples[2], 127.0f / 128.0f),
		      "PCM8: unsigned samples decoded incorrectly");

	Bytes float_data;
	append_u32(float_data, 0x3e800000); // 0.25f
	append_u32(float_data, 0xbf400000); // -0.75f
	auto float_path = root / "float32.wav";
	runner.expect(write_fixture(float_path, make_wav({make_chunk("fmt ", make_fmt(3, 1, 16000, 32, 4)),
							       make_chunk("data", float_data)})),
		      "float32: fixture write failed");
	runner.expect(mao_test::read_wav_mono(float_path.string(), samples, sample_rate, error),
		      "float32: mono read failed: " + error);
	runner.expect(samples.size() == 2 && near(samples[0], 0.25f) && near(samples[1], -0.75f),
		      "float32: IEEE samples decoded incorrectly");

	Bytes pcm24 = {0x00, 0x00, 0x40, 0x00, 0x00, 0xc0};
	const auto pcm24_path = root / "pcm24.wav";
	runner.expect(write_fixture(pcm24_path, make_wav({make_chunk("fmt ", make_fmt(1, 1, 8000, 24, 3)),
							    make_chunk("data", pcm24)})),
		      "PCM24: fixture write failed");
	runner.expect(mao_test::read_wav_mono(pcm24_path.string(), samples, sample_rate, error),
		      "PCM24: mono read failed: " + error);
	runner.expect(samples.size() == 2 && near(samples[0], 0.5f) && near(samples[1], -0.5f),
		      "PCM24: signed samples decoded incorrectly");

	Bytes pcm32;
	append_u32(pcm32, 0x40000000);
	append_u32(pcm32, 0xc0000000);
	const auto pcm32_path = root / "pcm32.wav";
	runner.expect(write_fixture(pcm32_path, make_wav({make_chunk("fmt ", make_fmt(1, 1, 8000, 32, 4)),
							    make_chunk("data", pcm32)})),
		      "PCM32: fixture write failed");
	runner.expect(mao_test::read_wav_mono(pcm32_path.string(), samples, sample_rate, error),
		      "PCM32: mono read failed: " + error);
	runner.expect(samples.size() == 2 && near(samples[0], 0.5f) && near(samples[1], -0.5f),
		      "PCM32: signed samples decoded incorrectly");

	Bytes extensible_data;
	append_u16(extensible_data, 0x2000);
	auto extensible_path = root / "extensible_pcm.wav";
	runner.expect(write_fixture(extensible_path,
				    make_wav({make_chunk("fmt ", make_extensible_pcm16_fmt()), make_chunk("data", extensible_data)})),
		      "extensible PCM: fixture write failed");
	runner.expect(mao_test::read_wav_mono(extensible_path.string(), samples, sample_rate, error),
		      "extensible PCM: mono read failed: " + error);
	runner.expect(samples.size() == 1 && near(samples[0], 0.25f), "extensible PCM: subformat was not decoded");
}

void test_malformed_boundaries(Runner &runner, const std::filesystem::path &root)
{
	const Bytes fmt = make_fmt();
	const Bytes data = pcm16_stereo_samples();
	Bytes short_header = {'R', 'I', 'F', 'F', 4, 0, 0, 0};
	check_rejected(runner, root, "short_header", short_header);
	Bytes wrong_magic = make_wav({make_chunk("fmt ", fmt), make_chunk("data", data)});
	wrong_magic[0] = 'R'; wrong_magic[1] = 'I'; wrong_magic[2] = 'F'; wrong_magic[3] = 'X';
	check_rejected(runner, root, "wrong_magic", wrong_magic);
	check_rejected(runner, root, "riff_overrun",
		       make_wav({make_chunk("fmt ", fmt), make_chunk("data", data)},
				static_cast<uint32_t>(12 + make_chunk("fmt ", fmt).size() + make_chunk("data", data).size())));
	check_rejected(runner, root, "truncated_chunk_header", make_wav({Bytes{'J', 'U', 'N', 'K'}}));
	check_rejected(runner, root, "truncated_odd_padding",
		       make_wav({make_chunk("JUNK", {1, 2, 3}, false), make_chunk("fmt ", fmt), make_chunk("data", data)}));
	check_rejected(runner, root, "chunk_payload_overrun",
		       make_wav({make_chunk("fmt ", fmt), make_chunk("data", {0, 0}, true, 40)}));
	check_rejected(runner, root, "short_fmt", make_wav({make_chunk("fmt ", {1, 0, 1, 0, 0, 0, 0, 0}),
								make_chunk("data", data)}));
	check_rejected(runner, root, "missing_fmt", make_wav({make_chunk("data", data)}));
	check_rejected(runner, root, "missing_data", make_wav({make_chunk("fmt ", fmt)}));
	check_rejected(runner, root, "unsupported_format",
		       make_wav({make_chunk("fmt ", make_fmt(6)), make_chunk("data", data)}));
	check_rejected(runner, root, "invalid_alignment",
		       make_wav({make_chunk("fmt ", make_fmt(1, 2, 8000, 16, 2)), make_chunk("data", {0, 0})}));
	check_rejected(runner, root, "partial_frame",
		       make_wav({make_chunk("fmt ", make_fmt()), make_chunk("data", {0, 0, 0})}));
	check_rejected(runner, root, "short_extensible_fmt",
		       make_wav({make_chunk("fmt ", make_fmt(0xfffe, 1, 8000, 16, 2)), make_chunk("data", {0, 0})}));
	Bytes oversized_extensible = make_extensible_pcm16_fmt();
	oversized_extensible[16] = 0xff;
	oversized_extensible[17] = 0xff;
	check_rejected(runner, root, "oversized_extensible_extension",
		       make_wav({make_chunk("fmt ", oversized_extensible), make_chunk("data", {0, 0})}));
	Bytes invalid_extensible_guid = make_extensible_pcm16_fmt();
	invalid_extensible_guid[28] ^= 1;
	check_rejected(runner, root, "invalid_extensible_guid",
		       make_wav({make_chunk("fmt ", invalid_extensible_guid), make_chunk("data", {0, 0})}));
	Bytes mismatched_valid_bits = make_extensible_pcm16_fmt();
	mismatched_valid_bits[18] = 12;
	check_rejected(runner, root, "mismatched_valid_bits",
		       make_wav({make_chunk("fmt ", mismatched_valid_bits), make_chunk("data", {0, 0})}));

	const auto short_audio_path = root / "short_audio.wav";
	runner.expect(write_fixture(short_audio_path,
				    make_wav({make_chunk("fmt ", make_fmt()), make_chunk("data", {0, 0, 0, 0, 0, 0})})),
		      "short audio: fixture write failed");
	std::array<float, 4> window = {};
	uint32_t sample_rate = 123;
	std::string error;
	runner.expect(!mao_test::read_wav_window(short_audio_path.string(), 0, window, sample_rate, error),
		      "short audio: too-short window was accepted");
	runner.expect(sample_rate == 0 && !error.empty(), "short audio: failure did not clear result metadata");
}

void test_failure_outputs_are_reset(Runner &runner, const std::filesystem::path &root)
{
	const auto valid_path = root / "reset_valid.wav";
	runner.expect(write_fixture(valid_path,
				    make_wav({make_chunk("fmt ", make_fmt()), make_chunk("data", pcm16_stereo_samples())})),
		      "output reset: valid fixture write failed");
	mao_test::WavFormat format;
	std::string error = "stale error";
	runner.expect(mao_test::read_wav_format(valid_path.string(), format, error) && error.empty(),
		      "output reset: successful parse retained an old error");

	const auto invalid_path = root / "reset_invalid.wav";
	runner.expect(write_fixture(invalid_path, Bytes{'R', 'I', 'F', 'F'}), "output reset: invalid fixture write failed");
	std::vector<float> samples = {1.0f, 2.0f};
	uint32_t sample_rate = 48000;
	error = "stale error";
	runner.expect(!mao_test::read_wav_mono(invalid_path.string(), samples, sample_rate, error) && samples.empty() &&
			      sample_rate == 0 && !error.empty(),
		      "output reset: failed mono read retained stale output");
}

} // namespace

int main()
{
	Runner runner;
	std::error_code error;
	const auto parent = std::filesystem::temp_directory_path(error);
	if (error) {
		std::fprintf(stderr, "wav_reader: cannot find temporary directory: %s\n", error.message().c_str());
		return 1;
	}
	const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
	const auto root = parent / ("mao_wav_reader_" + std::to_string(stamp));
	if (!std::filesystem::create_directory(root, error) || error) {
		std::fprintf(stderr, "wav_reader: cannot create private fixture directory: %s\n", error.message().c_str());
		return 1;
	}
	test_valid_pcm_and_window_edges(runner, root);
	test_sample_formats(runner, root);
	test_malformed_boundaries(runner, root);
	test_failure_outputs_are_reset(runner, root);
	std::filesystem::remove_all(root, error);
	if (error) {
		std::fprintf(stderr, "wav_reader: fixture cleanup failed: %s\n", error.message().c_str());
		++runner.failures;
	}
	std::printf("wav_reader: %d checks, %d failures\n", runner.checks, runner.failures);
	return runner.failures ? 1 : 0;
}

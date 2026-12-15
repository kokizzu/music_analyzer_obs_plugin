#include "standalone_pcm_ingest.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <vector>

namespace {

void append_le_float(std::vector<uint8_t> &bytes, float value)
{
	uint32_t bits = 0;
	std::memcpy(&bits, &value, sizeof(bits));
	for (unsigned int shift = 0; shift < 32; shift += 8)
		bytes.push_back(static_cast<uint8_t>((bits >> shift) & 0xff));
}

bool close_enough(float left, float right)
{
	return std::fabs(left - right) <= 1.0e-7f;
}

bool check_chunk_pattern(const std::vector<uint8_t> &bytes, const std::vector<float> &expected,
			 const std::vector<std::size_t> &pattern)
{
	std::vector<uint8_t> carry;
	std::vector<float> decoded;
	std::size_t largest_block = 0;
	std::size_t offset = 0;
	std::size_t pattern_index = 0;
	while (offset < bytes.size()) {
		const std::size_t chunk_size = std::min(pattern[pattern_index++ % pattern.size()],
						       bytes.size() - offset);
		if (chunk_size == 0 || !mao::standalone_pcm::decode_f32le_blocks(
			    carry, bytes.data() + offset, chunk_size,
			    [&](const float *samples, std::size_t count) {
				    largest_block = std::max(largest_block, count);
				    decoded.insert(decoded.end(), samples, samples + count);
			    }))
			return false;
		offset += chunk_size;
	}
	if (!carry.empty() || decoded.size() != expected.size() ||
	    largest_block > mao::standalone_pcm::kBlockSamples)
		return false;
	for (std::size_t i = 0; i < expected.size(); ++i) {
		if (!close_enough(decoded[i], expected[i]))
			return false;
	}
	return true;
}

} // namespace

int main()
{
	std::vector<float> input(mao::standalone_pcm::kBlockSamples * 2 + 37);
	std::vector<float> expected(input.size());
	std::vector<uint8_t> bytes;
	bytes.reserve(input.size() * sizeof(float));
	for (std::size_t i = 0; i < input.size(); ++i) {
		input[i] = (static_cast<int>(i % 251) - 125) / 128.0f;
		if (i == 3) input[i] = std::numeric_limits<float>::quiet_NaN();
		if (i == 4) input[i] = std::numeric_limits<float>::infinity();
		if (i == 5) input[i] = -std::numeric_limits<float>::infinity();
		expected[i] = std::isfinite(input[i]) ? input[i] : 0.0f;
		append_le_float(bytes, input[i]);
	}
	for (const std::vector<std::size_t> &pattern : {
		     std::vector<std::size_t>{bytes.size()}, std::vector<std::size_t>{1},
		     std::vector<std::size_t>{3, 5, 7, 64, 8191},
		     std::vector<std::size_t>{4093, 2, 1, 2049}}) {
		if (!check_chunk_pattern(bytes, expected, pattern)) {
			std::fprintf(stderr, "standalone PCM ingestion: decoded samples differed for a chunk pattern\n");
			return 1;
		}
	}

	std::vector<uint8_t> carry;
	std::vector<float> trailing;
	append_le_float(bytes, 0.375f);
	const std::size_t split = bytes.size() - 1;
	if (!mao::standalone_pcm::decode_f32le_blocks(
		    carry, bytes.data(), split,
		    [&](const float *samples, std::size_t count) { trailing.insert(trailing.end(), samples, samples + count); }) ||
	    carry.size() != 3 || trailing.size() != expected.size()) {
		std::fprintf(stderr, "standalone PCM ingestion: incomplete float boundary was not retained\n");
		return 1;
	}
	if (!mao::standalone_pcm::decode_f32le_blocks(
		    carry, bytes.data() + split, 1,
		    [&](const float *samples, std::size_t count) { trailing.insert(trailing.end(), samples, samples + count); }) ||
	    !carry.empty() || trailing.size() != expected.size() + 1 || !close_enough(trailing.back(), 0.375f)) {
		std::fprintf(stderr, "standalone PCM ingestion: split float was not emitted exactly once\n");
		return 1;
	}

	std::printf("standalone PCM ingestion: chunk boundaries and bounded blocks passed\n");
	return 0;
}

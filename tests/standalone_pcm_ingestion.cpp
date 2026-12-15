#include "standalone_pcm_ingest.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

void append_le_float(std::vector<uint8_t> &bytes, float value)
{
	uint32_t bits = 0;
	std::memcpy(&bits, &value, sizeof(bits));
	for (unsigned int shift = 0; shift < 32; shift += 8)
		bytes.push_back(static_cast<uint8_t>((bits >> shift) & 0xff));
}

float float_from_bits(uint32_t bits)
{
	float value = 0.0f;
	std::memcpy(&value, &bits, sizeof(value));
	return value;
}

uint32_t next_random(uint32_t &state)
{
	state ^= state << 13;
	state ^= state >> 17;
	state ^= state << 5;
	return state;
}

bool same_float(float left, float right)
{
	uint32_t left_bits = 0;
	uint32_t right_bits = 0;
	std::memcpy(&left_bits, &left, sizeof(left_bits));
	std::memcpy(&right_bits, &right, sizeof(right_bits));
	return left_bits == right_bits;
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
		if (!same_float(decoded[i], expected[i]))
			return false;
	}
	return true;
}

bool check_incomplete_tails(const std::vector<uint8_t> &bytes, const std::vector<float> &input)
{
	for (std::size_t tail = 1; tail <= 3; ++tail) {
		const std::size_t complete_samples = 17;
		const std::size_t prefix_bytes = complete_samples * sizeof(float) + tail;
		std::vector<uint8_t> carry;
		std::vector<float> decoded;
		if (!mao::standalone_pcm::decode_f32le_blocks(
			    carry, bytes.data(), prefix_bytes,
			    [&](const float *samples, std::size_t count) { decoded.insert(decoded.end(), samples, samples + count); }) ||
		    carry.size() != tail || decoded.size() != complete_samples)
			return false;
		for (std::size_t i = 0; i < complete_samples; ++i) {
			const float expected = std::isfinite(input[i]) ? input[i] : 0.0f;
			if (!same_float(decoded[i], expected))
				return false;
		}
		const std::size_t missing = sizeof(float) - tail;
		const std::size_t final_sample_offset = complete_samples * sizeof(float);
		if (!mao::standalone_pcm::decode_f32le_blocks(
			    carry, bytes.data() + prefix_bytes, missing,
			    [&](const float *samples, std::size_t count) { decoded.insert(decoded.end(), samples, samples + count); }) ||
		    !carry.empty() || decoded.size() != complete_samples + 1)
			return false;
		const float expected = std::isfinite(input[complete_samples]) ? input[complete_samples] : 0.0f;
		if (!same_float(decoded.back(), expected) || final_sample_offset + sizeof(float) > bytes.size())
			return false;
	}
	return true;
}

bool check_invalid_inputs()
{
	unsigned consumed = 0;
	auto consumer = [&](const float *, std::size_t) { ++consumed; };
	std::vector<uint8_t> invalid_carry{1, 2, 3, 4};
	const std::vector<uint8_t> original_invalid_carry = invalid_carry;
	if (mao::standalone_pcm::decode_f32le_blocks(invalid_carry, nullptr, 0, consumer) ||
	    invalid_carry != original_invalid_carry || consumed != 0)
		return false;

	std::vector<uint8_t> partial_carry{0x34, 0x12, 0x80};
	const std::vector<uint8_t> original_partial_carry = partial_carry;
	if (!mao::standalone_pcm::decode_f32le_blocks(partial_carry, nullptr, 0, consumer) ||
	    partial_carry != original_partial_carry || consumed != 0 ||
	    mao::standalone_pcm::decode_f32le_blocks(partial_carry, nullptr, 1, consumer) ||
	    partial_carry != original_partial_carry || consumed != 0)
		return false;

	std::vector<uint8_t> empty_carry;
	return mao::standalone_pcm::decode_f32le_blocks(empty_carry, nullptr, 0, consumer) &&
	       empty_carry.empty() && consumed == 0;
}

} // namespace

int main()
{
	std::vector<float> input(mao::standalone_pcm::kBlockSamples * 2 + 37);
	std::vector<float> expected(input.size());
	std::vector<uint8_t> bytes;
	bytes.reserve(input.size() * sizeof(float));
	constexpr uint32_t pcm_seed = 0x7a5b19e3u;
	uint32_t pcm_state = pcm_seed;
	const uint32_t special_bits[] = {
		0x00000000u, 0x80000000u, 0x00000001u, 0x007fffffu, 0x00800000u,
		0x7f7fffffu, 0xff7fffffu, 0x7f800000u, 0xff800000u, 0x7fc00001u,
		0xffc12345u, 0x7f800001u,
	};
	for (std::size_t i = 0; i < input.size(); ++i) {
		input[i] = i < sizeof(special_bits) / sizeof(special_bits[0])
			? float_from_bits(special_bits[i]) : float_from_bits(next_random(pcm_state));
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

	constexpr uint32_t chunk_seed = 0x4d7f35a1u;
	uint32_t chunk_state = chunk_seed;
	for (unsigned case_index = 0; case_index < 128; ++case_index) {
		std::vector<std::size_t> pattern;
		for (unsigned part = 0; part < 12; ++part)
			pattern.push_back(1 + next_random(chunk_state) % 8192);
		if (!check_chunk_pattern(bytes, expected, pattern)) {
			std::fprintf(stderr,
				     "standalone PCM ingestion: generated chunk case %u failed (chunks=0x%08x pcm=0x%08x)\n",
				     case_index, chunk_seed, pcm_seed);
			return 1;
		}
	}
	if (!check_incomplete_tails(bytes, input) || !check_invalid_inputs()) {
		std::fprintf(stderr, "standalone PCM ingestion: incomplete-tail or invalid-input contract failed\n");
		return 1;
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
	    !carry.empty() || trailing.size() != expected.size() + 1 || !same_float(trailing.back(), 0.375f)) {
		std::fprintf(stderr, "standalone PCM ingestion: split float was not emitted exactly once\n");
		return 1;
	}

	std::printf("standalone PCM ingestion: 128 generated chunk cases (seeds=0x%08x/0x%08x), non-finite values, tails, and bounded blocks passed\n",
		    chunk_seed, pcm_seed);
	return 0;
}

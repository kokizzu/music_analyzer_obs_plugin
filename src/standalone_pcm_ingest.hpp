#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace mao::standalone_pcm {

constexpr std::size_t kBlockSamples = 1024;
static_assert(sizeof(float) == sizeof(uint32_t), "standalone PCM input requires 32-bit float samples");

inline float decode_f32le_sample(const uint8_t *bytes)
{
	const uint32_t bits = static_cast<uint32_t>(bytes[0]) |
		(static_cast<uint32_t>(bytes[1]) << 8) |
		(static_cast<uint32_t>(bytes[2]) << 16) |
		(static_cast<uint32_t>(bytes[3]) << 24);
	float sample = 0.0f;
	std::memcpy(&sample, &bits, sizeof(sample));
	return std::isfinite(sample) ? sample : 0.0f;
}

inline void decode_f32le_samples(float *destination, const uint8_t *bytes, std::size_t count)
{
#if defined(_WIN32) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
	std::memcpy(destination, bytes, count * sizeof(float));
	for (std::size_t index = 0; index < count; ++index)
		if (!std::isfinite(destination[index])) destination[index] = 0.0f;
#else
	for (std::size_t index = 0; index < count; ++index)
		destination[index] = decode_f32le_sample(bytes + index * sizeof(float));
#endif
}

// Decode arbitrary byte chunks into bounded, contiguous float blocks. Incomplete
// trailing bytes stay in carry until the next call, so OS read boundaries do
// not change the PCM sequence.
template<class Consumer>
bool decode_f32le_blocks(std::vector<uint8_t> &carry, const uint8_t *data, std::size_t byte_count,
			 Consumer &&consume)
{
	if (carry.size() >= sizeof(float) || (!data && byte_count != 0))
		return false;

	std::array<float, kBlockSamples> block;
	std::size_t block_count = 0;
	auto flush = [&]() {
		if (block_count == 0)
			return;
		consume(block.data(), block_count);
		block_count = 0;
	};
	auto append_sample = [&](float sample) {
		block[block_count++] = sample;
		if (block_count == block.size())
			flush();
	};

	std::size_t offset = 0;
	if (!carry.empty()) {
		const std::size_t needed = sizeof(float) - carry.size();
		const std::size_t take = std::min(needed, byte_count);
		if (take != 0) {
			carry.insert(carry.end(), data, data + take);
			offset += take;
		}
		if (carry.size() == sizeof(float)) {
			append_sample(decode_f32le_sample(carry.data()));
			carry.clear();
		}
	}

	const std::size_t complete_bytes = ((byte_count - offset) / sizeof(float)) * sizeof(float);
	std::size_t local = 0;
	while (local < complete_bytes) {
		const std::size_t count = std::min(block.size() - block_count,
						    (complete_bytes - local) / sizeof(float));
		decode_f32le_samples(block.data() + block_count, data + offset + local, count);
		block_count += count;
		local += count * sizeof(float);
		if (block_count == block.size())
			flush();
	}
	offset += complete_bytes;
	if (offset < byte_count)
		carry.insert(carry.end(), data + offset, data + byte_count);
	flush();
	return true;
}

} // namespace mao::standalone_pcm

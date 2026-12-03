#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>

namespace mao {

// Associate accepted worker sequences with their original causal input end.
// Wall time also expires results when the analyzer skips idle audio or stalls.
class BasicPitchResultTiming {
public:
	static constexpr std::size_t kCapacity = 16;

	void reset() { stamps_ = {}; last_sequence_ = last_sample_ = last_clock_ = 0; }

	bool record(uint64_t sequence, uint64_t sample_end, uint64_t clock_ms)
	{
		if (!sequence || sequence <= last_sequence_ || sample_end < last_sample_ || clock_ms < last_clock_)
			return false;
		stamps_[sequence % kCapacity] = {sequence, sample_end, clock_ms};
		last_sequence_ = sequence;
		last_sample_ = sample_end;
		last_clock_ = clock_ms;
		return true;
	}

	std::optional<double> age_ms(uint64_t sequence, uint64_t sample_now,
				    uint32_t sample_rate, uint64_t clock_now_ms,
				    uint32_t maximum_age_ms = 500) const
	{
		if (!sequence || !sample_rate)
			return std::nullopt;
		const Stamp &stamp = stamps_[sequence % kCapacity];
		if (stamp.sequence != sequence || sample_now < stamp.sample_end || clock_now_ms < stamp.clock_ms)
			return std::nullopt;
		const double source_age = (sample_now - stamp.sample_end) * 1000.0 / sample_rate;
		const double wall_age = static_cast<double>(clock_now_ms - stamp.clock_ms);
		const double age = std::max(source_age, wall_age);
		return age <= maximum_age_ms ? std::optional<double>(age) : std::nullopt;
	}

private:
	struct Stamp { uint64_t sequence = 0, sample_end = 0, clock_ms = 0; };
	std::array<Stamp, kCapacity> stamps_ = {};
	uint64_t last_sequence_ = 0, last_sample_ = 0, last_clock_ = 0;
};

} // namespace mao

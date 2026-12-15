#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace mao {

class BoundedLatencySummary {
public:
	static constexpr std::size_t kCapacity = 64;

	struct Summary {
		uint64_t total_samples = 0;
		std::size_t retained_samples = 0;
		double p50_ms = 0.0;
		double p95_ms = 0.0;
		double p99_ms = 0.0;
		double max_ms = 0.0;
	};

	bool record(double milliseconds)
	{
		if (!std::isfinite(milliseconds) || milliseconds < 0.0)
			return false;
		samples_[next_] = milliseconds;
		next_ = (next_ + 1) % kCapacity;
		if (retained_ < kCapacity)
			++retained_;
		++total_;
		return true;
	}

	Summary summarize() const
	{
		Summary result;
		result.total_samples = total_;
		result.retained_samples = retained_;
		if (!retained_)
			return result;

		std::array<double, kCapacity> ordered = samples_;
		std::sort(ordered.begin(), ordered.begin() + static_cast<std::ptrdiff_t>(retained_));
		result.p50_ms = ordered[percentile_index(retained_, 50)];
		result.p95_ms = ordered[percentile_index(retained_, 95)];
		result.p99_ms = ordered[percentile_index(retained_, 99)];
		result.max_ms = ordered[retained_ - 1];
		return result;
	}

	void reset()
	{
		samples_ = {};
		next_ = 0;
		retained_ = 0;
		total_ = 0;
	}

private:
	static std::size_t percentile_index(std::size_t count, std::size_t percentile)
	{
		const std::size_t rank = (count * percentile + 99) / 100;
		return std::max<std::size_t>(1, rank) - 1;
	}

	std::array<double, kCapacity> samples_ = {};
	std::size_t next_ = 0;
	std::size_t retained_ = 0;
	uint64_t total_ = 0;
};

} // namespace mao

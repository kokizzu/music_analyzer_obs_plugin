#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mao {
namespace pcm_tempo {
class History {
public:
	// Only the newest hop is new PCM in an overlapping analysis window.
	// Invalid input and rate changes cannot retain evidence from an old context.
	bool push_window(const float *samples, std::size_t count, uint32_t rate, double interval)
	{
		if (!samples || count == 0 || rate < 8000 || rate > 192000 ||
		    !std::isfinite(interval) || interval <= 0 || interval > 3) {
			reset();
			return false;
		}
		const std::size_t fresh = std::max<std::size_t>(1,
			static_cast<std::size_t>(std::floor(rate * interval + .5)));
		if (count < fresh) {
			// The omitted samples are a gap, not a shorter continuous hop.
			reset();
			return false;
		}
		const float *begin = samples + count - fresh;
		for (std::size_t i = 0; i < fresh; ++i) if (!std::isfinite(begin[i])) {
			reset();
			return false;
		}
		if (rate != rate_) {
			buffer_.assign(static_cast<std::size_t>(rate) * 3, 0);
			rate_ = rate;
			count_ = write_ = 0;
		}
		for (std::size_t i = 0; i < fresh; ++i) {
			buffer_[write_] = begin[i];
			write_ = (write_ + 1) % buffer_.size();
		}
		count_ = std::min(count_ + fresh, buffer_.size());
		return true;
	}
	bool copy_recent(std::vector<float> &out) const
	{
		if (buffer_.empty() || count_ != buffer_.size()) { out.clear(); return false; }
		return copy_available(out);
	}
	// Partial history warms the spectral cache; it cannot authorize correction.
	bool copy_available(std::vector<float> &out) const
	{
		if (count_ == 0) { out.clear(); return false; }
		out.resize(count_);
		if (count_ < buffer_.size()) {
			std::copy(buffer_.begin(), buffer_.begin() + count_, out.begin());
			return true;
		}
		const std::size_t tail = count_ - write_;
		std::copy(buffer_.begin() + write_, buffer_.end(), out.begin());
		std::copy(buffer_.begin(), buffer_.begin() + write_, out.begin() + tail);
		return true;
	}
	void reset() { buffer_.clear(); rate_ = 0; count_ = write_ = 0; }
	std::size_t samples() const { return count_; }
	uint32_t sample_rate() const { return rate_; }
private:
	std::vector<float> buffer_;
	uint32_t rate_ = 0;
	std::size_t count_ = 0, write_ = 0;
};
} // namespace pcm_tempo
} // namespace mao

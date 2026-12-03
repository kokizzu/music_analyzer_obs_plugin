#pragma once

#include <cmath>

namespace mao {

class AudioActivityGate {
public:
	void reset() noexcept
	{
		audible_ = false;
		entered_silence_ = false;
	}

	bool update(float rms, float threshold) noexcept
	{
		const bool next_audible = std::isfinite(rms) && std::isfinite(threshold) && rms > threshold;
		entered_silence_ = audible_ && !next_audible;
		audible_ = next_audible;
		return audible_;
	}

	bool entered_silence() const noexcept { return entered_silence_; }
	bool audible() const noexcept { return audible_; }

private:
	bool audible_ = false;
	bool entered_silence_ = false;
};

} // namespace mao

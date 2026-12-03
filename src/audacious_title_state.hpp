#pragma once
#include "audacious_title.hpp"

namespace mao {
// Publish stable main-window observations without restarting the marquee on
// unchanged titles or brief window-query failures.
class AudaciousTitleState {
public:
	bool update(const AudaciousNowPlaying &next)
	{
		if (next.running == current.running && next.song_title == current.song_title) {
			count_ = 0;
			return false;
		}
		if (next.running != pending_.running || next.song_title != pending_.song_title) {
			pending_ = next;
			count_ = 0;
		}
		const unsigned required = next.song_title.empty() ? 3 : 2;
		if (++count_ < required) return false;
		current = next;
		count_ = 0;
		return true;
	}
	AudaciousNowPlaying current;
private:
	AudaciousNowPlaying pending_;
	unsigned count_ = 0;
};
} // namespace mao

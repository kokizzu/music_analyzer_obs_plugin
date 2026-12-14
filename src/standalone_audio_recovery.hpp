#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mao::standalone_audio {

inline bool active_sdl_capture_was_removed(bool is_capture_event, uint32_t removed_device,
					   uint32_t active_capture)
{
	return is_capture_event && active_capture != 0 && removed_device == active_capture;
}

inline uint32_t recovery_retry_delay_ms(uint32_t attempt)
{
	const uint32_t backoff_shift = std::min<uint32_t>(attempt, 3);
	return std::min<uint32_t>(2000u, 250u << backoff_shift);
}

template <typename Source, typename SameSource>
std::vector<std::size_t> recovery_attempt_order(const std::vector<Source> &available,
						const Source &active_source,
						std::size_t preferred_fallback,
						SameSource same_source)
{
	std::vector<std::size_t> order;
	const auto add = [&](std::size_t index) {
		if (index < available.size() && std::find(order.begin(), order.end(), index) == order.end())
			order.push_back(index);
	};
	for (std::size_t index = 0; index < available.size(); ++index) {
		if (same_source(available[index], active_source)) {
			add(index);
			break;
		}
	}
	add(preferred_fallback);
	for (std::size_t index = 0; index < available.size(); ++index)
		add(index);
	return order;
}

template <typename Source, typename SameSource, typename OpenSource>
bool try_reopen_source(const std::vector<Source> &available, const Source &active_source,
		       std::size_t preferred_fallback, SameSource same_source,
		       OpenSource open_source)
{
	for (std::size_t index : recovery_attempt_order(available, active_source, preferred_fallback, same_source)) {
		if (open_source(index))
			return true;
	}
	return false;
}

} // namespace mao::standalone_audio

#include "capture_queue.hpp"
#include <cassert>

int main()
{
	std::vector<float> queue;
	assert(mao::append_capture_samples(queue, {1, 2}, 4) == 0);
	assert(mao::append_capture_samples(queue, {3, 4}, 4) == 0);
	assert((queue == std::vector<float>{1, 2, 3, 4}));
	assert(mao::append_capture_samples(queue, {5, 6}, 4) == 2);
	assert((queue == std::vector<float>{3, 4, 5, 6}));
	assert(mao::append_capture_samples(queue, {7, 8, 9, 10, 11}, 4) == 5);
	assert((queue == std::vector<float>{8, 9, 10, 11}));
	assert(mao::append_capture_samples(queue, {}, 4) == 0);
	assert(mao::append_capture_samples(queue, {12}, 0) == 5);
	assert(queue.empty());
}

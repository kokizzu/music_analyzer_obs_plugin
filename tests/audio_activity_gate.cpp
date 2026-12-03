#include "audio_activity_gate.hpp"

#include <cassert>

int main()
{
	mao::AudioActivityGate gate;
	assert(!gate.audible());
	assert(!gate.update(0.0f, 0.001f));
	assert(!gate.entered_silence());
	assert(gate.update(0.01f, 0.001f));
	assert(gate.audible());
	assert(!gate.entered_silence());
	assert(!gate.update(0.0001f, 0.001f));
	assert(gate.entered_silence());
	assert(!gate.update(0.0001f, 0.001f));
	assert(!gate.entered_silence());
	assert(gate.update(0.01f, 0.001f));
	assert(gate.audible());
	assert(!gate.entered_silence());
	gate.reset();
	assert(!gate.audible());
	return 0;
}

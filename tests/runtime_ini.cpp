#include "runtime_ini.hpp"
#include <cassert>
#include <fstream>
#include <iostream>

int main(int argc, char **argv)
{
	assert(argc == 2);
	const std::string path = argv[1];
	unsigned warnings = 0;
	auto warn = [&](const std::string &) { ++warnings; };
	assert(mao::read_runtime_ini(path + ".missing", warn).empty());
	assert(warnings == 0);
	{
		std::ofstream out(path);
		out << "\xef\xbb\xbf; comment\r\n[standalone]\r\ndebug-audio = true\r\n"
		       "device=\"USB #1; stereo\"\nwidth=900\nwidth=1000\nwrong line\n"
		       "[obs_filter]\nmaster_audio_fallback=false";
	}
	auto ini = mao::read_runtime_ini(path, warn);
	assert(warnings == 1);
	assert(ini["standalone"]["debug_audio"] == "true");
	assert(ini["standalone"]["device"] == "USB #1; stereo");
	assert(ini["standalone"]["width"] == "1000");
	bool value = true;
	assert(mao::ini_bool(ini["obs_filter"]["master_audio_fallback"], value) && !value);
	assert(!mao::ini_bool("maybe", value));
	std::cout << "INI parsing tests passed\n";
}

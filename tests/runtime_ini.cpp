#include "runtime_ini.hpp"
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

uint32_t next_random(uint32_t &state)
{
	state ^= state << 13;
	state ^= state >> 17;
	state ^= state << 5;
	return state;
}

void check_boolean_values()
{
	for (const auto &entry : std::vector<std::pair<std::string, bool>>{
		     {"true", true}, {"1", true}, {"yes", true}, {"on", true},
		     {"false", false}, {"0", false}, {"no", false}, {"off", false}}) {
		bool value = !entry.second;
		assert(mao::ini_bool(entry.first, value));
		assert(value == entry.second);
	}

	for (const char *invalid : {"", "TRUE", "False", "maybe", " true", "false ", "2", "off\n"}) {
		bool value = true;
		assert(!mao::ini_bool(invalid, value));
		assert(value);
		value = false;
		assert(!mao::ini_bool(invalid, value));
		assert(!value);
	}
}

void check_generated_ini(const std::string &path)
{
	constexpr uint32_t seed = 0x91e10da5u;
	uint32_t state = seed;
	unsigned malformed = 0;
	constexpr unsigned entries = 128;
	const std::string long_value(65536, 'x');
	{
		std::ofstream out(path, std::ios::binary);
		assert(out.good());
		for (unsigned i = 0; i < entries; ++i) {
			const uint32_t token = next_random(state);
			const std::string section = "section_" + std::to_string(i);
			const std::string key = "key_" + std::to_string(i);
			const std::string value = (i % 4 == 0)
				? "quoted_" + std::to_string(token) + ";# preserved"
				: "value_" + std::to_string(token);
			out << '[' << section << "]\r\n"
			    << "  " << key << " \t= \t";
			if (i % 4 == 0) out << '"' << value << '"';
			else out << value;
			out << " \t\r\n";
			if (i % 13 == 0) {
				out << "malformed generated row " << i << "\r\n";
				++malformed;
			}
		}
		out << "[generated_tail]\nlong_value=" << long_value;
	}

	unsigned warnings = 0;
	const mao::RuntimeIni parsed = mao::read_runtime_ini(path, [&](const std::string &) { ++warnings; });
	assert(warnings == malformed);
	state = seed;
	for (unsigned i = 0; i < entries; ++i) {
		const uint32_t token = next_random(state);
		const std::string expected = (i % 4 == 0)
			? "quoted_" + std::to_string(token) + ";# preserved"
			: "value_" + std::to_string(token);
		assert(parsed.at("section_" + std::to_string(i)).at("key_" + std::to_string(i)) == expected);
	}
	assert(parsed.at("generated_tail").at("long_value") == long_value);
	std::cout << "INI generated corpus passed (seed=0x" << std::hex << seed << std::dec
		  << ", entries=" << entries << ", malformed=" << malformed << ")\n";
}

} // namespace

int main(int argc, char **argv)
{
	assert(argc == 2);
	const std::string path = argv[1];
	check_boolean_values();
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
	check_generated_ini(path + ".generated");
	std::cout << "INI parsing tests passed\n";
}

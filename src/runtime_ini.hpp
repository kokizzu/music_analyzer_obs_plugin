#pragma once

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <functional>
#include <map>
#include <string>

namespace mao {
using IniSection = std::map<std::string, std::string>;
using RuntimeIni = std::map<std::string, IniSection>;

inline std::string ini_trim(const std::string &value)
{
	const auto first = value.find_first_not_of(" \t\r\n");
	if (first == std::string::npos) return {};
	return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}

inline bool ini_bool(const std::string &value, bool &out)
{
	if (value == "true" || value == "1" || value == "yes" || value == "on") { out = true; return true; }
	if (value == "false" || value == "0" || value == "no" || value == "off") { out = false; return true; }
	return false;
}

// Missing optional files are normal. Malformed/unreadable files are reported;
// callers keep the last valid/default value for a rejected entry.
inline RuntimeIni read_runtime_ini(const std::string &path,
	const std::function<void(const std::string &)> &warning)
{
	RuntimeIni result;
	FILE *file = std::fopen(path.c_str(), "rb");
	if (!file) {
		if (errno != ENOENT) warning(path + ": " + std::strerror(errno));
		return result;
	}
	std::string section = "standalone", line;
	unsigned number = 0;
	auto consume = [&]() {
		++number;
		if (number == 1 && line.compare(0, 3, "\xef\xbb\xbf") == 0) line.erase(0, 3);
		line = ini_trim(line);
		if (line.empty() || line[0] == ';' || line[0] == '#') return;
		const auto equal = line.find('=');
		if (line.front() == '[' && line.back() == ']') {
			section = ini_trim(line.substr(1, line.size() - 2));
		} else if (equal != std::string::npos && equal > 0) {
			auto key = ini_trim(line.substr(0, equal));
			std::replace(key.begin(), key.end(), '-', '_');
			auto value = ini_trim(line.substr(equal + 1));
			if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
				value = value.substr(1, value.size() - 2);
			if (!key.empty()) { result[section][key] = value; return; }
		} else { warning(path + ": malformed line " + std::to_string(number)); }
	};
	int ch;
	while ((ch = std::fgetc(file)) != EOF) {
		if (ch == '\n') { consume(); line.clear(); }
		else line.push_back(static_cast<char>(ch));
	}
	if (!line.empty()) consume();
	if (std::ferror(file)) warning(path + ": read failed");
	std::fclose(file);
	return result;
}
} // namespace mao

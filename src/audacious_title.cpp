#include "audacious_title.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

#if defined(__linux__)
#include <dirent.h>
#endif
#if defined(__unix__) || defined(__APPLE__)
#include <sys/wait.h>
#endif

namespace mao {
namespace {

struct CommandResult {
	int exit_code = -1;
	std::string output;
};

std::string trim(std::string value)
{
	const auto not_space = [](unsigned char c) { return !std::isspace(c); };
	value.erase(value.begin(), std::find_if(value.begin(), value.end(), not_space));
	value.erase(std::find_if(value.rbegin(), value.rend(), not_space).base(), value.end());
	return value;
}

std::string lower_ascii(std::string value)
{
	for (char &c : value)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return value;
}

bool ends_with_case_insensitive(const std::string &value, const std::string &suffix)
{
	if (suffix.size() > value.size())
		return false;
	return lower_ascii(value.substr(value.size() - suffix.size())) == lower_ascii(suffix);
}

std::string collapse_whitespace(const std::string &value)
{
	std::string output;
	output.reserve(value.size());
	bool pending_space = false;
	for (unsigned char c : value) {
		if (c < 0x80 && std::isspace(c)) {
			pending_space = !output.empty();
			continue;
		}
		if (pending_space)
			output.push_back(' ');
		output.push_back(static_cast<char>(c));
		pending_space = false;
	}
	return trim(output);
}

std::size_t utf8_sequence_length(unsigned char lead)
{
	if (lead < 0x80)
		return 1;
	if ((lead & 0xe0) == 0xc0)
		return 2;
	if ((lead & 0xf0) == 0xe0)
		return 3;
	if ((lead & 0xf8) == 0xf0)
		return 4;
	return 0;
}

std::string visualizer_safe_utf8(const std::string &value)
{
	std::string output;
	output.reserve(value.size());
	for (std::size_t i = 0; i < value.size();) {
		const unsigned char c = static_cast<unsigned char>(value[i]);
		if (c < 0x80) {
			if (c >= 0x20 && c != 0x7f)
				output.push_back(static_cast<char>(c));
			else if (!output.empty() && output.back() != ' ')
				output.push_back(' ');
			++i;
			continue;
		}

		const std::size_t length = utf8_sequence_length(c);
		bool valid = length > 1 && i + length <= value.size();
		for (std::size_t j = 1; valid && j < length; ++j) {
			if ((static_cast<unsigned char>(value[i + j]) & 0xc0) != 0x80)
				valid = false;
		}
		if (!valid) {
			output.push_back('?');
			++i;
			continue;
		}
		output.append(value, i, length);
		i += length;
	}
	return collapse_whitespace(output);
}

std::vector<std::string> utf8_units(const std::string &value)
{
	std::vector<std::string> units;
	for (std::size_t i = 0; i < value.size();) {
		const unsigned char c = static_cast<unsigned char>(value[i]);
		std::size_t length = utf8_sequence_length(c);
		if (length == 0 || i + length > value.size())
			length = 1;
		bool valid = true;
		for (std::size_t j = 1; j < length; ++j) {
			if ((static_cast<unsigned char>(value[i + j]) & 0xc0) != 0x80) {
				valid = false;
				break;
			}
		}
		if (!valid)
			length = 1;
		units.emplace_back(value.substr(i, length));
		i += length;
	}
	return units;
}

CommandResult run_command(const char *command)
{
	CommandResult result;
#if defined(__unix__) || defined(__APPLE__)
	FILE *pipe = popen(command, "r");
	if (!pipe)
		return result;

	char buffer[512] = {};
	while (std::fgets(buffer, sizeof(buffer), pipe)) {
		if (result.output.size() >= 65536)
			break;
		result.output += buffer;
	}
	const int status = pclose(pipe);
	if (status >= 0 && WIFEXITED(status))
		result.exit_code = WEXITSTATUS(status);
#else
	(void)command;
#endif
	return result;
}

bool is_decimal_pid(const char *name)
{
	if (!name || !*name)
		return false;
	for (const unsigned char *p = reinterpret_cast<const unsigned char *>(name); *p; ++p) {
		if (!std::isdigit(*p))
			return false;
	}
	return true;
}

bool audacious_process_running()
{
#if defined(__linux__)
	DIR *proc = opendir("/proc");
	if (!proc)
		return false;

	bool found = false;
	while (dirent *entry = readdir(proc)) {
		if (!is_decimal_pid(entry->d_name))
			continue;
		const std::string path = std::string("/proc/") + entry->d_name + "/comm";
		FILE *file = std::fopen(path.c_str(), "r");
		if (!file)
			continue;
		char comm[64] = {};
		const bool read_ok = std::fgets(comm, sizeof(comm), file) != nullptr;
		std::fclose(file);
		if (read_ok && trim(comm) == "audacious") {
			found = true;
			break;
		}
	}
	closedir(proc);
	return found;
#else
	return false;
#endif
}

std::string main_audacious_wmctrl_title(const std::string &output,
	const std::function<std::string(const std::string &)> &window_properties)
{
	std::istringstream lines(output);
	std::string line;
	std::string main_title;
	unsigned matches = 0;

	while (std::getline(lines, line)) {
		std::istringstream fields(line);
		std::string window_id;
		std::string desktop;
		std::string window_class;
		std::string host;
		if (!(fields >> window_id >> desktop >> window_class >> host))
			continue;
		if (lower_ascii(window_class) != "audacious.audacious")
			continue;
		// Only a validated numeric XID may be passed to the property command.
		if (window_id.size() < 3 || window_id.compare(0, 2, "0x") != 0 ||
		    !std::all_of(window_id.begin() + 2, window_id.end(), [](unsigned char c) { return std::isxdigit(c); }))
			continue;

		std::string title;
		std::getline(fields, title);
		title = trim(title);
		if (title.empty())
			continue;

		const auto properties = window_properties(window_id);
		std::istringstream property_lines(properties);
		std::string property;
		bool main_role = false;
		while (std::getline(property_lines, property))
			if (trim(property) == "WM_WINDOW_ROLE(STRING) = \"mainwindow\"") main_role = true;
		if (!main_role) continue;
		main_title = title;
		++matches;
	}

	// Ambiguity is not a reason to pick whichever title happens to be longer.
	return matches == 1 ? main_title : std::string{};
}

} // namespace

std::string find_audacious_main_window_title(const std::string &wmctrl_output,
	const std::function<std::string(const std::string &)> &window_properties)
{
	return main_audacious_wmctrl_title(wmctrl_output, window_properties);
}

std::string extract_audacious_song_title(const std::string &titlebar)
{
	std::string title = collapse_whitespace(titlebar);
	if (title.empty())
		return {};

	static constexpr const char *kSuffixes[] = {" - Audacious", " [Audacious]"};
	for (const char *suffix : kSuffixes) {
		if (ends_with_case_insensitive(title, suffix)) {
			title.resize(title.size() - std::char_traits<char>::length(suffix));
			title = trim(title);
			break;
		}
	}
	if (lower_ascii(title).rfind("audacious - ", 0) == 0)
		title.erase(0, std::char_traits<char>::length("Audacious - "));

	std::vector<std::string> parts;
	std::size_t start = 0;
	while (start <= title.size()) {
		const std::size_t separator = title.find(" - ", start);
		parts.push_back(trim(title.substr(start, separator == std::string::npos ? std::string::npos : separator - start)));
		if (separator == std::string::npos)
			break;
		start = separator + 3;
	}

	std::string song;
	if (parts.size() >= 3) {
		song = parts[2];
		for (std::size_t i = 3; i < parts.size(); ++i) {
			song += " - ";
			song += parts[i];
		}
	} else if (parts.size() == 2) {
		song = parts[1];
	} else {
		song = title;
	}

	// Audacious appends the duration to the main window title. Keep only
	// the title before the first valid (MM:SS), then apply existing cleanup.
	for (std::size_t open = song.find('('); open != std::string::npos; open = song.find('(', open + 1)) {
		const auto close = song.find(')', open + 1);
		if (close == std::string::npos) break;
		const auto time = song.substr(open + 1, close - open - 1);
		const auto colon = time.find(':');
		if (colon == std::string::npos || colon < 1 || colon + 3 != time.size()) continue;
		const auto digit = [](unsigned char c) { return c >= '0' && c <= '9'; };
		if (!std::all_of(time.begin(), time.begin() + colon, digit) ||
		    !digit(time[colon + 1]) || !digit(time[colon + 2]) || time[colon + 1] > '5') continue;
		song.resize(open);
		break;
	}
	return visualizer_safe_utf8(strip_audacious_presentation_qualifiers(trim(song)));
}

std::string make_scrolling_title(const std::string &title, std::size_t width, std::size_t offset)
{
	if (width == 0 || title.empty())
		return {};
	const std::vector<std::string> title_units = utf8_units(title);
	if (title_units.size() <= width)
		return title;

	std::vector<std::string> loop = title_units;
	const std::vector<std::string> gap_units = utf8_units("   ---   ");
	loop.insert(loop.end(), gap_units.begin(), gap_units.end());
	offset %= loop.size();
	std::string output;
	for (std::size_t i = 0; i < width; ++i)
		output += loop[(offset + i) % loop.size()];
	return output;
}

AudaciousNowPlaying read_audacious_now_playing()
{
	AudaciousNowPlaying now_playing;
#if defined(__linux__)
	now_playing.running = audacious_process_running();
	if (!now_playing.running)
		return now_playing;

	const auto windows = run_command("timeout 2s wmctrl -lx");
	if (windows.exit_code != 0) return now_playing;
	now_playing.window_title = find_audacious_main_window_title(windows.output, [](const std::string &id) {
		const std::string command = "timeout 2s xprop -id " + id + " WM_WINDOW_ROLE";
		const auto properties = run_command(command.c_str());
		return properties.exit_code == 0 ? properties.output : std::string{};
	});
	// The main window title is the sole authority. Keep the established title
	// cleanup, but never substitute song metadata, filenames, or another window.
	now_playing.song_title = clean_audacious_title(extract_audacious_song_title(now_playing.window_title));
#else
	now_playing.running = false;
#endif
	return now_playing;
}

} // namespace mao

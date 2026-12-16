#include "analyzer.hpp"
#include "runtime_ini.hpp"
#include "sdl_capture_backlog.hpp"
#include "standalone_diagnostics.hpp"
#include "standalone_latency.hpp"
#include "standalone_pcm_ingest.hpp"
#include "standalone_audio_recovery.hpp"
#include "capture_diagnostics.hpp"
#include "stereo_downmix.hpp"
#ifdef MAO_STANDALONE_BASS_GUITAR
#include "app_icon_bass_guitar_rgba.hpp"
#else
#include "app_icon_rgba.hpp"
#endif
#include "visualizer_renderer.hpp"

#ifndef MAO_STANDALONE_WITH_SDL
#define MAO_STANDALONE_WITH_SDL 0
#endif

#ifndef MAO_STANDALONE_VERSION
#define MAO_STANDALONE_VERSION "unknown"
#endif

#if MAO_STANDALONE_WITH_SDL
#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wold-style-cast"
#endif
#include <SDL.h>
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif
#else
#error "music-analyzer-standalone requires MAO_STANDALONE_WITH_SDL=1 and SDL2 development headers"
#endif

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <string>
#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#include <io.h>
#define STDIN_FILENO 0
#else
#include <poll.h>
#include <csignal>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif
#include <thread>
#include <vector>
#include "windows_hardware_control.hpp"
#include "windows_loopback.hpp"
#include "windows_input_capture.hpp"

namespace mao {
struct SourceTempoDiagnostics {
	static std::size_t pcm_count(const AnalysisEngine &engine) { return engine.pcm_tempo_history_.samples(); }
	static std::size_t cached_pcm_count(const AnalysisEngine &engine) { return engine.pcm_spectral_cache_.pcm.size(); }
};
}

namespace {

constexpr float kPi = 3.14159265358979323846f;
constexpr const char *kFfmpegLogLevel = "quiet";
constexpr float kStandaloneSilenceRms = 0.0025f;
constexpr float kStandaloneSilenceDrainSeconds = 2.2f;
constexpr uint32_t kStandaloneActiveLoopDelayMs = 2;
constexpr uint32_t kStandaloneIdleLoopDelayMs = 12;
constexpr float kStandaloneIdleAnalysisSeconds = 1.0f;
constexpr float kStandaloneIdleFrameSeconds = 0.5f;
constexpr float kRuntimeMetricsIntervalSeconds = 1.0f;

#if !defined(_WIN32)
void open_portable_diagnostic_log()
{
	char *preference_path = SDL_GetPrefPath("kokizzu", "music_analyzer_obs_plugin");
	if (!preference_path) {
		std::fprintf(stderr, "Cannot resolve standalone diagnostic directory: %s\n", SDL_GetError());
		return;
	}
	const std::string log_path = std::string(preference_path) + "standalone.log";
	SDL_free(preference_path);

	bool previous_run_incomplete = false;
	if (FILE *previous_log = std::fopen(log_path.c_str(), "rb")) {
		constexpr long kDiagnosticTailBytes = 65536;
		std::array<char, kDiagnosticTailBytes> tail = {};
		if (std::fseek(previous_log, 0, SEEK_END) == 0) {
			const long file_size = std::ftell(previous_log);
			const long offset = file_size > kDiagnosticTailBytes ? file_size - kDiagnosticTailBytes : 0;
			if (file_size >= 0 && std::fseek(previous_log, offset, SEEK_SET) == 0) {
				const std::size_t bytes_read = std::fread(tail.data(), 1, tail.size(), previous_log);
				const std::string previous_text(tail.data(), bytes_read);
				const std::size_t last_start = previous_text.rfind("=== standalone run started");
				const std::size_t last_exit = previous_text.rfind("standalone exit status:");
				previous_run_incomplete = last_start != std::string::npos &&
					(last_exit == std::string::npos || last_start > last_exit);
			}
		}
		std::fclose(previous_log);
	}
	std::error_code rotation_error;
	const mao::DiagnosticLogRotation rotation =
		mao::rotate_standalone_diagnostic_log(log_path.c_str(), rotation_error);

	FILE *log = std::fopen(log_path.c_str(), "ab");
	if (!log) {
		std::fprintf(stderr, "Cannot open standalone diagnostic log '%s': %s\n",
			     log_path.c_str(), std::strerror(errno));
		return;
	}
	std::fprintf(stderr, "standalone diagnostics are being written to %s\n", log_path.c_str());
	if (dup2(fileno(log), STDERR_FILENO) == -1) {
		std::fprintf(stderr, "Cannot redirect standalone diagnostics to '%s': %s\n",
			     log_path.c_str(), std::strerror(errno));
		std::fclose(log);
		return;
	}
	std::fclose(log);
	setvbuf(stderr, nullptr, _IONBF, 0);
	std::fprintf(stderr, "\n=== standalone run started pid=%lu version=%s ===\n",
		     static_cast<unsigned long>(getpid()), MAO_STANDALONE_VERSION);
	std::fprintf(stderr, "standalone diagnostic log: %s\n", log_path.c_str());
	if (rotation == mao::DiagnosticLogRotation::Rotated)
		std::fprintf(stderr, "standalone diagnostic log rotated; up to two previous segments are retained\n");
	else if (rotation == mao::DiagnosticLogRotation::Failed)
		std::fprintf(stderr, "standalone diagnostic log rotation failed: %s; existing log retained\n",
			     rotation_error.message().c_str());
	if (previous_run_incomplete)
		std::fprintf(stderr,
			     "previous standalone run ended without an exit record; it may have crashed or been force-terminated\n");
}
#endif

#if defined(_WIN32)
void open_windows_diagnostic_log()
{
	char module_path[32768] = {};
	const DWORD length = GetModuleFileNameA(nullptr, module_path, static_cast<DWORD>(sizeof(module_path)));
	std::string log_path;
	if (length > 0 && length < sizeof(module_path)) {
		const std::string module(module_path, length);
		const std::size_t slash = module.find_last_of("\\/");
		const std::size_t filename_start = slash == std::string::npos ? 0 : slash + 1;
		std::string stem = module.substr(filename_start);
		const std::size_t dot = stem.find_last_of('.');
		if (dot != std::string::npos)
			stem.resize(dot);
		log_path = module.substr(0, filename_start) + stem + ".log";
	}
	if (log_path.empty())
		log_path = "music-analyzer-windows.log";
	std::error_code rotation_error;
	const mao::DiagnosticLogRotation rotation =
		mao::rotate_standalone_diagnostic_log(log_path.c_str(), rotation_error);

	FILE *stream = nullptr;
	if (freopen_s(&stream, log_path.c_str(), "a", stderr) != 0 || !stream) {
		const std::string message = "Cannot open diagnostic log: " + log_path +
			"\nPlease move the application to a writable folder. Diagnostics cannot be saved.";
		MessageBoxA(nullptr, message.c_str(), "Music Analyzer logging error", MB_OK | MB_ICONERROR);
		return;
	}
	setvbuf(stderr, nullptr, _IONBF, 0);

	SYSTEMTIME now = {};
	GetLocalTime(&now);
	std::fprintf(stderr,
			"\n=== Windows diagnostic run %04u-%02u-%02u %02u:%02u:%02u.%03u pid=%lu version=%s ===\n",
			static_cast<unsigned>(now.wYear), static_cast<unsigned>(now.wMonth),
			static_cast<unsigned>(now.wDay), static_cast<unsigned>(now.wHour),
			static_cast<unsigned>(now.wMinute), static_cast<unsigned>(now.wSecond),
			static_cast<unsigned>(now.wMilliseconds), static_cast<unsigned long>(GetCurrentProcessId()),
			MAO_STANDALONE_VERSION);
	if (rotation == mao::DiagnosticLogRotation::Rotated)
		std::fprintf(stderr, "Windows diagnostic log rotated; up to two previous segments are retained\n");
	else if (rotation == mao::DiagnosticLogRotation::Failed)
		std::fprintf(stderr, "Windows diagnostic log rotation failed: %s; existing log retained\n",
			     rotation_error.message().c_str());
}
#endif

#ifndef MAO_STANDALONE_BASS_GUITAR
#define MAO_STANDALONE_BASS_GUITAR 0
#endif

#if MAO_STANDALONE_BASS_GUITAR
constexpr mao::VisualizerLayoutMode kStandaloneDefaultLayout = mao::VisualizerLayoutMode::BassGuitar;
#else
constexpr mao::VisualizerLayoutMode kStandaloneDefaultLayout = mao::VisualizerLayoutMode::Complete;
#endif

uint32_t default_width_for_layout(mao::VisualizerLayoutMode layout)
{
	return layout == mao::VisualizerLayoutMode::BassGuitar ? mao::kBassGuitarVisualizerWidth :
								 mao::kDefaultVisualizerWidth;
}

uint32_t default_height_for_layout(mao::VisualizerLayoutMode layout)
{
	return layout == mao::VisualizerLayoutMode::BassGuitar ? mao::kBassGuitarVisualizerHeight :
								  mao::kDefaultVisualizerHeight;
}

void log_latency_summary(const char *stage, const mao::BoundedLatencySummary::Summary &summary)
{
	std::fprintf(stderr,
		     "latency summary: stage=%s samples=%llu retained=%zu p50_ms=%.3f p95_ms=%.3f p99_ms=%.3f max_ms=%.3f\n",
		     stage, static_cast<unsigned long long>(summary.total_samples), summary.retained_samples,
		     summary.p50_ms, summary.p95_ms, summary.p99_ms, summary.max_ms);
}

const char *layout_name(mao::VisualizerLayoutMode layout)
{
	return layout == mao::VisualizerLayoutMode::BassGuitar ? "bass-guitar" : "complete";
}

const char *layout_title(mao::VisualizerLayoutMode layout)
{
	return layout == mao::VisualizerLayoutMode::BassGuitar ? "HalfMusic Analyzer" :
								  "Music Analyzer Standalone";
}

struct Options {
	std::string input_path;
	std::string raw_f32le_path;
	std::string source_name = "STANDALONE";
	std::string device_name;
	uint32_t sample_rate = 48000;
	mao::VisualizerLayoutMode layout_mode = kStandaloneDefaultLayout;
	uint32_t width = default_width_for_layout(kStandaloneDefaultLayout);
	uint32_t height = default_height_for_layout(kStandaloneDefaultLayout);
	uint32_t update_ms = 50;
	uint32_t window_ms = mao::kDefaultAnalysisWindowMs;
	uint32_t fps = 30;
	float sensitivity = 1.0f;
	bool hold_on_eof = false;
	bool list_devices = false;
	bool self_test = false;
	bool basic_pitch = false;
	bool basic_pitch_self_test = false;
	std::string basic_pitch_runtime;
	std::string basic_pitch_model;
	bool show_version = false;
	bool prefer_output_monitor = true;
	bool legacy_window = false;
	bool enable_vocal_detection = false;
	bool enable_other_detection = false;
	bool show_vocal_row = false;
	bool enable_hardware_control = true;
	bool list_hardware = false;
	bool hardware_only = false;
	bool require_midi = false;
	bool require_litejam = false;
	bool require_fret_zealot = false;
	bool debug_audio = false;
	int hardware_test_root = -1;
	std::string midi_output;
	std::string midi_protocol = "auto";
	std::string litejam_device;
	std::string fret_zealot_device;
	bool width_set = false;
	bool height_set = false;
};

struct ProcessMetrics {
	float cpu_percent = -1.0f;
	float ram_mb = -1.0f;
};

enum class LiveAudioSourceKind {
	WindowsLoopback,
	FfmpegPulseMonitor,
	SdlDefault,
	SdlNamed,
};

struct LiveAudioSource {
	LiveAudioSourceKind kind = LiveAudioSourceKind::SdlDefault;
	std::string name;
};

struct AspectViewport {
	int x = 0;
	int y = 0;
	int w = 1;
	int h = 1;
};

struct AspectSize {
	int w = 1;
	int h = 1;
};

struct AspectPlacement {
	int x = 0;
	int y = 0;
	int w = 1;
	int h = 1;
};

AspectViewport aspect_fit_viewport(int window_w, int window_h, int aspect_w, int aspect_h)
{
	window_w = std::max(1, window_w);
	window_h = std::max(1, window_h);
	aspect_w = std::max(1, aspect_w);
	aspect_h = std::max(1, aspect_h);

	const int fitted_h_from_w = std::max(1, window_w * aspect_h / aspect_w);
	if (fitted_h_from_w <= window_h) {
		return AspectViewport{0, (window_h - fitted_h_from_w) / 2, window_w, fitted_h_from_w};
	}

	const int fitted_w_from_h = std::max(1, window_h * aspect_w / aspect_h);
	return AspectViewport{(window_w - fitted_w_from_h) / 2, 0, fitted_w_from_h, window_h};
}

AspectSize aspect_preserved_window_size(int window_w, int window_h, int aspect_w, int aspect_h)
{
	window_w = std::max(1, window_w);
	window_h = std::max(1, window_h);
	aspect_w = std::max(1, aspect_w);
	aspect_h = std::max(1, aspect_h);

	const int height_from_width =
		std::max(1, static_cast<int>((static_cast<int64_t>(window_w) * aspect_h + aspect_w / 2) / aspect_w));
	const int width_from_height =
		std::max(1, static_cast<int>((static_cast<int64_t>(window_h) * aspect_w + aspect_h / 2) / aspect_h));
	const int width_driven_delta = std::abs(height_from_width - window_h);
	const int height_driven_delta = std::abs(width_from_height - window_w);
	if (width_driven_delta <= height_driven_delta)
		return AspectSize{window_w, height_from_width};
	return AspectSize{width_from_height, window_h};
}

AspectSize minimum_aspect_window_size(int aspect_w, int aspect_h)
{
	aspect_w = std::max(1, aspect_w);
	aspect_h = std::max(1, aspect_h);
	const int h_from_min_w =
		std::max(1, static_cast<int>((static_cast<int64_t>(640) * aspect_h + aspect_w / 2) / aspect_w));
	if (h_from_min_w >= 360)
		return AspectSize{640, h_from_min_w};
	const int w_from_min_h =
		std::max(1, static_cast<int>((static_cast<int64_t>(360) * aspect_w + aspect_h / 2) / aspect_h));
	return AspectSize{w_from_min_h, 360};
}

AspectPlacement top_aligned_aspect_placement(int bounds_x, int bounds_y, int bounds_w, int bounds_h,
					     int aspect_w, int aspect_h)
{
	const AspectViewport fit = aspect_fit_viewport(bounds_w, bounds_h, aspect_w, aspect_h);
	return AspectPlacement{bounds_x + fit.x, bounds_y, fit.w, fit.h};
}

void print_usage(const char *argv0)
{
	std::fprintf(stderr,
		     "Usage: %s [--input audio-file] [--raw-f32le file|-] [--device name]\n"
		     "       [--source name] [--layout complete|bass-guitar] [--width px] [--height px]\n"
		     "       [--update-ms ms] [--window-ms ms]\n"
			     "       [--fps fps] [--sample-rate hz] [--sensitivity percent]\n"
			     "       [--legacy-window] [--enable-vocal-detection] [--enable-other-detection]\n"
			     "       [--show-vocal-row] [--no-hardware] [--midi-output name]\n"
			     "       [--basic-pitch] [--basic-pitch-self-test]\n"
			     "       [--basic-pitch-runtime path] [--basic-pitch-model path]\n"
			     "       [--litejam-device name] [--fret-zealot-device name] [--midi-protocol auto|apc|mpc-notes]\n"
			     "       [--hardware-root note]\n"
			     "       [--list-hardware] [--hardware-only] [--require-midi]\n"
			     "       [--require-litejam] [--require-fret-zealot]\n"
			     "       [--list-devices] [--default-input] [--debug-audio] [--hold] [--version] [--self-test]\n\n"
		     "No input option prefers an SDL output monitor/loopback device, then falls back to default input.\n",
		     argv0);
}

bool parse_uint(const char *text, uint32_t min_value, uint32_t max_value, uint32_t *out)
{
	if (!text || !*text || !out)
		return false;
	char *end = nullptr;
	const unsigned long value = std::strtoul(text, &end, 10);
	if (!end || *end != '\0' || value < min_value || value > max_value)
		return false;
	*out = static_cast<uint32_t>(value);
	return true;
}

int parse_hardware_root_pitch_class(const char *text)
{
	if (!text || !text[0] || std::strlen(text) > 2)
		return -1;
	int pitch_class = -1;
	switch (text[0]) {
	case 'C': case 'c': pitch_class = 0; break;
	case 'D': case 'd': pitch_class = 2; break;
	case 'E': case 'e': pitch_class = 4; break;
	case 'F': case 'f': pitch_class = 5; break;
	case 'G': case 'g': pitch_class = 7; break;
	case 'A': case 'a': pitch_class = 9; break;
	case 'B': case 'b': pitch_class = 11; break;
	default: return -1;
	}
	if (text[1] == '#')
		++pitch_class;
	else if (text[1] == 'b')
		--pitch_class;
	else if (text[1] != '\0')
		return -1;
	return (pitch_class + 12) % 12;
}

bool parse_layout(const char *text, mao::VisualizerLayoutMode *out)
{
	if (!text || !out)
		return false;
	if (std::strcmp(text, "complete") == 0 || std::strcmp(text, "full") == 0) {
		*out = mao::VisualizerLayoutMode::Complete;
		return true;
	}
	if (std::strcmp(text, "bass-guitar") == 0 || std::strcmp(text, "bass+guitar") == 0 ||
	    std::strcmp(text, "guitar-bass") == 0) {
		*out = mao::VisualizerLayoutMode::BassGuitar;
		return true;
	}
	return false;
}

std::map<std::string, bool *> runtime_boolean_options(Options &options)
{
	return {{"debug_audio", &options.debug_audio}, {"legacy_window", &options.legacy_window},
		{"basic_pitch", &options.basic_pitch},
		{"enable_vocal_detection", &options.enable_vocal_detection},
		{"enable_other_detection", &options.enable_other_detection}, {"show_vocal_row", &options.show_vocal_row},
		{"enable_hardware_control", &options.enable_hardware_control}, {"hold", &options.hold_on_eof},
		{"prefer_output_monitor", &options.prefer_output_monitor},
		{"require_midi", &options.require_midi}, {"require_litejam", &options.require_litejam},
		{"require_fret_zealot", &options.require_fret_zealot}};
}

bool parse_options(int argc, char **argv, Options *options)
{
	if (!options)
		return false;

	for (int i = 1; i < argc; ++i) {
		const std::string arg = argv[i];
		const auto equal = arg.find('=');
		if (arg.compare(0, 2, "--") == 0 && equal != std::string::npos) {
			auto key = arg.substr(2, equal - 2);
			std::replace(key.begin(), key.end(), '-', '_');
			auto flags = runtime_boolean_options(*options);
			const auto found = flags.find(key);
			if (found == flags.end() || !mao::ini_bool(arg.substr(equal + 1), *found->second)) {
				std::fprintf(stderr, "invalid boolean option: %s\n", arg.c_str());
				return false;
			}
			continue;
		}
		auto need_value = [&](const char *name) -> const char * {
			if (i + 1 >= argc) {
				std::fprintf(stderr, "%s requires a value\n", name);
				return nullptr;
			}
			return argv[++i];
		};

		if (arg == "--help" || arg == "-h") {
			print_usage(argv[0]);
			std::exit(0);
		} else if (arg == "--version") {
			options->show_version = true;
		} else if (arg == "--input") {
			const char *value = need_value("--input");
			if (!value)
				return false;
			options->input_path = value;
		} else if (arg == "--raw-f32le") {
			const char *value = need_value("--raw-f32le");
			if (!value)
				return false;
			options->raw_f32le_path = value;
		} else if (arg == "--device") {
			const char *value = need_value("--device");
			if (!value)
				return false;
			options->device_name = value;
		} else if (arg == "--source") {
			const char *value = need_value("--source");
			if (!value)
				return false;
			options->source_name = value;
		} else if (arg == "--layout") {
			const char *value = need_value("--layout");
			if (!value || !parse_layout(value, &options->layout_mode)) {
				std::fprintf(stderr, "--layout must be complete or bass-guitar\n");
				return false;
			}
		} else if (arg == "--bass-guitar") {
			options->layout_mode = mao::VisualizerLayoutMode::BassGuitar;
		} else if (arg == "--width") {
			const char *value = need_value("--width");
			if (!value || !parse_uint(value, 320, 3840, &options->width))
				return false;
			options->width_set = true;
		} else if (arg == "--height") {
			const char *value = need_value("--height");
			if (!value || !parse_uint(value, 240, 2160, &options->height))
				return false;
			options->height_set = true;
		} else if (arg == "--update-ms") {
			const char *value = need_value("--update-ms");
			if (!value || !parse_uint(value, 20, 250, &options->update_ms))
				return false;
		} else if (arg == "--window-ms") {
			const char *value = need_value("--window-ms");
			if (!value || !parse_uint(value, 20, 170, &options->window_ms))
				return false;
		} else if (arg == "--fps") {
			const char *value = need_value("--fps");
			if (!value || !parse_uint(value, 1, 60, &options->fps))
				return false;
		} else if (arg == "--sample-rate") {
			const char *value = need_value("--sample-rate");
			if (!value || !parse_uint(value, 8000, 192000, &options->sample_rate))
				return false;
		} else if (arg == "--sensitivity") {
			uint32_t percent = 0;
			const char *value = need_value("--sensitivity");
			if (!value || !parse_uint(value, 25, 400, &percent))
				return false;
			options->sensitivity = static_cast<float>(percent) / 100.0f;
		} else if (arg == "--list-devices") {
			options->list_devices = true;
		} else if (arg == "--default-input") {
			options->prefer_output_monitor = false;
		} else if (arg == "--debug-audio") {
			options->debug_audio = true;
		} else if (arg == "--no-debug-audio") {
			options->debug_audio = false;
		} else if (arg == "--legacy-window") {
			options->legacy_window = true;
		} else if (arg == "--enable-vocal-detection") {
			options->enable_vocal_detection = true;
		} else if (arg == "--enable-other-detection") {
			options->enable_other_detection = true;
		} else if (arg == "--show-vocal-row") {
			options->show_vocal_row = true;
		} else if (arg == "--no-hardware") {
			options->enable_hardware_control = false;
		} else if (arg == "--midi-output") {
			const char *value = need_value("--midi-output");
			if (!value)
				return false;
			options->midi_output = value;
		} else if (arg == "--midi-protocol") {
			const char *value = need_value("--midi-protocol");
			if (!value)
				return false;
			options->midi_protocol = value;
		} else if (arg == "--hardware-root") {
			const char *value = need_value("--hardware-root");
			if (!value)
				return false;
			const int root = parse_hardware_root_pitch_class(value);
			if (root < 0)
				return false;
			options->hardware_test_root = root;
		} else if (arg == "--litejam-device") {
			const char *value = need_value("--litejam-device");
			if (!value)
				return false;
			options->litejam_device = value;
		} else if (arg == "--fret-zealot-device") {
			const char *value = need_value("--fret-zealot-device");
			if (!value)
				return false;
			options->fret_zealot_device = value;
		} else if (arg == "--list-hardware") {
			options->list_hardware = true;
		} else if (arg == "--hardware-only") {
			options->hardware_only = true;
		} else if (arg == "--require-midi") {
			options->require_midi = true;
		} else if (arg == "--require-litejam") {
			options->require_litejam = true;
		} else if (arg == "--require-fret-zealot") {
			options->require_fret_zealot = true;
		} else if (arg == "--hold") {
			options->hold_on_eof = true;
		} else if (arg == "--basic-pitch") {
			options->basic_pitch = true;
		} else if (arg == "--basic-pitch-self-test") {
			options->basic_pitch_self_test = true;
		} else if (arg == "--basic-pitch-runtime") {
			const char *value = need_value("--basic-pitch-runtime");
			if (!value) return false;
			options->basic_pitch_runtime = value;
		} else if (arg == "--basic-pitch-model") {
			const char *value = need_value("--basic-pitch-model");
			if (!value) return false;
			options->basic_pitch_model = value;
		} else if (arg == "--self-test") {
			options->self_test = true;
		} else {
			std::fprintf(stderr, "unknown option: %s\n", arg.c_str());
			return false;
		}
	}

	if (!options->input_path.empty() && !options->raw_f32le_path.empty()) {
		std::fprintf(stderr, "--input and --raw-f32le are mutually exclusive\n");
		return false;
	}
	if (!options->device_name.empty() && (!options->input_path.empty() || !options->raw_f32le_path.empty())) {
		std::fprintf(stderr, "--device is only valid for live SDL capture\n");
		return false;
	}

	if (!options->width_set)
		options->width = default_width_for_layout(options->layout_mode);
	if (!options->height_set)
		options->height = default_height_for_layout(options->layout_mode);
	if (!options->height_set && options->show_vocal_row &&
	    options->layout_mode == mao::VisualizerLayoutMode::Complete)
		options->height = mao::kVisualizerHeightWithVocalRow;

	return true;
}

void load_runtime_options(Options &options)
{
	char *base = SDL_GetBasePath();
	if (!base) {
		std::fprintf(stderr, "configuration: cannot locate executable directory: %s\n", SDL_GetError());
		return;
	}
	const std::string path = std::string(base) + "MusicAnalyzer.ini";
	SDL_free(base);
	auto warning = [](const std::string &message) { std::fprintf(stderr, "configuration warning: %s\n", message.c_str()); };
	const auto ini = mao::read_runtime_ini(path, warning);
	for (const auto &section : ini) {
		if (section.first != "standalone" && section.first != "obs_filter" && section.first != "obs_overlay")
			warning("unknown section: " + section.first);
	}
	const auto section = ini.find("standalone");
	if (section == ini.end()) return;
	const std::vector<std::string> values = {"input", "raw_f32le", "source", "device", "layout", "width", "height",
		"update_ms", "window_ms", "fps", "sample_rate", "sensitivity", "midi_output", "midi_protocol",
		"hardware_root", "litejam_device", "fret_zealot_device"};
	for (const auto &entry : section->second) {
		Options candidate = options;
		auto flags = runtime_boolean_options(candidate);
		const auto flag = flags.find(entry.first);
		bool valid = false;
		if (flag != flags.end()) {
			valid = mao::ini_bool(entry.second, *flag->second);
		} else if (entry.first == "no_hardware" || entry.first == "default_input") {
			bool value = false;
			valid = mao::ini_bool(entry.second, value);
			if (entry.first == "no_hardware") candidate.enable_hardware_control = !value;
			else candidate.prefer_output_monitor = !value;
		} else if (std::find(values.begin(), values.end(), entry.first) != values.end()) {
			std::string option = "--" + entry.first;
			std::replace(option.begin() + 2, option.end(), '_', '-');
			std::string value = entry.second;
			char program[] = "MusicAnalyzer.ini";
			char *args[] = {program, option.data(), value.data()};
			valid = parse_options(3, args, &candidate);
		}
		if (valid) options = candidate;
		else warning("ignored invalid/unknown key " + entry.first);
	}
	std::fprintf(stderr, "configuration loaded: %s\n", path.c_str());
}

bool key_requests_exit(SDL_Keycode key)
{
	return key == SDLK_ESCAPE || key == SDLK_q;
}

bool key_requests_source_cycle(SDL_Keycode key)
{
	return key == SDLK_SPACE;
}

double process_cpu_seconds()
{
#if defined(_WIN32)
	FILETIME created{}, exited{}, kernel{}, user{};
	if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user))
		return -1.0;
	ULARGE_INTEGER k{}, u{};
	k.LowPart = kernel.dwLowDateTime; k.HighPart = kernel.dwHighDateTime;
	u.LowPart = user.dwLowDateTime; u.HighPart = user.dwHighDateTime;
	return static_cast<double>(k.QuadPart + u.QuadPart) / 10000000.0;
#else
	rusage usage = {};
	if (getrusage(RUSAGE_SELF, &usage) != 0)
		return -1.0;
	const double user = static_cast<double>(usage.ru_utime.tv_sec) +
			    static_cast<double>(usage.ru_utime.tv_usec) / 1000000.0;
	const double system = static_cast<double>(usage.ru_stime.tv_sec) +
			      static_cast<double>(usage.ru_stime.tv_usec) / 1000000.0;
	return user + system;
#endif
}

float process_ram_mb()
{
#if defined(_WIN32)
	PROCESS_MEMORY_COUNTERS counters{};
	if (!GetProcessMemoryInfo(GetCurrentProcess(), &counters, sizeof(counters)))
		return -1.0f;
	return static_cast<float>(counters.WorkingSetSize / (1024.0 * 1024.0));
#else
#if defined(__linux__)
	FILE *file = std::fopen("/proc/self/statm", "r");
	if (file) {
		unsigned long size_pages = 0;
		unsigned long resident_pages = 0;
		const int parsed = std::fscanf(file, "%lu %lu", &size_pages, &resident_pages);
		std::fclose(file);
		const long page_size = sysconf(_SC_PAGESIZE);
		if (parsed == 2 && page_size > 0) {
			return static_cast<float>(static_cast<double>(resident_pages) *
						  static_cast<double>(page_size) / (1024.0 * 1024.0));
		}
	}
#endif
	rusage usage = {};
	if (getrusage(RUSAGE_SELF, &usage) != 0)
		return -1.0f;
#if defined(__APPLE__)
	return static_cast<float>(usage.ru_maxrss) / (1024.0f * 1024.0f);
#else
	return static_cast<float>(usage.ru_maxrss) / 1024.0f;
#endif
#endif
}

class ProcessMetricsTracker {
public:
	ProcessMetricsTracker()
	{
		last_wall_ = std::chrono::steady_clock::now();
		last_cpu_seconds_ = process_cpu_seconds();
	}

	bool update(ProcessMetrics *metrics)
	{
		if (!metrics)
			return false;
		const auto now = std::chrono::steady_clock::now();
		const float elapsed = std::chrono::duration<float>(now - last_wall_).count();
		if (elapsed < kRuntimeMetricsIntervalSeconds)
			return false;

		const double cpu_seconds = process_cpu_seconds();
		if (cpu_seconds >= 0.0 && last_cpu_seconds_ >= 0.0 && elapsed > 0.0f)
			metrics->cpu_percent =
				static_cast<float>((cpu_seconds - last_cpu_seconds_) * 100.0 / elapsed);
		metrics->ram_mb = process_ram_mb();
		last_wall_ = now;
		last_cpu_seconds_ = cpu_seconds;
		return true;
	}

private:
	std::chrono::steady_clock::time_point last_wall_ = std::chrono::steady_clock::now();
	double last_cpu_seconds_ = -1.0;
};

std::string lowercase_ascii(const std::string &text)
{
	std::string out;
	out.reserve(text.size());
	for (unsigned char c : text)
		out.push_back(static_cast<char>(std::tolower(c)));
	return out;
}

bool contains_wordish(const std::string &haystack, const char *needle)
{
	return haystack.find(needle) != std::string::npos;
}

bool looks_like_output_monitor_device(const std::string &name)
{
	const std::string lower = lowercase_ascii(name);
	if (contains_wordish(lower, "monitor"))
		return true;
	if (contains_wordish(lower, "loopback"))
		return true;
	if (contains_wordish(lower, "what u hear") || contains_wordish(lower, "stereo mix"))
		return true;
	if (contains_wordish(lower, "output") && contains_wordish(lower, "capture"))
		return true;
	return false;
}

std::string choose_capture_device_name(const std::vector<std::string> &devices, const Options &options)
{
	if (!options.device_name.empty())
		return options.device_name;
	if (!options.prefer_output_monitor)
		return "";

	for (const std::string &device : devices) {
		if (looks_like_output_monitor_device(device))
			return device;
	}
	return "";
}

std::string source_display_label(std::size_t index, std::size_t count, const std::string &name)
{
	if (count <= 1)
		return name;
	return std::to_string(index + 1) + "/" + std::to_string(count) + " " + name;
}

std::vector<LiveAudioSource> build_live_audio_sources(const std::vector<std::string> &devices,
						      const Options &options)
{
	std::vector<LiveAudioSource> sources;
	if (!options.device_name.empty()) {
		sources.push_back(LiveAudioSource{LiveAudioSourceKind::SdlNamed, options.device_name});
		return sources;
	}

#if !defined(_WIN32)
	bool has_monitor = false;
	for (const std::string &device : devices) {
		if (looks_like_output_monitor_device(device)) {
			has_monitor = true;
			break;
		}
	}
	if (options.prefer_output_monitor && !has_monitor)
		sources.push_back(LiveAudioSource{LiveAudioSourceKind::FfmpegPulseMonitor, "SPEAKER MONITOR"});
#else
	if (options.prefer_output_monitor)
		sources.push_back(LiveAudioSource{LiveAudioSourceKind::WindowsLoopback, "SPEAKER LOOPBACK"});
#endif
	if (!options.prefer_output_monitor)
		sources.push_back(LiveAudioSource{LiveAudioSourceKind::SdlDefault, "SDL CAPTURE DEFAULT"});
	for (const std::string &device : devices)
		sources.push_back(LiveAudioSource{LiveAudioSourceKind::SdlNamed, device});
	if (sources.empty())
		sources.push_back(LiveAudioSource{LiveAudioSourceKind::SdlDefault, "SDL CAPTURE DEFAULT"});
	return sources;
}

std::size_t initial_live_audio_source_index(const std::vector<LiveAudioSource> &sources, const Options &options)
{
	if (sources.empty())
		return 0;
	if (!options.device_name.empty()) {
		for (std::size_t i = 0; i < sources.size(); ++i) {
			if (sources[i].kind == LiveAudioSourceKind::SdlNamed && sources[i].name == options.device_name)
				return i;
		}
	}
	if (options.prefer_output_monitor) {
	#if defined(_WIN32)
		for (std::size_t i = 0; i < sources.size(); ++i) {
			if (sources[i].kind == LiveAudioSourceKind::WindowsLoopback)
				return i;
		}
	#endif
		for (std::size_t i = 0; i < sources.size(); ++i) {
			if (sources[i].kind == LiveAudioSourceKind::SdlNamed &&
			    looks_like_output_monitor_device(sources[i].name))
				return i;
		}
	}
	return 0;
}

float midi_frequency(int midi)
{
	return 440.0f * std::pow(2.0f, (static_cast<float>(midi) - 69.0f) / 12.0f);
}

void add_midi_note(std::array<float, mao::kAnalysisWindow> *buffer, int midi, float amp, uint32_t sample_rate)
{
	const float frequency = midi_frequency(midi);
	for (std::size_t i = 0; i < buffer->size(); ++i) {
		(*buffer)[i] +=
			amp * std::sin(2.0f * kPi * frequency * static_cast<float>(i) / static_cast<float>(sample_rate));
	}
}

bool run_idle_throttle_self_test();
bool run_pcm_block_parity_self_test();

bool configure_basic_pitch(Options &options)
{
	if (!options.basic_pitch && !options.basic_pitch_self_test) return true;
#if defined(MAO_ENABLE_BASIC_PITCH)
	char *base = SDL_GetBasePath();
	if (!base) return false;
	if (options.basic_pitch_runtime.empty()) {
#if defined(_WIN32)
		options.basic_pitch_runtime = std::string(base) + "onnxruntime.dll";
#elif defined(__APPLE__)
		options.basic_pitch_runtime = std::string(base) + "libonnxruntime.dylib";
#else
		options.basic_pitch_runtime = std::string(base) + "libonnxruntime.so";
#endif
	}
	if (options.basic_pitch_model.empty())
		options.basic_pitch_model = std::string(base) + "basic-pitch.onnx";
	SDL_free(base);
	options.enable_vocal_detection = true;
	options.show_vocal_row = true;
	if (!options.height_set && options.layout_mode == mao::VisualizerLayoutMode::Complete)
		options.height = mao::kVisualizerHeightWithVocalRow;
	return true;
#else
	std::fprintf(stderr, "Basic Pitch is unavailable in this standalone build\n");
	return false;
#endif
}

bool run_basic_pitch_self_test(const Options &options)
{
#if defined(MAO_ENABLE_BASIC_PITCH)
	mao::BasicPitchOnnxWorker worker(options.basic_pitch_runtime, options.basic_pitch_model);
	const auto start = std::chrono::steady_clock::now();
	if (!worker.start()) {
		std::fprintf(stderr, "Basic Pitch load failed: %s\n", worker.last_error().c_str());
		return false;
	}
	std::vector<float> pcm(mao::BasicPitchOnnxRuntime::kInputSamples);
	for (std::size_t i = 0; i < pcm.size(); ++i)
		pcm[i] = 0.35f * std::sin(2.0f * kPi * 440.0f * static_cast<float>(i) / 22050.0f);
	uint64_t sequence = 0;
	mao::BasicPitchCausalNotes notes;
	if (!worker.submit(pcm.data(), pcm.size(), &sequence) || !worker.wait_for_result(sequence, 10000) ||
	    !worker.copy_latest(notes)) {
		std::fprintf(stderr, "Basic Pitch inference failed: %s\n", worker.last_error().c_str());
		return false;
	}
	const float confidence = notes.confidence[69 - mao::BasicPitchOnnxDecoder::kMidiOffset];
	if (confidence < mao::BasicPitchOnnxDecoder::kFrameThreshold) return false;
	std::fprintf(stderr, "Basic Pitch self-test: ok A4=%.3f load_and_infer_ms=%.2f\n", confidence,
		std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
	return true;
#else
	(void)options;
	return false;
#endif
}

bool run_self_test()
{
	mao::AnalysisSettings settings;
	settings.sample_rate = 48000;
	settings.sensitivity = 1.0f;
	settings.analysis_interval_seconds = 0.05f;
	settings.input_mode = mao::AnalysisInputMode::IsolatedKeyboard;

	mao::AnalysisEngine engine;
	mao::AnalysisSnapshot snapshot;
	std::array<float, mao::kAnalysisWindow> buffer = {};
	for (int frame = 0; frame < 5; ++frame) {
		buffer.fill(0.0f);
		add_midi_note(&buffer, 60, 0.22f, settings.sample_rate);
		add_midi_note(&buffer, 64, 0.20f, settings.sample_rate);
		add_midi_note(&buffer, 67, 0.18f, settings.sample_rate);
		snapshot = engine.analyze(buffer.data(), buffer.size(), settings, "keyboard", 0);
		snapshot.sequence = static_cast<uint64_t>(frame + 1);
		snapshot.audio_seen = true;
		snapshot.audio_frames = static_cast<uint64_t>(frame + 1) * mao::kAnalysisWindow;
		snapshot.analyzed_windows = static_cast<uint64_t>(frame + 1);
	}

	mao::VisualizerRenderer renderer;
	renderer.layout_mode = mao::VisualizerLayoutMode::Complete;
	mao::resize_visualizer(&renderer, 960, 540);
	mao::append_visualizer_drum_hits(&renderer, snapshot);
	mao::render_visualizer(&renderer, snapshot, 0.0f);

	std::size_t bright_pixels = 0;
	for (std::size_t i = 0; i + 3 < renderer.pixels.size(); i += 4) {
		if (renderer.pixels[i] > 24 || renderer.pixels[i + 1] > 30 || renderer.pixels[i + 2] > 38)
			++bright_pixels;
	}

	if (renderer.pixels.size() != static_cast<std::size_t>(960 * 540 * 4) || bright_pixels < 1000) {
		std::fprintf(stderr, "standalone self-test: renderer produced too few visible pixels\n");
		return false;
	}
	{
		mao::AnalysisSnapshot status_snapshot = {};
		status_snapshot.rms = 0.12f;
		status_snapshot.low_energy = 0.25f;
		status_snapshot.mid_energy = 0.50f;
		status_snapshot.high_energy = 1.0f;
		status_snapshot.dropped_windows = 7;
		status_snapshot.cpu_percent = 742.0f;
		status_snapshot.ram_mb = 7.0f;
		status_snapshot.battery_percent = 83.0f;
		status_snapshot.battery_charging = true;
		char status_line[128] = {};
		mao::format_visualizer_status_line(status_line, sizeof(status_line), status_snapshot, 1.6f);
		const char *age = std::strstr(status_line, "AGE ");
		const char *drop = std::strstr(status_line, "DROP ");
		const char *expected =
			"LOW 25% MID 50% HIGH MAX AGE 1.6s DROP 7 BAT+ 83 RAM 7MB CPU 742 RMS 0.12";
		if (std::strstr(status_line, "FRAMES") || std::strstr(status_line, "UPD") || !age || !drop ||
		    age > drop || std::strcmp(status_line, expected) != 0) {
			std::fprintf(stderr, "standalone self-test: unexpected status line '%s'\n", status_line);
			return false;
		}
	}
	{
		mao::AnalysisSettings window_settings;
		window_settings.sample_rate = 48000;
		if (mao::resolve_analysis_window_samples(window_settings) != 4800) {
			std::fprintf(stderr, "standalone self-test: expected default 100ms window to be 4800 samples\n");
			return false;
		}

		window_settings.analysis_window_samples = static_cast<uint32_t>(mao::kLegacyAnalysisWindow);
		if (mao::resolve_analysis_window_samples(window_settings) != mao::kLegacyAnalysisWindow) {
			std::fprintf(stderr, "standalone self-test: legacy window did not resolve to 4096 samples\n");
			return false;
		}
	}
	{
		mao::AnalysisSnapshot silent_snapshot = {};
		silent_snapshot.audio_seen = true;
		silent_snapshot.rms = 0.0f;
		if (mao::snapshot_resets_visualizer_age(silent_snapshot)) {
			std::fprintf(stderr, "standalone self-test: silent snapshot reset visualizer age\n");
			return false;
		}

		mao::AnalysisSnapshot quiet_snapshot = {};
		quiet_snapshot.audio_seen = true;
		quiet_snapshot.rms = 0.00249f;
		if (mao::snapshot_resets_visualizer_age(quiet_snapshot)) {
			std::fprintf(stderr, "standalone self-test: quiet snapshot reset visualizer age\n");
			return false;
		}

		mao::AnalysisSnapshot audible_snapshot = {};
		audible_snapshot.audio_seen = true;
		audible_snapshot.rms = 0.0025f;
		if (!mao::snapshot_resets_visualizer_age(audible_snapshot)) {
			std::fprintf(stderr, "standalone self-test: audible snapshot did not reset visualizer age\n");
			return false;
		}
	}
	{
		mao::VisualizerRenderer bpm_renderer;
		bpm_renderer.layout_mode = mao::VisualizerLayoutMode::Complete;
		mao::resize_visualizer(&bpm_renderer, 960, 540);
		mao::AnalysisSnapshot bpm_snapshot = {};
		bpm_snapshot.audio_seen = true;
		bpm_snapshot.sequence = 42;
		bpm_snapshot.estimated_bpm = 128.0f;
		bpm_snapshot.bpm_confidence = 0.82f;
		std::snprintf(bpm_snapshot.root_candidates, sizeof(bpm_snapshot.root_candidates), "-- 0%%");
		mao::render_visualizer(&bpm_renderer, bpm_snapshot, 0.0f);

		std::size_t bpm_pixels = 0;
		// The compact renderer keeps ROOT and BPM on one baseline with a
		// deliberately even bottom margin, rather than pinning glyph pixels to
		// the final 20 rows of a former 540px canvas.
		const int bpm_scan_top = std::max(0, static_cast<int>(bpm_renderer.height) - 150);
		const int bpm_scan_bottom = static_cast<int>(bpm_renderer.height);
		for (int y = bpm_scan_top; y < bpm_scan_bottom; ++y) {
			for (int x = 760; x < 940; ++x) {
				const std::size_t offset = static_cast<std::size_t>((y * 960 + x) * 4);
				if (offset + 2 < bpm_renderer.pixels.size() && bpm_renderer.pixels[offset] > 220 &&
				    bpm_renderer.pixels[offset + 1] > 220 && bpm_renderer.pixels[offset + 2] > 220)
					++bpm_pixels;
			}
		}
		if (bpm_pixels < 20) {
			std::fprintf(stderr, "standalone self-test: expected BPM text at bottom right\n");
			return false;
		}
	}
	if (std::strstr(snapshot.keyboard_chord.label, "C") == nullptr) {
		std::fprintf(stderr, "standalone self-test: expected keyboard C chord, got '%s'\n",
			     snapshot.keyboard_chord.label);
		return false;
	}
	if (std::strstr(renderer.stable_labels[3].label, "C") == nullptr) {
		std::fprintf(stderr, "standalone self-test: expected stable keyboard label, got '%s'\n",
			     renderer.stable_labels[3].label);
		return false;
	}
	{
		mao::VisualizerRenderer stable_renderer;
		stable_renderer.layout_mode = mao::VisualizerLayoutMode::Complete;
		mao::resize_visualizer(&stable_renderer, 960, 540);
		mao::AnalysisSnapshot stable_snapshot;
		stable_snapshot.audio_seen = true;
		stable_snapshot.rms = 0.10f;
		stable_snapshot.sequence = 1;
		stable_snapshot.bass_notes.rows[0][0].active = true;
		stable_snapshot.bass_notes.rows[0][0].midi = 48;
		stable_snapshot.bass_notes.rows[0][0].level = 0.90f;
		std::snprintf(stable_snapshot.bass_notes.rows[0][0].label,
			      sizeof(stable_snapshot.bass_notes.rows[0][0].label), "3");
		mao::render_visualizer(&stable_renderer, stable_snapshot, 0.0f);
		if (std::strcmp(stable_renderer.stable_labels[0].label, "C") != 0) {
			std::fprintf(stderr, "standalone self-test: expected bass stable label C, got '%s'\n",
				     stable_renderer.stable_labels[0].label);
			return false;
		}

		for (uint64_t sequence = 2; sequence <= 4; ++sequence) {
			stable_snapshot = {};
			stable_snapshot.audio_seen = true;
			stable_snapshot.rms = 0.10f;
			stable_snapshot.sequence = sequence;
			stable_snapshot.bass_notes.rows[0][0].active = true;
			stable_snapshot.bass_notes.rows[0][0].midi = 48;
			stable_snapshot.bass_notes.rows[0][0].level = 0.62f;
			std::snprintf(stable_snapshot.bass_notes.rows[0][0].label,
				      sizeof(stable_snapshot.bass_notes.rows[0][0].label), "3");
			mao::render_visualizer(&stable_renderer, stable_snapshot, 0.0f);
		}
		stable_snapshot = {};
		stable_snapshot.audio_seen = true;
		stable_snapshot.rms = 0.10f;
		stable_snapshot.sequence = 5;
		stable_snapshot.bass_notes.rows[0][0].active = true;
		stable_snapshot.bass_notes.rows[0][0].midi = 50;
		stable_snapshot.bass_notes.rows[0][0].level = 1.00f;
		std::snprintf(stable_snapshot.bass_notes.rows[0][0].label,
			      sizeof(stable_snapshot.bass_notes.rows[0][0].label), "3");
		mao::render_visualizer(&stable_renderer, stable_snapshot, 0.0f);
		if (std::strcmp(stable_renderer.stable_labels[0].label, "C") != 0) {
			std::fprintf(stderr,
				     "standalone self-test: one-frame louder bass note replaced frequent label with '%s'\n",
				     stable_renderer.stable_labels[0].label);
			return false;
		}

		for (uint64_t sequence = 6; sequence <= 9; ++sequence) {
			stable_snapshot = {};
			stable_snapshot.audio_seen = true;
			stable_snapshot.rms = 0.10f;
			stable_snapshot.sequence = sequence;
			stable_snapshot.vocal_notes.rows[0][0].active = true;
			stable_snapshot.vocal_notes.rows[0][0].midi = 69;
			stable_snapshot.vocal_notes.rows[0][0].level = 0.58f;
			std::snprintf(stable_snapshot.vocal_notes.rows[0][0].label,
				      sizeof(stable_snapshot.vocal_notes.rows[0][0].label), "4");
			mao::render_visualizer(&stable_renderer, stable_snapshot, 0.0f);
		}
		stable_snapshot = {};
		stable_snapshot.audio_seen = true;
		stable_snapshot.rms = 0.10f;
		stable_snapshot.sequence = 10;
		stable_snapshot.vocal_notes.rows[0][0].active = true;
		stable_snapshot.vocal_notes.rows[0][0].midi = 71;
		stable_snapshot.vocal_notes.rows[0][0].level = 1.00f;
		std::snprintf(stable_snapshot.vocal_notes.rows[0][0].label,
			      sizeof(stable_snapshot.vocal_notes.rows[0][0].label), "4");
		mao::render_visualizer(&stable_renderer, stable_snapshot, 0.0f);
		if (std::strcmp(stable_renderer.stable_labels[1].label, "A") != 0) {
			std::fprintf(stderr,
				     "standalone self-test: one-frame louder vocal note replaced frequent label with '%s'\n",
				     stable_renderer.stable_labels[1].label);
			return false;
		}

		for (uint64_t sequence = 11; sequence <= 14; ++sequence) {
			stable_snapshot = {};
			stable_snapshot.audio_seen = true;
			stable_snapshot.rms = 0.10f;
			stable_snapshot.sequence = sequence;
			std::snprintf(stable_snapshot.keyboard_chord.label, sizeof(stable_snapshot.keyboard_chord.label),
				      "Cmaj7");
			stable_snapshot.keyboard_chord.confidence = 0.82f;
			mao::render_visualizer(&stable_renderer, stable_snapshot, 0.0f);
		}
		if (std::strcmp(stable_renderer.stable_labels[3].label, "C") != 0) {
			std::fprintf(stderr, "standalone self-test: expected Cmaj7 sustain to simplify to C, got '%s'\n",
				     stable_renderer.stable_labels[3].label);
			return false;
		}
		stable_snapshot = {};
		stable_snapshot.audio_seen = true;
		stable_snapshot.rms = 0.10f;
		stable_snapshot.sequence = 15;
		std::snprintf(stable_snapshot.keyboard_chord.label, sizeof(stable_snapshot.keyboard_chord.label), "G");
		stable_snapshot.keyboard_chord.confidence = 0.98f;
		mao::render_visualizer(&stable_renderer, stable_snapshot, 0.0f);
		if (std::strcmp(stable_renderer.stable_labels[3].label, "C") != 0) {
			std::fprintf(stderr, "standalone self-test: one-frame chord spike replaced stable label with '%s'\n",
				     stable_renderer.stable_labels[3].label);
			return false;
		}

		mao::VisualizerRenderer power_renderer;
		power_renderer.layout_mode = mao::VisualizerLayoutMode::Complete;
		mao::resize_visualizer(&power_renderer, 960, 540);
		stable_snapshot = {};
		stable_snapshot.audio_seen = true;
		stable_snapshot.rms = 0.10f;
		stable_snapshot.sequence = 1;
		std::snprintf(stable_snapshot.keyboard_chord.label, sizeof(stable_snapshot.keyboard_chord.label),
			      "Cpow");
		stable_snapshot.keyboard_chord.confidence = 0.99f;
		mao::render_visualizer(&power_renderer, stable_snapshot, 0.0f);
		if (power_renderer.stable_labels[3].label[0]) {
			std::fprintf(stderr, "standalone self-test: power chord populated sustain as '%s'\n",
				     power_renderer.stable_labels[3].label);
			return false;
		}
	}
	{
		Options options;
		options.layout_mode = mao::VisualizerLayoutMode::BassGuitar;
		options.width = default_width_for_layout(options.layout_mode);
		options.height = default_height_for_layout(options.layout_mode);
		if (options.width != mao::kBassGuitarVisualizerWidth ||
		    options.height != mao::kBassGuitarVisualizerHeight ||
		    std::strcmp(layout_name(options.layout_mode), "bass-guitar") != 0) {
			std::fprintf(stderr, "standalone self-test: bad bass-guitar defaults\n");
			return false;
		}

		mao::VisualizerRenderer compact_renderer;
		compact_renderer.layout_mode = mao::VisualizerLayoutMode::BassGuitar;
		mao::resize_visualizer(&compact_renderer, options.width, options.height);
		mao::AnalysisSnapshot compact_snapshot = {};
		compact_snapshot.audio_seen = true;
		compact_snapshot.sequence = 77;
		compact_snapshot.rms = 0.08f;
		compact_snapshot.guitar_notes.rows[0][0].active = true;
		compact_snapshot.guitar_notes.rows[0][0].midi = 40;
		compact_snapshot.guitar_notes.rows[0][0].level = 0.85f;
		std::snprintf(compact_snapshot.guitar_notes.rows[0][0].label,
			      sizeof(compact_snapshot.guitar_notes.rows[0][0].label), "1");
		std::snprintf(compact_snapshot.guitar_chord.label, sizeof(compact_snapshot.guitar_chord.label), "E");
		compact_snapshot.guitar_chord.confidence = 0.9f;
		compact_snapshot.keyboard_notes.rows[0][0].active = true;
		compact_snapshot.keyboard_notes.rows[0][0].midi = 60;
		compact_snapshot.keyboard_notes.rows[0][0].level = 0.85f;
		std::snprintf(compact_snapshot.keyboard_chord.label, sizeof(compact_snapshot.keyboard_chord.label), "C");
		compact_snapshot.keyboard_chord.confidence = 0.9f;
		std::snprintf(compact_snapshot.root_candidates, sizeof(compact_snapshot.root_candidates), "E 74%% A 12%%");
		compact_snapshot.estimated_bpm = 120.0f;
		compact_snapshot.bpm_confidence = 0.6f;
		mao::render_visualizer(&compact_renderer, compact_snapshot, 0.0f);
		std::size_t compact_pixels = 0;
		for (std::size_t i = 0; i + 3 < compact_renderer.pixels.size(); i += 4) {
			if (compact_renderer.pixels[i] > 24 || compact_renderer.pixels[i + 1] > 30 ||
			    compact_renderer.pixels[i + 2] > 38)
				++compact_pixels;
		}
		if (compact_renderer.pixels.size() !=
			    static_cast<std::size_t>(mao::kBassGuitarVisualizerWidth) *
				    mao::kBassGuitarVisualizerHeight * 4 ||
		    compact_pixels < 1000) {
			std::fprintf(stderr, "standalone self-test: compact renderer produced too few visible pixels\n");
			return false;
		}
		if (std::strcmp(compact_renderer.stable_labels[3].label, "C") != 0) {
			std::fprintf(stderr, "standalone self-test: HalfMusic keyboard sustain was not rendered\n");
			return false;
		}
	}
	{
		if (std::strcmp(kFfmpegLogLevel, "quiet") != 0) {
			std::fprintf(stderr,
				     "standalone self-test: ffmpeg loglevel should silence broken-pipe exit noise\n");
			return false;
		}
	}
	{
		Options options;
		const std::vector<std::string> devices = {"Built-in Microphone", "Monitor of Built-in Audio Analog Stereo"};
		const std::string chosen = choose_capture_device_name(devices, options);
		if (chosen != "Monitor of Built-in Audio Analog Stereo") {
			std::fprintf(stderr, "standalone self-test: expected monitor device, got '%s'\n",
				     chosen.c_str());
			return false;
		}
		options.prefer_output_monitor = false;
		if (!choose_capture_device_name(devices, options).empty()) {
			std::fprintf(stderr, "standalone self-test: default-input should not auto-select monitor\n");
			return false;
		}
		options.device_name = "Built-in Microphone";
		if (choose_capture_device_name(devices, options) != "Built-in Microphone") {
			std::fprintf(stderr, "standalone self-test: explicit device was not preserved\n");
			return false;
		}
	}
	{
		const AspectViewport wide = aspect_fit_viewport(1920, 1200, 16, 9);
		if (wide.x != 0 || wide.y != 60 || wide.w != 1920 || wide.h != 1080) {
			std::fprintf(stderr, "standalone self-test: bad wide aspect viewport\n");
			return false;
		}
		const AspectViewport tall = aspect_fit_viewport(1000, 1000, 16, 9);
		if (tall.x != 0 || tall.y != 219 || tall.w != 1000 || tall.h != 562) {
			std::fprintf(stderr, "standalone self-test: bad tall aspect viewport\n");
			return false;
		}
		const AspectViewport exact = aspect_fit_viewport(1920, 1080, 16, 9);
		if (exact.x != 0 || exact.y != 0 || exact.w != 1920 || exact.h != 1080) {
			std::fprintf(stderr, "standalone self-test: bad exact aspect viewport\n");
			return false;
		}
		const AspectSize wide_size = aspect_preserved_window_size(1920, 1200, 16, 9);
		if (wide_size.w != 1920 || wide_size.h != 1080) {
			std::fprintf(stderr, "standalone self-test: bad wide aspect window size\n");
			return false;
		}
		const AspectSize tall_size = aspect_preserved_window_size(1000, 1000, 16, 9);
		if (tall_size.w != 1000 || tall_size.h != 563) {
			std::fprintf(stderr, "standalone self-test: bad tall aspect window size\n");
			return false;
		}
		const AspectSize minimum_size = minimum_aspect_window_size(16, 9);
		if (minimum_size.w != 640 || minimum_size.h != 360) {
			std::fprintf(stderr, "standalone self-test: bad minimum aspect window size\n");
			return false;
		}
		const AspectPlacement top_wide = top_aligned_aspect_placement(0, 0, 1920, 1200, 16, 9);
		if (top_wide.x != 0 || top_wide.y != 0 || top_wide.w != 1920 || top_wide.h != 1080) {
			std::fprintf(stderr, "standalone self-test: bad top wide aspect placement\n");
			return false;
		}
		const AspectPlacement top_short = top_aligned_aspect_placement(10, 20, 1000, 300, 16, 9);
		if (top_short.x != 243 || top_short.y != 20 || top_short.w != 533 || top_short.h != 300) {
			std::fprintf(stderr, "standalone self-test: bad top short aspect placement\n");
			return false;
		}
	}
	if (key_requests_exit(SDLK_SPACE) || !key_requests_exit(SDLK_ESCAPE) || !key_requests_exit(SDLK_q)) {
		std::fprintf(stderr, "standalone self-test: bad quit key mapping\n");
		return false;
	}
	if (!key_requests_source_cycle(SDLK_SPACE) || key_requests_source_cycle(SDLK_ESCAPE)) {
		std::fprintf(stderr, "standalone self-test: bad source-cycle key mapping\n");
		return false;
	}
	if (source_display_label(1, 3, "Monitor") != "2/3 Monitor" ||
	    source_display_label(0, 1, "Monitor") != "Monitor") {
		std::fprintf(stderr, "standalone self-test: bad numbered source label\n");
		return false;
	}
	{
		Options options;
		const std::vector<std::string> devices = {"Built-in Microphone",
								  "Monitor of Built-in Audio Analog Stereo"};
		const std::vector<LiveAudioSource> sources = build_live_audio_sources(devices, options);
	#if defined(_WIN32)
		if (sources.size() != 3 || sources.front().kind != LiveAudioSourceKind::WindowsLoopback ||
		    initial_live_audio_source_index(sources, options) != 0) {
	#else
		if (sources.size() != 2 || initial_live_audio_source_index(sources, options) != 1) {
	#endif
			std::fprintf(stderr, "standalone self-test: bad live source order for monitor preference\n");
			return false;
		}
		options.prefer_output_monitor = false;
		const std::vector<LiveAudioSource> default_sources = build_live_audio_sources(devices, options);
		if (default_sources.size() != 3 ||
		    default_sources.front().kind != LiveAudioSourceKind::SdlDefault) {
			std::fprintf(stderr, "standalone self-test: bad live source order for default input\n");
			return false;
		}
	}
	if (!run_idle_throttle_self_test())
		return false;
	if (!run_pcm_block_parity_self_test())
		return false;

	std::puts("standalone self-test: ok");
	return true;
}

struct ChildProcess {
#if defined(_WIN32)
	int read_fd = -1;
	bool start(const std::vector<std::string> &)
	{
		std::fprintf(stderr, "Compressed-file input is not included in the portable Windows build; use live capture or --raw-f32le.\n");
		return false;
	}
	void close_process() {}
#else
	pid_t pid = -1;
	int read_fd = -1;

	~ChildProcess()
	{
		close_process();
	}

	bool start(const std::vector<std::string> &args)
	{
		int pipe_fds[2] = {-1, -1};
		if (pipe(pipe_fds) != 0) {
			std::fprintf(stderr, "pipe failed: %s\n", std::strerror(errno));
			return false;
		}

		pid = fork();
		if (pid < 0) {
			std::fprintf(stderr, "fork failed: %s\n", std::strerror(errno));
			close(pipe_fds[0]);
			close(pipe_fds[1]);
			return false;
		}

		if (pid == 0) {
			dup2(pipe_fds[1], STDOUT_FILENO);
			close(pipe_fds[0]);
			close(pipe_fds[1]);

			std::vector<char *> child_argv;
			child_argv.reserve(args.size() + 1);
			for (const std::string &arg : args)
				child_argv.push_back(const_cast<char *>(arg.c_str()));
			child_argv.push_back(nullptr);
			execvp(child_argv[0], child_argv.data());
			_exit(127);
		}

		close(pipe_fds[1]);
		read_fd = pipe_fds[0];
		return true;
	}

	void drain_available_stdout()
	{
		if (read_fd < 0)
			return;

		for (int attempt = 0; attempt < 32; ++attempt) {
			pollfd pfd = {read_fd, POLLIN, 0};
			const int poll_result = poll(&pfd, 1, 0);
			if (poll_result <= 0 || !(pfd.revents & POLLIN))
				return;

			std::array<uint8_t, 4096> buffer = {};
			const ssize_t n = read(read_fd, buffer.data(), buffer.size());
			if (n <= 0)
				return;
		}
	}

	void close_process()
	{
		if (pid > 0) {
			int status = 0;
			pid_t result = waitpid(pid, &status, WNOHANG);
			if (result == 0) {
				(void)kill(pid, SIGTERM);
				for (int attempt = 0; attempt < 50; ++attempt) {
					drain_available_stdout();
					result = waitpid(pid, &status, WNOHANG);
					if (result != 0)
						break;
					usleep(10000);
				}
			}
			if (result == 0) {
				(void)kill(pid, SIGKILL);
				(void)waitpid(pid, &status, 0);
			}
			drain_available_stdout();
			pid = -1;
		}
		if (read_fd >= 0) {
			close(read_fd);
			read_fd = -1;
		}
	}
#endif
};

std::vector<std::string> ffmpeg_args(const Options &options)
{
	return {
		"ffmpeg", "-hide_banner", "-loglevel", kFfmpegLogLevel, "-nostdin", "-re", "-i", options.input_path,
		"-f", "f32le", "-ac", "1", "-ar", std::to_string(options.sample_rate), "-",
	};
}

std::vector<std::string> ffmpeg_pulse_monitor_args(const Options &options)
{
	return {
		"ffmpeg", "-hide_banner", "-loglevel", kFfmpegLogLevel, "-nostdin", "-f", "pulse", "-i",
		"@DEFAULT_MONITOR@", "-f", "f32le", "-ac", "1", "-ar", std::to_string(options.sample_rate), "-",
	};
}

struct FileAudioInput {
	ChildProcess child;
	int fd = -1;

	~FileAudioInput()
	{
		if (fd >= 0 && fd == child.read_fd) {
			child.close_process();
			fd = -1;
		} else if (fd >= 0 && fd != STDIN_FILENO) {
			close(fd);
			fd = -1;
		}
	}

	void close_input()
	{
		if (fd >= 0 && fd == child.read_fd) {
			child.close_process();
		} else if (fd >= 0 && fd != STDIN_FILENO) {
			close(fd);
		}
		fd = -1;
	}

	bool open_input(const Options &options)
	{
		if (!options.raw_f32le_path.empty()) {
			if (options.raw_f32le_path == "-") {
				fd = STDIN_FILENO;
#if defined(_WIN32)
				_setmode(fd, _O_BINARY);
#endif
				return true;
			}
#if defined(_WIN32)
			fd = open(options.raw_f32le_path.c_str(), O_RDONLY | _O_BINARY);
#else
			fd = open(options.raw_f32le_path.c_str(), O_RDONLY);
#endif
			if (fd < 0) {
				std::fprintf(stderr, "open %s failed: %s\n", options.raw_f32le_path.c_str(),
					     std::strerror(errno));
				return false;
			}
			return true;
		}

		if (!child.start(ffmpeg_args(options)))
			return false;
		fd = child.read_fd;
		return true;
	}

	bool open_pulse_monitor(const Options &options)
	{
		if (!child.start(ffmpeg_pulse_monitor_args(options)))
			return false;
		fd = child.read_fd;
		std::fprintf(stderr, "capturing speaker output through ffmpeg Pulse/PipeWire monitor\n");
		return true;
	}
};

class StandaloneAnalyzer {
	friend bool run_idle_throttle_self_test();
public:
	explicit StandaloneAnalyzer(const Options &options)
	{
		reset(options);
	}

	// AnalysisEngine now owns an optional asynchronous inference worker, so it
	// must not be copy-assigned.  Preserve the standalone hotkey behavior by
	// resetting the existing engine and all wrapper state in place.
	void reset(const Options &options)
	{
		debug_audio_ = options.debug_audio;
		if (debug_audio_)
			std::fprintf(stderr, "analyzer reset: t=%u source=%s rate=%u hop_ms=%u window_ms=%u sensitivity=%.3f silence_threshold=%.7f\n",
				SDL_GetTicks(), options.source_name.c_str(), options.sample_rate, options.update_ms,
				options.window_ms, static_cast<double>(options.sensitivity), static_cast<double>(kStandaloneSilenceRms));
		engine_.reset();
		settings_ = {};
		ring_.fill(0.0f);
		window_.fill(0.0f);
		write_pos_ = 0;
		consecutive_silent_windows_ = 0;
		silent_skip_windows_ = 0;
		sequence_ = 0;
		audio_frames_ = 0;
		analyzed_windows_ = 0;
		analysis_latency_.reset();
		cpu_percent_ = -1.0f;
		ram_mb_ = -1.0f;
		seen_nonsilent_audio_ = false;
		settings_.sample_rate = options.sample_rate;
		settings_.sensitivity = options.sensitivity;
		settings_.analysis_interval_seconds = static_cast<float>(options.update_ms) / 1000.0f;
		settings_.analysis_window_seconds = static_cast<float>(options.window_ms) / 1000.0f;
		settings_.analysis_window_samples =
			options.legacy_window ? static_cast<uint32_t>(mao::kLegacyAnalysisWindow) : 0;
		settings_.root_window_seconds = 15.0f;
		settings_.input_mode = mao::AnalysisInputMode::Auto;
		settings_.enable_vocal_detection = options.enable_vocal_detection;
		settings_.enable_other_detection = options.enable_other_detection;
		settings_.basic_pitch_vocal_fusion_enabled = options.basic_pitch;
		settings_.basic_pitch_runtime_library = options.basic_pitch_runtime;
		settings_.basic_pitch_model = options.basic_pitch_model;
		hop_samples_ = std::max<uint32_t>(1, options.sample_rate * options.update_ms / 1000);
		samples_until_analysis_ = hop_samples_;
		window_samples_ = mao::resolve_analysis_window_samples(settings_);
		const float interval_seconds = std::max(0.001f, settings_.analysis_interval_seconds);
		silence_drain_windows_ =
			std::max<uint32_t>(1, static_cast<uint32_t>(std::ceil(kStandaloneSilenceDrainSeconds /
									     interval_seconds)));
		idle_analysis_windows_ =
			std::max<uint32_t>(1, static_cast<uint32_t>(std::ceil(kStandaloneIdleAnalysisSeconds /
									     interval_seconds)));
		source_name_ = options.source_name;
		snapshot_ = engine_.analyze(nullptr, 0, settings_, source_name_.c_str(), 0);
		snapshot_.audio_seen = false;
		apply_runtime_metrics();
	}

	bool process_sample(float sample)
	{
		ring_[write_pos_] = std::clamp(sample, -2.0f, 2.0f);
		write_pos_ = (write_pos_ + 1) & (mao::kAnalysisWindow - 1);
		++audio_frames_;

		if (--samples_until_analysis_ > 0)
			return false;
		samples_until_analysis_ = hop_samples_;

		for (std::size_t i = 0; i < window_samples_; ++i) {
			const std::size_t idx = (write_pos_ + mao::kAnalysisWindow - window_samples_ + i) &
						(mao::kAnalysisWindow - 1);
			window_[i] = ring_[idx];
		}

		double square_sum = 0.0;
		for (std::size_t i = 0; i < window_samples_; ++i)
			square_sum += static_cast<double>(window_[i]) * static_cast<double>(window_[i]);
		const float window_rms = std::sqrt(static_cast<float>(square_sum / static_cast<double>(window_samples_)));
		const bool silent_window = window_rms < kStandaloneSilenceRms;
		if (silent_window) {
			consecutive_silent_windows_ = std::min<uint32_t>(consecutive_silent_windows_ + 1, 1000000);
		} else {
			consecutive_silent_windows_ = 0;
			silent_skip_windows_ = 0;
			seen_nonsilent_audio_ = true;
		}

		const bool skip = silent_window && should_skip_silent_analysis();
		if (debug_audio_)
			std::fprintf(stderr, "analysis gate: t=%u frames=%llu rms=%.9f silent=%d consecutive=%u drain=%u skipped=%u idle_stride=%u action=%s\n",
				SDL_GetTicks(), static_cast<unsigned long long>(audio_frames_), static_cast<double>(window_rms),
				silent_window ? 1 : 0, consecutive_silent_windows_, silence_drain_windows_,
				silent_skip_windows_, idle_analysis_windows_, skip ? "skip" : "analyze");
		if (skip) {
			engine_.invalidate_audio_history();
			return false;
		}

		const auto analysis_begin = debug_audio_ ? std::chrono::steady_clock::now() :
			std::chrono::steady_clock::time_point{};
		snapshot_ = engine_.analyze(window_.data(), window_samples_, settings_, source_name_.c_str(), 0);
		snapshot_.sequence = ++sequence_;
		snapshot_.audio_seen = true;
		snapshot_.audio_frames = audio_frames_;
		snapshot_.analyzed_windows = ++analyzed_windows_;
		apply_runtime_metrics();
		if (silent_window)
			silent_skip_windows_ = 0;
		if (debug_audio_) {
			const double analysis_ms = std::chrono::duration<double, std::milli>(
				std::chrono::steady_clock::now() - analysis_begin).count();
			analysis_latency_.record(analysis_ms);
			std::fprintf(stderr, "analysis result: t=%u sequence=%llu duration_ms=%.3f rms=%.9f idle=%d root=%s confidence=%.4f\n",
				SDL_GetTicks(), static_cast<unsigned long long>(sequence_),
				analysis_ms,
				static_cast<double>(snapshot_.rms), idle_silence() ? 1 : 0, snapshot_.root.label,
				static_cast<double>(snapshot_.root.confidence));
		}
		return true;
	}

	bool process_samples(const float *samples, std::size_t count)
	{
		if (!samples)
			return false;
		bool snapshot_changed = false;
		for (std::size_t index = 0; index < count; ++index) {
			if (process_sample(samples[index]))
				snapshot_changed = true;
		}
		return snapshot_changed;
	}

	mao::BoundedLatencySummary::Summary take_analysis_latency_summary()
	{
		const auto summary = analysis_latency_.summarize();
		analysis_latency_.reset();
		return summary;
	}

	void set_runtime_metrics(float cpu_percent, float ram_mb)
	{
		cpu_percent_ = cpu_percent;
		ram_mb_ = ram_mb;
		apply_runtime_metrics();
	}

	const mao::AnalysisSnapshot &snapshot() const
	{
		return snapshot_;
	}

	bool idle_silence() const
	{
		if (!snapshot_.audio_seen)
			return true;
		if (snapshot_.rms >= kStandaloneSilenceRms)
			return false;
		return !seen_nonsilent_audio_ || consecutive_silent_windows_ > silence_drain_windows_;
	}

private:
	void apply_runtime_metrics()
	{
		snapshot_.cpu_percent = cpu_percent_;
		snapshot_.ram_mb = ram_mb_;
	}

	bool should_skip_silent_analysis()
	{
		const bool draining_previous_audio =
			seen_nonsilent_audio_ && consecutive_silent_windows_ <= silence_drain_windows_;
		if (draining_previous_audio)
			return false;
		if (analyzed_windows_ == 0)
			return false;

		++silent_skip_windows_;
		return silent_skip_windows_ < idle_analysis_windows_;
	}

	mao::AnalysisEngine engine_;
	mao::AnalysisSettings settings_;
	std::array<float, mao::kAnalysisWindow> ring_ = {};
	std::array<float, mao::kAnalysisWindow> window_ = {};
	std::size_t write_pos_ = 0;
	uint32_t hop_samples_ = 2400;
	uint32_t samples_until_analysis_ = 2400;
	std::size_t window_samples_ = mao::kLegacyAnalysisWindow;
	uint32_t silence_drain_windows_ = 44;
	uint32_t idle_analysis_windows_ = 20;
	uint32_t consecutive_silent_windows_ = 0;
	uint32_t silent_skip_windows_ = 0;
	uint64_t sequence_ = 0;
	uint64_t audio_frames_ = 0;
	uint64_t analyzed_windows_ = 0;
	float cpu_percent_ = -1.0f;
	float ram_mb_ = -1.0f;
	bool seen_nonsilent_audio_ = false;
	bool debug_audio_ = false;
	mao::BoundedLatencySummary analysis_latency_;
	std::string source_name_;
	mao::AnalysisSnapshot snapshot_ = {};
};

bool run_idle_throttle_self_test()
{
	Options options;
	options.sample_rate = 48000;
	options.update_ms = 50;
	options.source_name = "idle self-test";

	StandaloneAnalyzer idle(options);
	// Exercise the actual frontend gate with the candidate explicitly enabled;
	// ordinary standalone options still keep experimental correction disabled.
	idle.settings_.experimental_pcm_tempo_correction = true;
	auto history_is = [&](std::size_t expected) {
		return mao::SourceTempoDiagnostics::pcm_count(idle.engine_) == expected &&
		       mao::SourceTempoDiagnostics::cached_pcm_count(idle.engine_) == expected;
	};
	const uint32_t hop_samples = std::max<uint32_t>(1, options.sample_rate * options.update_ms / 1000);
	const int silent_windows = 60;
	for (int window = 0; window < silent_windows; ++window) {
		for (uint32_t i = 0; i < hop_samples; ++i)
			(void)idle.process_sample(0.0f);
	}

	if (idle.snapshot().analyzed_windows > 5) {
		std::fprintf(stderr,
			     "standalone self-test: idle silence analyzed too often (%llu windows after %d silent hops)\n",
			     static_cast<unsigned long long>(idle.snapshot().analyzed_windows), silent_windows);
		return false;
	}
	if (!idle.idle_silence()) {
		std::fprintf(stderr, "standalone self-test: idle silence state was not detected\n");
		return false;
	}
	if (!history_is(0)) {
		std::fprintf(stderr, "standalone self-test: idle skips retained experimental PCM\n");
		return false;
	}

	const uint64_t before_sound = idle.snapshot().sequence;
	for (uint32_t i = 0; i < hop_samples; ++i)
		(void)idle.process_sample(i % 2 == 0 ? 0.02f : -0.02f);
	if (idle.snapshot().sequence <= before_sound || idle.idle_silence()) {
		std::fprintf(stderr, "standalone self-test: sound did not wake idle analyzer\n");
		return false;
	}
	if (!history_is(hop_samples)) {
		std::fprintf(stderr, "standalone self-test: resumed PCM did not start with one fresh hop\n");
		return false;
	}
	for (int window = 1; window < 60; ++window)
		for (uint32_t i = 0; i < hop_samples; ++i)
			(void)idle.process_sample(i % 2 == 0 ? 0.02f : -0.02f);
	if (!history_is(options.sample_rate * 3)) {
		std::fprintf(stderr, "standalone self-test: uninterrupted PCM did not fill exactly three seconds\n");
		return false;
	}
	for (int window = 0; window < silent_windows; ++window)
		for (uint32_t i = 0; i < hop_samples; ++i)
			(void)idle.process_sample(0.0f);
	if (!idle.idle_silence() || !history_is(0)) {
		std::fprintf(stderr, "standalone self-test: post-music idle retained experimental PCM\n");
		return false;
	}
	for (uint32_t i = 0; i < hop_samples; ++i)
		(void)idle.process_sample(i % 2 == 0 ? 0.02f : -0.02f);
	if (!history_is(hop_samples) || idle.idle_silence()) {
		std::fprintf(stderr, "standalone self-test: second resume reused pre-idle PCM\n");
		return false;
	}

	return true;
}

bool feed_audio_bytes(StandaloneAnalyzer *analyzer, std::vector<uint8_t> *carry, const uint8_t *data,
		      std::size_t byte_count, bool *snapshot_changed)
{
	if (!analyzer || !carry || !data || !snapshot_changed)
		return false;
	return mao::standalone_pcm::decode_f32le_blocks(
		*carry, data, byte_count, [&](const float *samples, std::size_t count) {
			if (analyzer->process_samples(samples, count))
				*snapshot_changed = true;
		});
}

bool same_pcm_test_note_cell(const mao::NoteCell &left, const mao::NoteCell &right)
{
	return std::strcmp(left.label, right.label) == 0 && left.level == right.level &&
		left.visual_level == right.visual_level && left.midi == right.midi && left.active == right.active;
}

bool same_pcm_test_note_grid(const mao::NoteGrid &left, const mao::NoteGrid &right)
{
	for (std::size_t index = 0; index < left.cells.size(); ++index)
		if (!same_pcm_test_note_cell(left.cells[index], right.cells[index])) return false;
	for (std::size_t row = 0; row < left.rows.size(); ++row)
		for (std::size_t index = 0; index < left.rows[row].size(); ++index)
			if (!same_pcm_test_note_cell(left.rows[row][index], right.rows[row][index])) return false;
	return true;
}

bool same_pcm_test_instrument(const mao::InstrumentState &left, const mao::InstrumentState &right)
{
	return std::strcmp(left.label, right.label) == 0 && left.confidence == right.confidence &&
		left.uncertain == right.uncertain;
}

bool same_pcm_test_snapshot(const mao::AnalysisSnapshot &left, const mao::AnalysisSnapshot &right)
{
	if (left.sequence != right.sequence || left.audio_frames != right.audio_frames ||
	    left.analyzed_windows != right.analyzed_windows || left.dropped_windows != right.dropped_windows ||
	    left.audio_seen != right.audio_seen || std::strcmp(left.source, right.source) != 0 ||
	    left.rms != right.rms || left.peak != right.peak || left.low_energy != right.low_energy ||
	    left.mid_energy != right.mid_energy || left.high_energy != right.high_energy ||
	    left.estimated_bpm != right.estimated_bpm || left.bpm_confidence != right.bpm_confidence ||
	    left.immediate_source_bpm != right.immediate_source_bpm ||
	    left.immediate_source_bpm_confidence != right.immediate_source_bpm_confidence ||
	    left.extended_source_bpm != right.extended_source_bpm ||
	    left.extended_source_bpm_confidence != right.extended_source_bpm_confidence ||
	    left.phase_estimated_bpm != right.phase_estimated_bpm ||
	    left.phase_bpm_confidence != right.phase_bpm_confidence ||
	    !same_pcm_test_instrument(left.root, right.root) ||
	    std::strcmp(left.root_candidates, right.root_candidates) != 0 ||
	    !same_pcm_test_instrument(left.global_chord, right.global_chord) ||
	    !same_pcm_test_instrument(left.bass, right.bass) || !same_pcm_test_note_grid(left.bass_notes, right.bass_notes) ||
	    !same_pcm_test_instrument(left.guitar, right.guitar) || !same_pcm_test_note_grid(left.guitar_notes, right.guitar_notes) ||
	    !same_pcm_test_instrument(left.guitar_chord, right.guitar_chord) ||
	    !same_pcm_test_instrument(left.guitar_raw_chord, right.guitar_raw_chord) ||
	    !same_pcm_test_instrument(left.guitar_smoothed_chord, right.guitar_smoothed_chord) ||
	    !same_pcm_test_note_grid(left.guitar_chord_analysis_notes, right.guitar_chord_analysis_notes) ||
	    !same_pcm_test_note_grid(left.guitar_chord_smoothed_notes, right.guitar_chord_smoothed_notes) ||
	    !same_pcm_test_instrument(left.keyboard, right.keyboard) ||
	    !same_pcm_test_note_grid(left.keyboard_notes, right.keyboard_notes) ||
	    !same_pcm_test_instrument(left.keyboard_chord, right.keyboard_chord) ||
	    !same_pcm_test_note_grid(left.keyboard_chord_analysis_notes, right.keyboard_chord_analysis_notes) ||
	    !same_pcm_test_note_grid(left.keyboard_chord_smoothed_notes, right.keyboard_chord_smoothed_notes) ||
	    !same_pcm_test_note_grid(left.ambiguous_notes, right.ambiguous_notes) ||
	    !same_pcm_test_instrument(left.vocal, right.vocal) || !same_pcm_test_note_grid(left.vocal_notes, right.vocal_notes) ||
	    !same_pcm_test_instrument(left.other, right.other) || !same_pcm_test_note_grid(left.other_notes, right.other_notes))
		return false;
	for (std::size_t index = 0; index < left.drums.size(); ++index)
		if (std::strcmp(left.drums[index].label, right.drums[index].label) != 0 ||
		    left.drums[index].level != right.drums[index].level ||
		    left.drums[index].active != right.drums[index].active)
			return false;
	return true;
}

bool run_pcm_block_parity_self_test()
{
	constexpr std::array<uint32_t, 5> sample_rates = {22050, 32000, 44100, 48000, 96000};
	constexpr std::array<std::size_t, 5> chunk_pattern = {4096, 7, 8191, 3, 2049};
	std::size_t matching_boundaries = 0;
	for (uint32_t sample_rate : sample_rates) {
		Options options;
		options.sample_rate = sample_rate;
		options.update_ms = 25;
		options.window_ms = 100;
		options.source_name = "PCM block parity self-test";
		StandaloneAnalyzer sample_at_a_time(options);
		StandaloneAnalyzer randomized_callbacks(options);
		StandaloneAnalyzer in_blocks(options);
		std::vector<float> pcm(sample_rate / 2 + 37);
		std::vector<uint8_t> encoded;
		encoded.reserve(pcm.size() * sizeof(float));
		for (std::size_t index = 0; index < pcm.size(); ++index) {
			const double time = static_cast<double>(index) / sample_rate;
			pcm[index] = static_cast<float>(0.21 * std::sin(2.0 * kPi * 110.0 * time) +
						       0.13 * std::sin(2.0 * kPi * 220.0 * time) +
						       0.08 * std::sin(2.0 * kPi * 440.0 * time));
			uint32_t bits = 0;
			std::memcpy(&bits, &pcm[index], sizeof(bits));
			for (unsigned int shift = 0; shift < 32; shift += 8)
				encoded.push_back(static_cast<uint8_t>((bits >> shift) & 0xff));
		}
		const std::size_t hop_samples =
			static_cast<std::size_t>(sample_rate) * options.update_ms / 1000;
		uint32_t random_state = 0x4d414f31u ^ sample_rate;
		std::size_t sample_offset = 0;
		std::size_t boundary_index = 0;
		while (sample_offset + hop_samples <= pcm.size()) {
			const std::size_t boundary = sample_offset + hop_samples;
			while (sample_offset < boundary)
				(void)sample_at_a_time.process_sample(pcm[sample_offset++]);

			std::size_t callback_offset = boundary - hop_samples;
			while (callback_offset < boundary) {
				random_state = random_state * 1664525u + 1013904223u;
				const std::size_t available = std::min<std::size_t>(boundary - callback_offset, 2048);
				const std::size_t chunk_samples = 1 + random_state % available;
				const bool changed = randomized_callbacks.process_samples(pcm.data() + callback_offset,
										 chunk_samples);
				callback_offset += chunk_samples;
				if (changed != (callback_offset == boundary)) {
					std::fprintf(stderr,
						     "standalone self-test: randomized callback split changed hop timing at %u Hz boundary %zu\n",
						     sample_rate, boundary_index);
					return false;
				}
			}
			if (!same_pcm_test_snapshot(sample_at_a_time.snapshot(), randomized_callbacks.snapshot())) {
				std::fprintf(stderr,
					     "standalone self-test: randomized callback changed analyzer output at %u Hz boundary %zu\n",
					     sample_rate, boundary_index);
				return false;
			}
			++boundary_index;
			++matching_boundaries;
		}
		if (sample_offset < pcm.size()) {
			const std::size_t remaining = pcm.size() - sample_offset;
			for (std::size_t index = sample_offset; index < pcm.size(); ++index)
				(void)sample_at_a_time.process_sample(pcm[index]);
			if (randomized_callbacks.process_samples(pcm.data() + sample_offset, remaining)) {
				std::fprintf(stderr,
					     "standalone self-test: final partial callback unexpectedly crossed a hop at %u Hz\n",
					     sample_rate);
				return false;
			}
		}
		std::vector<uint8_t> carry;
		std::size_t offset = 0;
		std::size_t chunk_index = 0;
		while (offset < encoded.size()) {
			const std::size_t count = std::min(chunk_pattern[chunk_index++ % chunk_pattern.size()],
							   encoded.size() - offset);
			if (!mao::standalone_pcm::decode_f32le_blocks(
				    carry, encoded.data() + offset, count,
				    [&](const float *samples, std::size_t sample_count) {
					    (void)in_blocks.process_samples(samples, sample_count);
				    })) {
				std::fprintf(stderr, "standalone self-test: PCM decoder rejected a chunk at %u Hz\n", sample_rate);
				return false;
			}
			offset += count;
		}
		const auto &sample_snapshot = sample_at_a_time.snapshot();
		const auto &randomized_snapshot = randomized_callbacks.snapshot();
		const auto &block_snapshot = in_blocks.snapshot();
		if (sample_snapshot.audio_frames == 0 || sample_snapshot.audio_frames != block_snapshot.audio_frames ||
		    sample_snapshot.analyzed_windows == 0 || sample_snapshot.analyzed_windows != block_snapshot.analyzed_windows ||
		    !carry.empty() || !same_pcm_test_snapshot(sample_snapshot, block_snapshot) ||
		    !same_pcm_test_snapshot(sample_snapshot, randomized_snapshot)) {
			std::fprintf(stderr,
				     "standalone self-test: block PCM changed output at %u Hz (frames=%llu/%llu windows=%llu/%llu)\n",
				     sample_rate, static_cast<unsigned long long>(sample_snapshot.audio_frames),
				     static_cast<unsigned long long>(block_snapshot.audio_frames),
				     static_cast<unsigned long long>(sample_snapshot.analyzed_windows),
				     static_cast<unsigned long long>(block_snapshot.analyzed_windows));
			return false;
		}
	}
	std::printf("standalone PCM ingestion: sample/block/randomized-callback parity passed at 22050, 32000, 44100, 48000, and 96000 Hz (%zu analysis boundaries)\n",
		    matching_boundaries);
	return true;
}

void print_capture_devices()
{
	const int count = SDL_GetNumAudioDevices(SDL_TRUE);
	if (count < 0) {
		std::fprintf(stderr, "SDL_GetNumAudioDevices failed: %s\n", SDL_GetError());
		return;
	}
	for (int i = 0; i < count; ++i) {
		const char *name = SDL_GetAudioDeviceName(i, SDL_TRUE);
		std::printf("%d\t%s%s\n", i, name ? name : "(unknown)",
			    name && looks_like_output_monitor_device(name) ? "\t(output monitor)" : "");
	}
}

std::vector<std::string> capture_device_names()
{
	std::vector<std::string> devices;
	const int count = SDL_GetNumAudioDevices(SDL_TRUE);
	if (count < 0)
		return devices;
	for (int i = 0; i < count; ++i) {
		const char *name = SDL_GetAudioDeviceName(i, SDL_TRUE);
		if (name && name[0])
			devices.emplace_back(name);
	}
	return devices;
}

SDL_AudioDeviceID open_live_capture_device(const Options &options, const LiveAudioSource &source,
					   SDL_AudioSpec *obtained, std::string *opened_name)
{
	SDL_AudioSpec desired = {};
	desired.freq = static_cast<int>(options.sample_rate);
	desired.format = AUDIO_F32SYS;
	desired.channels = 2;
	desired.samples = 1024;
	desired.callback = nullptr;

	const bool use_default = source.kind == LiveAudioSourceKind::SdlDefault;
	const char *device = use_default ? nullptr : source.name.c_str();
	const SDL_AudioDeviceID id =
		SDL_OpenAudioDevice(device, SDL_TRUE, &desired, obtained, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
	if (id == 0) {
		std::fprintf(stderr, "SDL_OpenAudioDevice failed for '%s': %s\n",
			     use_default ? "default SDL input" : source.name.c_str(), SDL_GetError());
		return 0;
	}

	if (opened_name)
		*opened_name = use_default ? "SDL CAPTURE DEFAULT" : source.name;
	std::fprintf(stderr, "capturing audio from %s\n", use_default ? "default SDL input" : source.name.c_str());
	std::fprintf(stderr, "SDL capture configuration: driver=%s id=%u rate=%d channels=%u format=0x%x samples=%u\n",
		SDL_GetCurrentAudioDriver(), id, obtained->freq, static_cast<unsigned>(obtained->channels),
		static_cast<unsigned>(obtained->format), static_cast<unsigned>(obtained->samples));
	return id;
}

struct SdlSession {
	SDL_Window *window = nullptr;
	SDL_Renderer *renderer = nullptr;
	SDL_Texture *texture = nullptr;
	SDL_AudioDeviceID capture = 0;
	int last_aspect_set_w = 0;
	int last_aspect_set_h = 0;

	~SdlSession()
	{
		if (capture)
			SDL_CloseAudioDevice(capture);
		if (texture)
			SDL_DestroyTexture(texture);
		if (renderer)
			SDL_DestroyRenderer(renderer);
		if (window)
			SDL_DestroyWindow(window);
		SDL_Quit();
	}
};

bool create_window(SdlSession *session, const Options &options)
{
	char title[128] = {};
	if (!options.source_name.empty())
		std::snprintf(title, sizeof(title), "%s %s - %s", layout_title(options.layout_mode),
			      MAO_STANDALONE_VERSION, options.source_name.c_str());
	else
		std::snprintf(title, sizeof(title), "%s %s", layout_title(options.layout_mode), MAO_STANDALONE_VERSION);
	AspectPlacement placement{SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
				  static_cast<int>(options.width), static_cast<int>(options.height)};
	SDL_Rect bounds = {};
	if (SDL_GetDisplayUsableBounds(0, &bounds) == 0 || SDL_GetDisplayBounds(0, &bounds) == 0) {
		placement = top_aligned_aspect_placement(bounds.x, bounds.y, bounds.w, bounds.h,
							 static_cast<int>(options.width),
							 static_cast<int>(options.height));
	}

	session->window = SDL_CreateWindow(title, placement.x, placement.y, placement.w, placement.h,
					   SDL_WINDOW_RESIZABLE);
	if (!session->window) {
		std::fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
		return false;
	}
	SDL_Surface *icon = SDL_CreateRGBSurfaceWithFormatFrom(
		const_cast<std::uint8_t *>(mao::generated::kAppIconRgba.data()),
		mao::generated::kAppIconWidth, mao::generated::kAppIconHeight, 32,
		mao::generated::kAppIconWidth * 4, SDL_PIXELFORMAT_RGBA32);
	if (icon) {
		SDL_SetWindowIcon(session->window, icon);
		SDL_FreeSurface(icon);
	}
	session->last_aspect_set_w = placement.w;
	session->last_aspect_set_h = placement.h;

	const AspectSize minimum_size =
		minimum_aspect_window_size(static_cast<int>(options.width), static_cast<int>(options.height));
	SDL_SetWindowMinimumSize(session->window, minimum_size.w, minimum_size.h);

	session->renderer = SDL_CreateRenderer(session->window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
	if (!session->renderer)
		session->renderer = SDL_CreateRenderer(session->window, -1, SDL_RENDERER_SOFTWARE);
	if (!session->renderer) {
		std::fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
		return false;
	}
	return true;
}

void update_window_title(SdlSession *session, const Options &options)
{
	if (!session || !session->window)
		return;
	char title[160] = {};
	std::snprintf(title, sizeof(title), "%s %s - %s", layout_title(options.layout_mode), MAO_STANDALONE_VERSION,
		      options.source_name.c_str());
	SDL_SetWindowTitle(session->window, title);
}

void preserve_window_aspect(SdlSession *session, int window_w, int window_h, int aspect_w, int aspect_h)
{
	if (!session || !session->window)
		return;

	if (window_w <= 0 || window_h <= 0)
		SDL_GetWindowSize(session->window, &window_w, &window_h);
	const AspectSize corrected = aspect_preserved_window_size(window_w, window_h, aspect_w, aspect_h);
	if (std::abs(corrected.w - window_w) <= 1 && std::abs(corrected.h - window_h) <= 1)
		return;
	if (corrected.w == session->last_aspect_set_w && corrected.h == session->last_aspect_set_h)
		return;

	session->last_aspect_set_w = corrected.w;
	session->last_aspect_set_h = corrected.h;
	SDL_SetWindowSize(session->window, corrected.w, corrected.h);
}

void restore_window_to_display_aspect(SdlSession *session, int aspect_w, int aspect_h)
{
	if (!session || !session->window)
		return;

	SDL_Rect bounds = {};
	const int display_index = std::max(0, SDL_GetWindowDisplayIndex(session->window));
	if (SDL_GetDisplayUsableBounds(display_index, &bounds) != 0 &&
	    SDL_GetDisplayBounds(display_index, &bounds) != 0) {
		SDL_RestoreWindow(session->window);
		preserve_window_aspect(session, 0, 0, aspect_w, aspect_h);
		return;
	}

	const AspectPlacement fit = top_aligned_aspect_placement(bounds.x, bounds.y, bounds.w, bounds.h,
								aspect_w, aspect_h);
	SDL_SetWindowFullscreen(session->window, 0);
	SDL_RestoreWindow(session->window);
	session->last_aspect_set_w = fit.w;
	session->last_aspect_set_h = fit.h;
	SDL_SetWindowSize(session->window, fit.w, fit.h);
	SDL_SetWindowPosition(session->window, fit.x, fit.y);
}

bool ensure_texture(SdlSession *session, const mao::VisualizerRenderer &visualizer)
{
	if (session->texture) {
		uint32_t format = 0;
		int access = 0;
		int width = 0;
		int height = 0;
		SDL_QueryTexture(session->texture, &format, &access, &width, &height);
		if (static_cast<uint32_t>(width) == visualizer.width && static_cast<uint32_t>(height) == visualizer.height)
			return true;
		SDL_DestroyTexture(session->texture);
		session->texture = nullptr;
	}

	session->texture = SDL_CreateTexture(session->renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING,
					     static_cast<int>(visualizer.width), static_cast<int>(visualizer.height));
	if (!session->texture)
		std::fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
	return session->texture != nullptr;
}

void present(SdlSession *session, const mao::VisualizerRenderer &visualizer)
{
	if (!ensure_texture(session, visualizer))
		return;

	if (SDL_UpdateTexture(session->texture, nullptr, visualizer.pixels.data(), static_cast<int>(visualizer.width * 4)) != 0)
		std::fprintf(stderr, "SDL_UpdateTexture failed: t=%u %s\n", SDL_GetTicks(), SDL_GetError());
	int output_w = static_cast<int>(visualizer.width);
	int output_h = static_cast<int>(visualizer.height);
	if (SDL_GetRendererOutputSize(session->renderer, &output_w, &output_h) != 0) {
		output_w = static_cast<int>(visualizer.width);
		output_h = static_cast<int>(visualizer.height);
	}
	const AspectViewport viewport =
		aspect_fit_viewport(output_w, output_h, static_cast<int>(visualizer.width), static_cast<int>(visualizer.height));
	const SDL_Rect destination{viewport.x, viewport.y, viewport.w, viewport.h};
	SDL_SetRenderDrawColor(session->renderer, 0, 0, 0, 255);
	if (SDL_RenderClear(session->renderer) != 0)
		std::fprintf(stderr, "SDL_RenderClear failed: t=%u %s\n", SDL_GetTicks(), SDL_GetError());
	if (SDL_RenderCopy(session->renderer, session->texture, nullptr, &destination) != 0)
		std::fprintf(stderr, "SDL_RenderCopy failed: t=%u %s\n", SDL_GetTicks(), SDL_GetError());
	SDL_RenderPresent(session->renderer);
}

int root_pitch_class_for_hardware(const mao::AnalysisSnapshot &snapshot)
{
	if (!snapshot.audio_seen || snapshot.root.confidence <= 0.0f)
		return -1;

	int pitch_class = -1;
	switch (snapshot.root.label[0]) {
	case 'C': pitch_class = 0; break;
	case 'D': pitch_class = 2; break;
	case 'E': pitch_class = 4; break;
	case 'F': pitch_class = 5; break;
	case 'G': pitch_class = 7; break;
	case 'A': pitch_class = 9; break;
	case 'B': pitch_class = 11; break;
	default: return -1;
	}
	if (snapshot.root.label[1] == '#')
		++pitch_class;
	else if (snapshot.root.label[1] == 'b')
		--pitch_class;
	return (pitch_class + 12) % 12;
}

} // namespace

int run_standalone(int argc, char **argv)
{
	Options options;
	load_runtime_options(options);
	if (!parse_options(argc, argv, &options)) {
		print_usage(argv[0]);
		return 2;
	}
	if (!configure_basic_pitch(options)) return 2;
	if (options.basic_pitch_self_test) return run_basic_pitch_self_test(options) ? 0 : 1;
	std::fprintf(stderr,
			"standalone startup: layout=%s sample_rate=%u update_ms=%u output_monitor=%s debug_audio=%s\n",
			layout_name(options.layout_mode), options.sample_rate, options.update_ms,
			options.prefer_output_monitor ? "true" : "false", options.debug_audio ? "true" : "false");
	if (options.debug_audio)
		std::fprintf(stderr, "standalone requested viewport: width=%u height=%u vocal_row=%s\n",
			options.width, options.height, options.show_vocal_row ? "true" : "false");
	if (options.show_version) {
		std::puts(MAO_STANDALONE_VERSION);
		return 0;
	}
	if (options.self_test)
		return run_self_test() ? 0 : 1;
	if (options.list_hardware) {
		mao::WindowsHardwareController::print_midi_devices();
		mao::WindowsHardwareController::print_litejam_devices();
		mao::WindowsHardwareController::print_fret_zealot_devices();
		return 0;
	}
	if (options.hardware_only) {
#if defined(_WIN32)
		if (options.hardware_test_root < 0) {
			std::fprintf(stderr, "--hardware-only requires --hardware-root note\n");
			return 2;
		}
		mao::WindowsHardwareOptions hardware_options;
		hardware_options.enabled = options.enable_hardware_control;
		hardware_options.midi_output = options.midi_output;
		hardware_options.midi_protocol = options.midi_protocol;
		hardware_options.litejam_device = options.litejam_device;
		hardware_options.fret_zealot_device = options.fret_zealot_device;
		mao::WindowsHardwareController hardware(hardware_options);
		hardware.start();
		hardware.update(options.hardware_test_root, mao::RootControlMode::Manual);
		std::fprintf(stderr, "Windows hardware probe: root=%d, waiting 3 seconds\n", options.hardware_test_root);
		std::this_thread::sleep_for(std::chrono::seconds(3));
		const mao::WindowsHardwareStatus status = hardware.status();
		std::fprintf(stderr, "Windows hardware probe: midi=%s litejam=%s fret-zealot=%s\n",
			     status.midi_connected ? "connected" : "not-found",
			     status.litejam_connected ? "connected" : "not-found",
			     status.fret_zealot_connected ? "connected" : "not-found");
		const bool missing_required =
			(options.require_midi && !status.midi_connected) ||
			(options.require_litejam && !status.litejam_connected) ||
			(options.require_fret_zealot && !status.fret_zealot_connected);
		hardware.stop();
		if (missing_required) {
			std::fprintf(stderr, "Windows hardware probe failed: a required device was not connected\n");
			return 1;
		}
		return 0;
#else
		std::fprintf(stderr, "--hardware-only is available only in the Windows standalone build\n");
		return 2;
#endif
	}

	SDL_SetMainReady();
	if (options.debug_audio) {
		SDL_LogSetAllPriority(SDL_LOG_PRIORITY_VERBOSE);
		SDL_LogSetOutputFunction([](void *, int category, SDL_LogPriority priority, const char *message) {
			std::fprintf(stderr, "SDL internal: t=%u category=%d priority=%d message=%s\n",
				SDL_GetTicks(), category, static_cast<int>(priority), message ? message : "(null)");
		}, nullptr);
	}
	SDL_version linked_sdl = {};
	SDL_GetVersion(&linked_sdl);
	std::fprintf(stderr, "diagnostic schema=3 build=%s %s SDL=%u.%u.%u status_codes=0:stopped,1:playing,2:paused\n",
		__DATE__, __TIME__, linked_sdl.major, linked_sdl.minor, linked_sdl.patch);
	const uint32_t sdl_init_flags = options.list_devices ? SDL_INIT_AUDIO : (SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS);
	if (SDL_Init(sdl_init_flags) != 0) {
		std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
		return 1;
	}

	if (options.list_devices) {
		print_capture_devices();
		SDL_Quit();
		return 0;
	}

	SdlSession session;
#if defined(_WIN32)
	WindowsLoopback loopback;
	WindowsInputCapture native_input;
	bool native_input_selected = false;
#endif
	FileAudioInput file_input;
	SDL_AudioSpec capture_spec = {};
	const bool file_mode = !options.input_path.empty() || !options.raw_f32le_path.empty();
	bool stream_fd_mode = file_mode;
	std::vector<LiveAudioSource> live_sources;
	std::size_t live_source_index = 0;
	auto close_live_source = [&]() {
#if defined(_WIN32)
		loopback.close();
		native_input.close();
		native_input_selected = false;
#endif
		if (session.capture) {
			SDL_CloseAudioDevice(session.capture);
			session.capture = 0;
		}
		if (!file_mode)
			file_input.close_input();
	};
	auto open_live_source = [&](std::size_t index) -> bool {
		if (index >= live_sources.size())
			return false;

		close_live_source();
		stream_fd_mode = false;
		const LiveAudioSource &source = live_sources[index];
		std::string opened_name = source.name;
		std::fprintf(stderr, "audio source attempt: index=%zu kind=%d name=%s\n", index,
				 static_cast<int>(source.kind), source.name.c_str());
#if defined(_WIN32)
		if (source.kind == LiveAudioSourceKind::WindowsLoopback) {
			if (!loopback.open(options.sample_rate)) {
				std::fprintf(stderr, "audio source failed: WASAPI speaker loopback\n");
				return false;
			}
			loopback.set_diagnostics(options.debug_audio);
		} else
#endif
		if (source.kind == LiveAudioSourceKind::FfmpegPulseMonitor) {
			if (!file_input.open_pulse_monitor(options))
				return false;
			stream_fd_mode = true;
		} else {
#if defined(_WIN32)
			if (native_input.open(source.kind == LiveAudioSourceKind::SdlDefault ? "" : source.name,
				options.sample_rate, options.debug_audio)) {
				native_input_selected = true;
				std::fprintf(stderr, "capture backend: native WASAPI event-driven worker source=%s\n", source.name.c_str());
			} else {
				std::fprintf(stderr, "native WASAPI open failed; falling back to SDL source=%s\n", source.name.c_str());
#endif
			session.capture = open_live_capture_device(options, source, &capture_spec, &opened_name);
			if (!session.capture) {
				std::fprintf(stderr, "audio source failed: SDL source name=%s\n", source.name.c_str());
				return false;
			}
			options.sample_rate = static_cast<uint32_t>(capture_spec.freq);
			SDL_PauseAudioDevice(session.capture, 0);
#if defined(_WIN32)
			}
#endif
		}

		live_source_index = index;
		options.source_name = source_display_label(index, live_sources.size(), opened_name);
		std::fprintf(stderr, "active audio source: %s\n", options.source_name.c_str());
		return true;
	};

	if (file_mode) {
		if (!file_input.open_input(options))
			return 1;
		if (options.source_name == "STANDALONE")
			options.source_name = "STANDALONE FILE";
	} else {
		live_sources = build_live_audio_sources(capture_device_names(), options);
		const std::size_t preferred_index = initial_live_audio_source_index(live_sources, options);
		bool opened = false;
		for (std::size_t attempt = 0; attempt < live_sources.size(); ++attempt) {
			const std::size_t index = (preferred_index + attempt) % live_sources.size();
			if (open_live_source(index)) {
				opened = true;
				break;
			}
		}
		if (!opened)
			return 1;
	}

	if (!create_window(&session, options))
		return 1;

	mao::WindowsHardwareOptions hardware_options;
	hardware_options.enabled = options.enable_hardware_control;
	hardware_options.midi_output = options.midi_output;
	hardware_options.midi_protocol = options.midi_protocol;
	hardware_options.litejam_device = options.litejam_device;
	hardware_options.fret_zealot_device = options.fret_zealot_device;
	mao::WindowsHardwareController hardware(hardware_options);
	hardware.start();
	if (options.hardware_test_root >= 0)
		hardware.update(options.hardware_test_root, mao::RootControlMode::Manual);

	mao::VisualizerRenderer visualizer;
	visualizer.layout_mode = options.layout_mode;
	visualizer.show_vocal_row = options.show_vocal_row;
	mao::resize_visualizer(&visualizer, options.width, options.height);

	StandaloneAnalyzer analyzer(options);
	mao::render_visualizer(&visualizer, analyzer.snapshot(), 0.0f);
	present(&session, visualizer);

	bool running = true;
	bool eof = false;
	uint64_t rendered_sequence = analyzer.snapshot().sequence;
	float snapshot_age = 0.0f;
	std::vector<uint8_t> carry;
	carry.reserve(sizeof(float));
	std::vector<float> capture_samples(65536 / sizeof(float));
	std::vector<float> mono_capture;
	mono_capture.reserve(capture_samples.size());
	ProcessMetricsTracker metrics_tracker;
	ProcessMetrics process_metrics;
	if (metrics_tracker.update(&process_metrics))
		analyzer.set_runtime_metrics(process_metrics.cpu_percent, process_metrics.ram_mb);
	auto last_tick = std::chrono::steady_clock::now();
	auto diagnostic_tick = last_tick;
	uint64_t diagnostic_frames = 0;
	double diagnostic_squares = 0.0;
	float diagnostic_peak = 0.0f;
	mao::CaptureDiagnostics capture_diagnostics;
	double diagnostic_analysis_ms = 0.0;
	double diagnostic_loop_ms = 0.0;
	uint32_t diagnostic_queue_max = 0;
	int diagnostic_previous_status = -1;
	mao::BoundedLatencySummary render_latency;
	mao::BoundedLatencySummary present_latency;
	auto last_present = last_tick;
	const auto frame_interval =
		std::chrono::duration<float>(1.0f / static_cast<float>(std::max<uint32_t>(1, options.fps)));
	const auto idle_frame_interval = std::chrono::duration<float>(kStandaloneIdleFrameSeconds);
	auto render_visualizer_timed = [&](float age) {
		if (!options.debug_audio) {
			mao::render_visualizer(&visualizer, analyzer.snapshot(), age);
			return;
		}
		const auto begin = std::chrono::steady_clock::now();
		mao::render_visualizer(&visualizer, analyzer.snapshot(), age);
		render_latency.record(std::chrono::duration<double, std::milli>(
			std::chrono::steady_clock::now() - begin).count());
	};
	auto present_timed = [&]() {
		if (!options.debug_audio) {
			present(&session, visualizer);
			return;
		}
		const auto begin = std::chrono::steady_clock::now();
		present(&session, visualizer);
		present_latency.record(std::chrono::duration<double, std::milli>(
			std::chrono::steady_clock::now() - begin).count());
	};
	auto reset_visual_state = [&]() {
		diagnostic_tick = std::chrono::steady_clock::now();
		diagnostic_frames = 0;
		diagnostic_squares = 0;
		diagnostic_peak = 0;
		diagnostic_analysis_ms = 0;
		diagnostic_loop_ms = 0;
		diagnostic_queue_max = 0;
		render_latency.reset();
		present_latency.reset();
		analyzer.reset(options);
		visualizer = mao::VisualizerRenderer();
		visualizer.layout_mode = options.layout_mode;
		visualizer.show_vocal_row = options.show_vocal_row;
		mao::resize_visualizer(&visualizer, options.width, options.height);
		render_visualizer_timed(0.0f);
		rendered_sequence = analyzer.snapshot().sequence;
		snapshot_age = 0.0f;
		carry.clear();
		eof = false;
		update_window_title(&session, options);
		present_timed();
		last_present = std::chrono::steady_clock::now();
	};
	bool sdl_source_reconnect_pending = false;
	uint32_t sdl_source_reconnect_attempt = 0;
	auto next_sdl_source_retry = std::chrono::steady_clock::now();
	auto recover_live_source = [&]() {
		if (file_mode || live_source_index >= live_sources.size())
			return false;
		const LiveAudioSource active_source = live_sources[live_source_index];
		Options recovery_options = options;
		recovery_options.device_name.clear();
		live_sources = build_live_audio_sources(capture_device_names(), recovery_options);
		if (live_sources.empty())
			return false;
		const std::size_t preferred_fallback = initial_live_audio_source_index(live_sources, recovery_options);
		const auto same_source = [](const LiveAudioSource &left, const LiveAudioSource &right) {
			return left.kind == right.kind && left.name == right.name;
		};
		return mao::standalone_audio::try_reopen_source(
			live_sources, active_source, preferred_fallback, same_source,
			[&](std::size_t index) { return open_live_source(index); });
	};
	auto pulse_monitor_is_active = [&]() {
		return !file_mode && live_source_index < live_sources.size() &&
			live_sources[live_source_index].kind == LiveAudioSourceKind::FfmpegPulseMonitor;
	};

#if defined(_WIN32)
	bool loopback_reconnect_pending = false;
	uint32_t loopback_reconnect_attempt = 0;
	auto next_loopback_retry = std::chrono::steady_clock::now();
	uint64_t native_dropped_frames_reported = 0;
	uint64_t native_dropped_duration_reported_us = 0;
	uint64_t native_reconnects_reported = 0;
	std::vector<float> native_samples;
	native_samples.reserve(std::max<uint32_t>(1, options.sample_rate / 4));
#endif
	auto record_queued_audio_drop = [&](uint32_t queued_bytes) {
		const uint32_t channels = capture_spec.channels;
		const uint32_t rate = capture_spec.freq > 0
			? static_cast<uint32_t>(capture_spec.freq) : options.sample_rate;
		capture_diagnostics.record_dropped_frames(
			mao::capture_frames_from_pcm_bytes(queued_bytes, channels), rate);
	};

	while (running) {
		SDL_Event event;
		bool window_changed = false;
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_AUDIODEVICEADDED || event.type == SDL_AUDIODEVICEREMOVED)
				std::fprintf(stderr, "audio device event: t=%u event=%s which=%u capture=%u active_id=%u\n",
					SDL_GetTicks(), event.type == SDL_AUDIODEVICEADDED ? "added" : "removed",
					event.adevice.which, static_cast<unsigned>(event.adevice.iscapture), session.capture);
			const bool active_sdl_capture_removed = event.type == SDL_AUDIODEVICEREMOVED &&
				mao::standalone_audio::active_sdl_capture_was_removed(
					event.adevice.iscapture != 0, event.adevice.which, session.capture);
			const bool active_monitor_removed = event.type == SDL_AUDIODEVICEREMOVED &&
				!event.adevice.iscapture && pulse_monitor_is_active();
			if (active_sdl_capture_removed || active_monitor_removed) {
				std::fprintf(stderr, "audio device removed; attempting selected-source recovery\n");
				if (active_sdl_capture_removed && session.capture)
					record_queued_audio_drop(SDL_GetQueuedAudioSize(session.capture));
				const bool recovered = recover_live_source();
				if (recovered)
					capture_diagnostics.record_reconnects();
				sdl_source_reconnect_pending = !recovered;
				sdl_source_reconnect_attempt = 0;
				next_sdl_source_retry = std::chrono::steady_clock::now() + std::chrono::milliseconds(250);
				if (!recovered)
					std::fprintf(stderr, "selected source recovery pending; waiting for a device or retry\n");
				reset_visual_state();
				window_changed = true;
				continue;
			}
			if (event.type == SDL_AUDIODEVICEADDED && sdl_source_reconnect_pending) {
				std::fprintf(stderr, "SDL audio device added; retrying source recovery\n");
				if (recover_live_source()) {
					capture_diagnostics.record_reconnects();
					sdl_source_reconnect_pending = false;
					sdl_source_reconnect_attempt = 0;
					reset_visual_state();
					window_changed = true;
				} else {
					next_sdl_source_retry = std::chrono::steady_clock::now() + std::chrono::milliseconds(250);
					std::fprintf(stderr, "selected source is still unavailable; retry scheduled\n");
				}
				continue;
			}
			if (event.type == SDL_QUIT)
				running = false;
			else if (event.type == SDL_KEYDOWN && key_requests_exit(event.key.keysym.sym))
				running = false;
			else if (!file_mode && event.type == SDL_KEYDOWN && event.key.repeat == 0 &&
				 key_requests_source_cycle(event.key.keysym.sym) && live_sources.size() > 1) {
				for (std::size_t attempt = 1; attempt <= live_sources.size(); ++attempt) {
					const std::size_t next_index = (live_source_index + attempt) % live_sources.size();
					if (!open_live_source(next_index))
						continue;
					sdl_source_reconnect_pending = false;
					sdl_source_reconnect_attempt = 0;
#if defined(_WIN32)
					loopback_reconnect_pending = false;
					loopback_reconnect_attempt = 0;
#endif
					reset_visual_state();
					window_changed = true;
					break;
				}
			}
			else if (event.type == SDL_WINDOWEVENT) {
				switch (event.window.event) {
				case SDL_WINDOWEVENT_MAXIMIZED:
					restore_window_to_display_aspect(&session, static_cast<int>(visualizer.width),
									 static_cast<int>(visualizer.height));
					window_changed = true;
					break;
				case SDL_WINDOWEVENT_RESIZED:
				case SDL_WINDOWEVENT_SIZE_CHANGED:
					if (SDL_GetWindowFlags(session.window) &
					    (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_FULLSCREEN |
					     SDL_WINDOW_FULLSCREEN_DESKTOP)) {
						restore_window_to_display_aspect(&session, static_cast<int>(visualizer.width),
										 static_cast<int>(visualizer.height));
					} else {
						preserve_window_aspect(&session, event.window.data1, event.window.data2,
								       static_cast<int>(visualizer.width),
								       static_cast<int>(visualizer.height));
					}
					window_changed = true;
					break;
				default:
					break;
				}
			}
		}

		const auto now = std::chrono::steady_clock::now();
		const float seconds = std::chrono::duration<float>(now - last_tick).count();
		last_tick = now;
		diagnostic_loop_ms = std::max(diagnostic_loop_ms, static_cast<double>(seconds) * 1000.0);
		snapshot_age += seconds;
		const bool history_active = mao::advance_visualizer_drum_history(&visualizer, seconds);
		const bool metrics_changed = metrics_tracker.update(&process_metrics);
		if (metrics_changed)
			analyzer.set_runtime_metrics(process_metrics.cpu_percent, process_metrics.ram_mb);

		bool snapshot_changed = false;
		if (sdl_source_reconnect_pending && now >= next_sdl_source_retry) {
			if (recover_live_source()) {
				std::fprintf(stderr, "audio source recovery succeeded after retry\n");
				capture_diagnostics.record_reconnects();
				sdl_source_reconnect_pending = false;
				if (!pulse_monitor_is_active())
					sdl_source_reconnect_attempt = 0;
				reset_visual_state();
				window_changed = true;
			} else {
				const uint32_t delay_ms =
					mao::standalone_audio::recovery_retry_delay_ms(sdl_source_reconnect_attempt);
				++sdl_source_reconnect_attempt;
				next_sdl_source_retry = now + std::chrono::milliseconds(delay_ms);
				std::fprintf(stderr, "audio source recovery retry in %u ms\n", delay_ms);
			}
		}
		const auto schedule_pulse_monitor_recovery = [&](const char *reason) {
			if (!pulse_monitor_is_active())
				return false;
			std::fprintf(stderr, "%s\n", reason);
			file_input.close_input();
			stream_fd_mode = false;
			eof = false;
			sdl_source_reconnect_pending = true;
			const uint32_t delay_ms =
				mao::standalone_audio::recovery_retry_delay_ms(sdl_source_reconnect_attempt);
			++sdl_source_reconnect_attempt;
			next_sdl_source_retry = now + std::chrono::milliseconds(delay_ms);
			reset_visual_state();
			window_changed = true;
			return true;
		};
#if defined(_WIN32)
		if (loopback_reconnect_pending && now >= next_loopback_retry) {
			const bool current_source_is_loopback =
				!file_mode && live_source_index < live_sources.size() &&
				live_sources[live_source_index].kind == LiveAudioSourceKind::WindowsLoopback;
			if (!current_source_is_loopback) {
				loopback_reconnect_pending = false;
				loopback_reconnect_attempt = 0;
			} else if (open_live_source(live_source_index)) {
				std::fprintf(stderr, "WASAPI speaker loopback reconnected\n");
				capture_diagnostics.record_reconnects();
				loopback_reconnect_pending = false;
				loopback_reconnect_attempt = 0;
				reset_visual_state();
				window_changed = true;
			} else {
				const uint32_t backoff_shift = std::min<uint32_t>(loopback_reconnect_attempt, 2);
				const uint32_t delay_ms = std::min<uint32_t>(500u, 250u << backoff_shift);
				++loopback_reconnect_attempt;
				next_loopback_retry = now + std::chrono::milliseconds(delay_ms);
				std::fprintf(stderr, "WASAPI speaker loopback retry in %u ms\n", delay_ms);
			}
		}
		if (loopback.active()) {
			if (loopback.endpoint_changed() || !loopback.pump([&](const float *samples, std::size_t count) {
				if (analyzer.process_samples(samples, count)) snapshot_changed = true;
			})) {
				if (!loopback_reconnect_pending) {
					std::fprintf(stderr, "WASAPI speaker loopback lost; attempting automatic recovery\n");
					loopback_reconnect_attempt = 0;
					next_loopback_retry = now;
				}
				loopback_reconnect_pending = true;
			}
			loopback.maybe_log_diagnostics();
		}
		if (native_input_selected) {
			native_samples.clear();
			native_input.drain(native_samples);
			const auto begin = options.debug_audio ? std::chrono::steady_clock::now() :
				std::chrono::steady_clock::time_point{};
			diagnostic_queue_max = std::max(diagnostic_queue_max, static_cast<uint32_t>(native_samples.size() * sizeof(float)));
			for (float sample : native_samples) {
				++diagnostic_frames;
				diagnostic_squares += static_cast<double>(sample) * sample;
				diagnostic_peak = std::max(diagnostic_peak, std::fabs(sample));
			}
			if (analyzer.process_samples(native_samples.data(), native_samples.size()))
				snapshot_changed = true;
			if (options.debug_audio)
				diagnostic_analysis_ms += std::chrono::duration<double, std::milli>(
					std::chrono::steady_clock::now() - begin).count();
			if (native_input.failed()) {
				std::fprintf(stderr, "native capture stopped; reopening selected source\n");
				if (open_live_source(live_source_index)) {
					capture_diagnostics.record_reconnects();
					reset_visual_state();
				}
				else { std::fprintf(stderr, "selected capture source recovery failed; exiting\n"); running = false; }
			}
		}
#endif
		if (stream_fd_mode && !eof) {
#if defined(_WIN32)
			std::array<uint8_t, 8192> bytes = {};
			const int n = _read(file_input.fd, bytes.data(), static_cast<unsigned int>(bytes.size()));
			if (n > 0)
				feed_audio_bytes(&analyzer, &carry, bytes.data(), static_cast<std::size_t>(n), &snapshot_changed);
			else
				eof = true;
#else
			pollfd pfd = {file_input.fd, POLLIN, 0};
			const int poll_result = poll(&pfd, 1, 4);
			if (poll_result > 0 && (pfd.revents & POLLIN)) {
				std::array<uint8_t, 8192> bytes = {};
				const ssize_t n = read(file_input.fd, bytes.data(), bytes.size());
				if (n > 0) {
					if (pulse_monitor_is_active())
						sdl_source_reconnect_attempt = 0;
					feed_audio_bytes(&analyzer, &carry, bytes.data(), static_cast<std::size_t>(n),
							 &snapshot_changed);
				} else if (n == 0) {
					if (!schedule_pulse_monitor_recovery(
						    "Pulse/PipeWire monitor stream ended; attempting recovery"))
						eof = true;
				} else if (errno != EINTR && errno != EAGAIN) {
					std::fprintf(stderr, "audio read failed: %s\n", std::strerror(errno));
					if (!schedule_pulse_monitor_recovery(
						    "Pulse/PipeWire monitor read failed; attempting recovery"))
						eof = true;
				}
			} else if (poll_result > 0 && (pfd.revents & (POLLHUP | POLLERR | POLLNVAL))) {
				if (!schedule_pulse_monitor_recovery(
					    "Pulse/PipeWire monitor poll ended; attempting recovery"))
					eof = true;
			}
#endif
		} else if (!stream_fd_mode && session.capture) {
			const int status = static_cast<int>(SDL_GetAudioDeviceStatus(session.capture));
			if (status != diagnostic_previous_status) {
				std::fprintf(stderr, "SDL capture status changed: t=%u device=%u previous=%d current=%d source=%s\n",
					SDL_GetTicks(), session.capture, diagnostic_previous_status, status, options.source_name.c_str());
				diagnostic_previous_status = status;
			}
			if (status == SDL_AUDIO_STOPPED && !sdl_source_reconnect_pending) {
				std::fprintf(stderr, "SDL capture stopped; scheduling selected-source recovery\n");
				record_queued_audio_drop(SDL_GetQueuedAudioSize(session.capture));
				SDL_ClearQueuedAudio(session.capture);
				sdl_source_reconnect_pending = true;
				sdl_source_reconnect_attempt = 0;
				next_sdl_source_retry = now + std::chrono::milliseconds(250);
				reset_visual_state();
				window_changed = true;
			}
			const uint32_t queued = SDL_GetQueuedAudioSize(session.capture);
			diagnostic_queue_max = std::max(diagnostic_queue_max, queued);
			if (mao::sdl_capture_backlog_exceeded(queued, static_cast<uint32_t>(capture_spec.freq),
								    capture_spec.channels)) {
				record_queued_audio_drop(queued);
				const uint32_t limit = mao::sdl_capture_backlog_limit_bytes(
					static_cast<uint32_t>(capture_spec.freq), capture_spec.channels);
				const double queued_ms = 1000.0 * queued /
					(static_cast<double>(capture_spec.freq) * capture_spec.channels * sizeof(float));
				std::fprintf(stderr,
					"SDL capture backlog exceeded %u ms: queued_bytes=%u queued_ms=%.1f limit_bytes=%u; dropping stale audio and resetting analyzer\n",
					mao::kSdlCaptureBacklogLimitMs, queued, queued_ms, limit);
				SDL_ClearQueuedAudio(session.capture);
				reset_visual_state();
				window_changed = true;
			} else if (capture_spec.channels > 0 && queued >= capture_spec.channels * sizeof(float)) {
				const uint32_t frame_bytes = capture_spec.channels * sizeof(float);
				const uint32_t dequeue_capacity =
					static_cast<uint32_t>(capture_samples.size() * sizeof(float)) / frame_bytes * frame_bytes;
				const uint32_t wanted = std::min<uint32_t>(queued, dequeue_capacity);
				SDL_ClearError();
				const uint32_t got = SDL_DequeueAudio(session.capture, capture_samples.data(), wanted);
				if (got != wanted || SDL_GetError()[0])
					std::fprintf(stderr, "SDL dequeue warning: t=%u device=%u wanted=%u got=%u error=%s\n",
						SDL_GetTicks(), session.capture, wanted, got, SDL_GetError());
				if (got >= frame_bytes) {
					const std::size_t frame_count = got / frame_bytes;
					const std::size_t usable_bytes = frame_count * frame_bytes;
					if (usable_bytes != got)
						std::fprintf(stderr, "SDL dequeue returned an incomplete audio frame: got=%u frame_bytes=%u\n",
							     got, frame_bytes);
					const auto downmix_mode = mao::downmix_interleaved_f32(
						capture_samples.data(), frame_count, capture_spec.channels, mono_capture);
					if (options.debug_audio) {
						double block_sum = 0, block_squares = 0;
						float block_min = 0, block_max = 0;
						uint32_t invalid = 0;
						for (std::size_t i = 0; i < frame_count * capture_spec.channels; ++i)
							invalid += !std::isfinite(capture_samples[i]);
						uint32_t zeros = 0, clipped = 0;
						for (std::size_t frame = 0; frame < mono_capture.size(); ++frame) {
							const float value = mono_capture[frame];
							if (frame == 0) block_min = block_max = value;
							block_min = std::min(block_min, value);
							block_max = std::max(block_max, value);
							block_sum += value;
							block_squares += static_cast<double>(value) * value;
							zeros += value == 0.0f;
							clipped += std::fabs(value) >= 1.0f;
							diagnostic_squares += static_cast<double>(value) * value;
							diagnostic_peak = std::max(diagnostic_peak, std::fabs(value));
							++diagnostic_frames;
						}
						const double count = static_cast<double>(mono_capture.size());
						const char *downmix_label = downmix_mode == mao::StereoDownmixMode::SelectLeft ? "left" :
							downmix_mode == mao::StereoDownmixMode::SelectRight ? "right" :
							downmix_mode == mao::StereoDownmixMode::LayoutWeighted ? "speaker-layout" :
							downmix_mode == mao::StereoDownmixMode::Mono ? "mono" : "average";
						std::fprintf(stderr, "SDL block: t=%u device=%u queued_bytes=%u wanted=%u got=%u remaining=%u frames=%zu channels=%u downmix=%s min=%.9f max=%.9f mean=%.9f rms=%.9f zeros=%u invalid=%u clipped=%u\n",
							SDL_GetTicks(), session.capture, queued, wanted, got, SDL_GetQueuedAudioSize(session.capture),
							mono_capture.size(), static_cast<unsigned>(capture_spec.channels), downmix_label,
							static_cast<double>(block_min), static_cast<double>(block_max),
							count ? block_sum / count : 0, count ? std::sqrt(block_squares / count) : 0,
							zeros, invalid, clipped);
					}
					if (!mono_capture.empty()) {
						const auto analysis_start = options.debug_audio ? std::chrono::steady_clock::now() :
							std::chrono::steady_clock::time_point{};
						if (analyzer.process_samples(mono_capture.data(), mono_capture.size()))
							snapshot_changed = true;
						if (options.debug_audio)
							diagnostic_analysis_ms += std::chrono::duration<double, std::milli>(
								std::chrono::steady_clock::now() - analysis_start).count();
					}
				}
			}
		}

		if (options.debug_audio) {
			const auto diagnostic_now = std::chrono::steady_clock::now();
			if (diagnostic_now - diagnostic_tick >= std::chrono::seconds(1)) {
				const double elapsed = std::chrono::duration<double>(diagnostic_now - diagnostic_tick).count();
				int capture_status = session.capture ? static_cast<int>(SDL_GetAudioDeviceStatus(session.capture)) : -1;
#if defined(_WIN32)
				if (native_input_selected) capture_status = native_input.failed() ? 0 : 1;
				const uint64_t native_dropped_frames = native_input.dropped_samples();
				const uint64_t native_dropped_duration_us = native_input.dropped_duration_microseconds();
				if (native_dropped_frames >= native_dropped_frames_reported &&
				    native_dropped_duration_us >= native_dropped_duration_reported_us) {
					capture_diagnostics.record_dropped_duration(
						native_dropped_frames - native_dropped_frames_reported,
						native_dropped_duration_us - native_dropped_duration_reported_us);
					native_dropped_frames_reported = native_dropped_frames;
					native_dropped_duration_reported_us = native_dropped_duration_us;
				}
				const uint64_t native_reconnects = native_input.reconnects();
				if (native_reconnects >= native_reconnects_reported) {
					capture_diagnostics.record_reconnects(native_reconnects - native_reconnects_reported);
					native_reconnects_reported = native_reconnects;
				}
#endif
				std::fprintf(stderr,
					"capture heartbeat: uptime_ms=%u source=%s elapsed=%.3f status=%d frames=%llu rms=%.6f peak=%.6f queue_max_ms=%.1f dropped_frames=%llu dropped_ms=%.3f reconnects=%llu analysis_ms=%.1f loop_max_ms=%.1f sequence=%llu idle=%d snapshot_rms=%.6f\n",
					SDL_GetTicks(), options.source_name.c_str(), elapsed,
					capture_status,
					static_cast<unsigned long long>(diagnostic_frames),
					diagnostic_frames ? std::sqrt(diagnostic_squares / diagnostic_frames) : 0.0,
					static_cast<double>(diagnostic_peak),
					1000.0 * diagnostic_queue_max / (sizeof(float) * options.sample_rate),
					static_cast<unsigned long long>(capture_diagnostics.dropped_frames()),
					capture_diagnostics.dropped_milliseconds(),
					static_cast<unsigned long long>(capture_diagnostics.reconnects()),
					diagnostic_analysis_ms, diagnostic_loop_ms,
					static_cast<unsigned long long>(analyzer.snapshot().sequence),
					analyzer.idle_silence() ? 1 : 0, static_cast<double>(analyzer.snapshot().rms));
				log_latency_summary("analysis", analyzer.take_analysis_latency_summary());
				log_latency_summary("render", render_latency.summarize());
				log_latency_summary("present", present_latency.summarize());
				render_latency.reset();
				present_latency.reset();
				diagnostic_tick = diagnostic_now;
				diagnostic_frames = 0;
				diagnostic_squares = 0;
				diagnostic_peak = 0;
				diagnostic_analysis_ms = 0;
				diagnostic_loop_ms = 0;
				diagnostic_queue_max = 0;
			}
		}

		bool should_present = window_changed;
		const bool idle_visual = analyzer.idle_silence() && !history_active;
		const auto present_interval = idle_visual ? idle_frame_interval : frame_interval;
		if (snapshot_changed || metrics_changed || analyzer.snapshot().sequence != rendered_sequence) {
			if (mao::snapshot_resets_visualizer_age(analyzer.snapshot()))
				snapshot_age = 0.0f;
			mao::append_visualizer_drum_hits(&visualizer, analyzer.snapshot());
			render_visualizer_timed(snapshot_age);
			const int hardware_root = options.hardware_test_root >= 0
				? options.hardware_test_root : root_pitch_class_for_hardware(analyzer.snapshot());
			hardware.update(hardware_root,
				options.hardware_test_root >= 0 ? mao::RootControlMode::Manual : mao::RootControlMode::Auto);
			rendered_sequence = analyzer.snapshot().sequence;
			should_present = true;
		} else if (should_present || std::chrono::steady_clock::now() - last_present >= present_interval) {
			render_visualizer_timed(snapshot_age);
			should_present = true;
		}

		if (should_present) {
			present_timed();
			last_present = std::chrono::steady_clock::now();
		}

		if (eof && !options.hold_on_eof)
			break;
		SDL_Delay(analyzer.idle_silence() ? kStandaloneIdleLoopDelayMs : kStandaloneActiveLoopDelayMs);
	}

	hardware.stop();
	if (options.debug_audio) {
		log_latency_summary("analysis", analyzer.take_analysis_latency_summary());
		log_latency_summary("render", render_latency.summarize());
		log_latency_summary("present", present_latency.summarize());
	}
	std::fprintf(stderr, "standalone shutdown: uptime_ms=%u source=%s\n", SDL_GetTicks(), options.source_name.c_str());
	return 0;
}

int main(int argc, char **argv)
{
	bool write_run_diagnostics = true;
	for (int i = 1; i < argc; ++i) {
		const std::string argument = argv[i];
		if (argument == "--help" || argument == "-h" || argument == "--self-test" ||
		    argument == "--basic-pitch-self-test" ||
		    argument == "--raw-f32le" || argument == "--list-hardware" ||
		    argument == "--list-devices" ||
		    argument == "--hardware-only") {
			write_run_diagnostics = false;
			break;
		}
	}
	// Keep command responses and piped raw-audio diagnostics visible to callers.
	if (write_run_diagnostics) {
#if defined(_WIN32)
		open_windows_diagnostic_log();
#else
		open_portable_diagnostic_log();
#endif
	}
	const int exit_status = run_standalone(argc, argv);
	if (write_run_diagnostics)
		std::fprintf(stderr, "standalone exit status: %d\n", exit_status);
	return exit_status;
}

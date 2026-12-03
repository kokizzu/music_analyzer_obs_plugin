#include "analyzer.hpp"
#include "fret_control.hpp"
#include "visualizer_renderer.hpp"

#include <android/bitmap.h>
#include <android/log.h>
#include <jni.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <vector>

namespace {

constexpr const char *kLogTag = "MusicAnalyzer";
constexpr float kAndroidSilenceRms = 0.0025f;
constexpr float kAndroidSilenceDrainSeconds = 2.2f;
constexpr float kAndroidIdleAnalysisSeconds = 1.0f;

struct AndroidAnalyzer {
	mao::AnalysisEngine engine;
	mao::AnalysisSettings settings;
	mao::VisualizerRenderer renderer;
	mao::FretControlState fret_control;
	mao::AnalysisSnapshot snapshot;
	std::array<float, mao::kAnalysisWindow> ring = {};
	std::vector<float> input_buffer;
	std::vector<float> decimated_buffer;
	std::vector<float> analysis_window;
	std::mutex snapshot_mutex;
	std::mutex control_mutex;
	char source_name[64] = "ANDROID";
	uint64_t sequence = 0;
	uint64_t audio_frames = 0;
	uint32_t input_sample_rate = 48000;
	uint32_t decimation_factor = 1;
	uint32_t decimation_count = 0;
	std::size_t ring_write_pos = 0;
	std::size_t buffered_samples = 0;
	std::size_t samples_since_analysis = 0;
	float decimation_sum = 0.0f;
	uint32_t silence_drain_windows = 44;
	uint32_t idle_analysis_windows = 20;
	uint32_t consecutive_silent_windows = 0;
	uint32_t silent_skip_windows = 0;
	std::atomic<float> cpu_percent{-1.0f};
	std::atomic<float> ram_mb{-1.0f};
	std::atomic<float> battery_percent{-1.0f};
	std::atomic<bool> battery_charging{false};
	bool seen_nonsilent_audio = false;
};

AndroidAnalyzer *from_handle(jlong handle)
{
	return reinterpret_cast<AndroidAnalyzer *>(static_cast<intptr_t>(handle));
}

std::size_t interval_samples(const mao::AnalysisSettings &settings)
{
	const float interval = std::max(0.01f, settings.analysis_interval_seconds);
	return std::max<std::size_t>(1, static_cast<std::size_t>(interval * static_cast<float>(settings.sample_rate)));
}

std::size_t window_samples(const mao::AnalysisSettings &settings)
{
	return std::max<std::size_t>(1, mao::resolve_analysis_window_samples(settings));
}

void push_audio_samples(AndroidAnalyzer *state, const float *samples, std::size_t count)
{
	for (std::size_t i = 0; i < count; ++i) {
		state->ring[state->ring_write_pos] = samples[i];
		state->ring_write_pos = (state->ring_write_pos + 1) % state->ring.size();
	}
	state->buffered_samples = std::min<std::size_t>(state->buffered_samples + count, state->ring.size());
	state->samples_since_analysis += count;
}

void push_input_samples(AndroidAnalyzer *state, const float *samples, std::size_t count)
{
	state->audio_frames += static_cast<uint64_t>(count);
	if (state->decimation_factor <= 1) {
		push_audio_samples(state, samples, count);
		return;
	}

	if (state->decimated_buffer.empty())
		return;

	std::size_t out_count = 0;
	for (std::size_t i = 0; i < count; ++i) {
		state->decimation_sum += samples[i];
		++state->decimation_count;
		if (state->decimation_count < state->decimation_factor)
			continue;
		state->decimated_buffer[out_count++] =
			state->decimation_sum / static_cast<float>(state->decimation_factor);
		state->decimation_sum = 0.0f;
		state->decimation_count = 0;
		if (out_count == state->decimated_buffer.size()) {
			push_audio_samples(state, state->decimated_buffer.data(), out_count);
			out_count = 0;
		}
	}
	if (out_count > 0)
		push_audio_samples(state, state->decimated_buffer.data(), out_count);
}

float ring_window_rms(const AndroidAnalyzer *state, std::size_t window)
{
	const std::size_t start = (state->ring_write_pos + state->ring.size() - window) % state->ring.size();
	double square_sum = 0.0;
	for (std::size_t i = 0; i < window; ++i) {
		const float sample = state->ring[(start + i) % state->ring.size()];
		square_sum += static_cast<double>(sample) * static_cast<double>(sample);
	}
	return std::sqrt(static_cast<float>(square_sum / static_cast<double>(std::max<std::size_t>(1, window))));
}

bool should_skip_silent_analysis(AndroidAnalyzer *state)
{
	const bool draining_previous_audio =
		state->seen_nonsilent_audio && state->consecutive_silent_windows <= state->silence_drain_windows;
	if (draining_previous_audio)
		return false;
	if (state->sequence == 0)
		return false;

	++state->silent_skip_windows;
	return state->silent_skip_windows < state->idle_analysis_windows;
}

void copy_ring_window(AndroidAnalyzer *state, std::size_t window)
{
	if (state->analysis_window.size() != window)
		state->analysis_window.resize(window);
	const std::size_t start = (state->ring_write_pos + state->ring.size() - window) % state->ring.size();
	for (std::size_t i = 0; i < window; ++i)
		state->analysis_window[i] = state->ring[(start + i) % state->ring.size()];
}

bool analyze_if_ready(AndroidAnalyzer *state)
{
	const std::size_t window = window_samples(state->settings);
	const std::size_t interval = interval_samples(state->settings);
	if (state->buffered_samples < window || state->samples_since_analysis < interval)
		return false;

	state->samples_since_analysis = 0;
	const float window_rms = ring_window_rms(state, window);
	const bool silent_window = window_rms < kAndroidSilenceRms;
	if (silent_window) {
		state->consecutive_silent_windows = std::min<uint32_t>(state->consecutive_silent_windows + 1, 1000000);
	} else {
		state->consecutive_silent_windows = 0;
		state->silent_skip_windows = 0;
		state->seen_nonsilent_audio = true;
	}

	if (silent_window && should_skip_silent_analysis(state))
		return false;

	copy_ring_window(state, window);

	char source_name[64] = {};
	{
		std::lock_guard<std::mutex> lock(state->snapshot_mutex);
		std::snprintf(source_name, sizeof(source_name), "%s", state->source_name);
	}

	mao::AnalysisSnapshot snapshot =
		state->engine.analyze(state->analysis_window.data(), window, state->settings, source_name, 0);
	snapshot.sequence = ++state->sequence;
	snapshot.audio_seen = state->audio_frames > 0;
	snapshot.audio_frames = state->audio_frames;
	snapshot.analyzed_windows = state->sequence;
	snapshot.cpu_percent = state->cpu_percent.load(std::memory_order_relaxed);
	snapshot.ram_mb = state->ram_mb.load(std::memory_order_relaxed);
	snapshot.battery_percent = state->battery_percent.load(std::memory_order_relaxed);
	snapshot.battery_charging = state->battery_charging.load(std::memory_order_relaxed);
	if (silent_window)
		state->silent_skip_windows = 0;

	{
		std::lock_guard<std::mutex> lock(state->snapshot_mutex);
		state->snapshot = snapshot;
	}
	{
		std::lock_guard<std::mutex> lock(state->control_mutex);
		state->fret_control.set_detected_root_label(snapshot.root.label);
	}
	return true;
}

jbyteArray copy_byte_array(JNIEnv *env, const std::vector<uint8_t> &bytes)
{
	jbyteArray output = env->NewByteArray(static_cast<jsize>(bytes.size()));
	if (!output || bytes.empty())
		return output;
	env->SetByteArrayRegion(output, 0, static_cast<jsize>(bytes.size()),
				 reinterpret_cast<const jbyte *>(bytes.data()));
	return output;
}

int rendered_text_width(const char *text, int scale)
{
	return text ? static_cast<int>(std::strlen(text)) * scale * 6 : 0;
}

constexpr int kRootModeTouchTarget = 6;

int analyzer_touch_target(const mao::VisualizerRenderer &renderer, const mao::AnalysisSnapshot &snapshot,
			  const mao::ExternalControlDisplay &control, int x, int y)
{
	const int header_y_offset = renderer.layout_mode == mao::VisualizerLayoutMode::BassGuitar ? -8 : -10;
	const int title_y = std::max(0, 24 + header_y_offset);
	const char *source = snapshot.source[0] ? snapshot.source : "WAITING";
	const int source_x = 28 + rendered_text_width("MUSIC ANALYZER  ", 3);
	const int source_right = source_x + rendered_text_width(source, 3);
	if (x >= source_x - 6 && x <= source_right + 6 && y >= title_y - 6 && y <= title_y + 28)
		return 0;

	if (!control.visible || y < static_cast<int>(renderer.height) - 80 || y >= static_cast<int>(renderer.height))
		return -1;

	char bpm_value[16] = {};
	char bpm_confidence[16] = {};
	if (snapshot.estimated_bpm > 0.0f && snapshot.bpm_confidence > 0.05f) {
		std::snprintf(bpm_value, sizeof(bpm_value), "%.0f", snapshot.estimated_bpm);
		std::snprintf(bpm_confidence, sizeof(bpm_confidence), "%.0f%%", snapshot.bpm_confidence * 100.0f);
	} else {
		std::snprintf(bpm_value, sizeof(bpm_value), "--");
	}
	const int bpm_width = rendered_text_width("BPM ", 2) + rendered_text_width(bpm_value, 2) +
			      (bpm_confidence[0] ? rendered_text_width(" ", 2) +
						   rendered_text_width(bpm_confidence, 2) :
						   0);
	const int bpm_x = std::max(28, static_cast<int>(renderer.width) - 28 - bpm_width);
	static constexpr std::array<const char *, 12> kRootNames = {
		"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B",
	};
	static constexpr std::array<const char *, 5> kDeviceNames = {"AU", "LJ", "FZ", "APC", "MV"};
	char mode_root[24] = {};
	const int root = std::clamp(control.effective_root, 0, 11);
	std::snprintf(mode_root, sizeof(mode_root), "%s %s%s",
		      control.mode == mao::RootControlMode::Auto ? "AUTO" : "MAN",
		      kRootNames[static_cast<std::size_t>(root)], control.autoconnect ? "" : " OFF");
	int control_width = rendered_text_width(mode_root, 2);
	for (const char *device_name : kDeviceNames)
		control_width += rendered_text_width(" ", 2) + rendered_text_width(device_name, 2) +
				 rendered_text_width("+", 2);
	const int mode_x = std::max(28, bpm_x - 14 - control_width);
	const int mode_right = mode_x + rendered_text_width(mode_root, 2);
	if (x >= mode_x - 4 && x <= mode_right + 4)
		return kRootModeTouchTarget;
	int device_x = mode_right;
	for (std::size_t i = 0; i < kDeviceNames.size(); ++i) {
		device_x += rendered_text_width(" ", 2);
		const int device_right = device_x + rendered_text_width(kDeviceNames[i], 2) +
					 rendered_text_width("+", 2);
		if (x >= device_x - 4 && x <= device_right + 4)
			return 1 + static_cast<int>(i);
		device_x = device_right;
	}
	return -1;
}

} // namespace

extern "C" JNIEXPORT jlong JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeCreate(JNIEnv *, jclass, jint sample_rate, jint width,
							       jint height, jboolean bass_guitar)
{
	auto *state = new AndroidAnalyzer();
	state->settings.sample_rate = static_cast<uint32_t>(std::max(8000, static_cast<int>(sample_rate)));
	state->input_sample_rate = state->settings.sample_rate;
	if (state->input_sample_rate >= 44100) {
		state->decimation_factor = 2;
		state->settings.sample_rate = state->input_sample_rate / state->decimation_factor;
	}
	state->settings.input_mode = mao::AnalysisInputMode::FullMix;
	state->settings.enable_vocal_detection = false;
	state->settings.enable_other_detection = false;
	state->settings.analysis_interval_seconds = 0.10f;
	state->settings.analysis_window_seconds = static_cast<float>(mao::kDefaultAnalysisWindowMs) / 1000.0f;
	const float interval_seconds = std::max(0.001f, state->settings.analysis_interval_seconds);
	state->silence_drain_windows =
		std::max<uint32_t>(1, static_cast<uint32_t>(std::ceil(kAndroidSilenceDrainSeconds / interval_seconds)));
	state->idle_analysis_windows =
		std::max<uint32_t>(1, static_cast<uint32_t>(std::ceil(kAndroidIdleAnalysisSeconds / interval_seconds)));
	state->renderer.layout_mode =
		bass_guitar ? mao::VisualizerLayoutMode::BassGuitar : mao::VisualizerLayoutMode::Complete;
	state->renderer.show_vocal_row = false;
	const uint32_t render_width =
		width > 0 ? static_cast<uint32_t>(width) :
			    (bass_guitar ? mao::kBassGuitarVisualizerWidth : mao::kDefaultVisualizerWidth);
	const uint32_t render_height =
		height > 0 ? static_cast<uint32_t>(height) :
			     (bass_guitar ? mao::kBassGuitarVisualizerHeight : mao::kDefaultVisualizerHeight);
	mao::resize_visualizer(&state->renderer, render_width, render_height);
	state->renderer.external_control = state->fret_control.display();
	state->analysis_window.resize(window_samples(state->settings));
	state->input_buffer.resize(std::max<std::size_t>(4096, interval_samples(state->settings) * 4));
	state->decimated_buffer.resize(state->input_buffer.size() / std::max<uint32_t>(1, state->decimation_factor) + 1);
	mao::render_visualizer(&state->renderer, state->snapshot, 0.0f);
	return static_cast<jlong>(reinterpret_cast<intptr_t>(state));
}

extern "C" JNIEXPORT void JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeDestroy(JNIEnv *, jclass, jlong handle)
{
	delete from_handle(handle);
}

extern "C" JNIEXPORT void JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeSetSourceName(JNIEnv *env, jclass, jlong handle,
								      jstring source_name)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return;

	const char *text = source_name ? env->GetStringUTFChars(source_name, nullptr) : nullptr;
	{
		std::lock_guard<std::mutex> lock(state->snapshot_mutex);
		std::snprintf(state->source_name, sizeof(state->source_name), "%s", text && text[0] ? text : "ANDROID");
		std::snprintf(state->snapshot.source, sizeof(state->snapshot.source), "%s", state->source_name);
	}
	if (text)
		env->ReleaseStringUTFChars(source_name, text);
}

extern "C" JNIEXPORT jboolean JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativePushSamples(JNIEnv *env, jclass, jlong handle,
								    jfloatArray input, jint length)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state || !input || length <= 0)
		return JNI_FALSE;

	const jsize array_len = env->GetArrayLength(input);
	const jsize read_len = std::min<jsize>(array_len, length);
	if (state->input_buffer.empty())
		return JNI_FALSE;
	jsize offset = 0;
	const jsize capacity = static_cast<jsize>(state->input_buffer.size());
	while (offset < read_len) {
		const jsize chunk = std::min<jsize>(capacity, read_len - offset);
		env->GetFloatArrayRegion(input, offset, chunk, state->input_buffer.data());
		push_input_samples(state, state->input_buffer.data(), static_cast<std::size_t>(chunk));
		offset += chunk;
	}
	return analyze_if_ready(state) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeSetRuntimeMetrics(JNIEnv *, jclass, jlong handle,
									  jfloat cpu_percent,
									  jfloat ram_mb,
									  jfloat battery_percent,
									  jboolean battery_charging)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return;

	state->cpu_percent.store(cpu_percent, std::memory_order_relaxed);
	state->ram_mb.store(ram_mb, std::memory_order_relaxed);
	state->battery_percent.store(battery_percent, std::memory_order_relaxed);
	state->battery_charging.store(battery_charging == JNI_TRUE, std::memory_order_relaxed);
	std::lock_guard<std::mutex> lock(state->snapshot_mutex);
	state->snapshot.cpu_percent = cpu_percent;
	state->snapshot.ram_mb = ram_mb;
	state->snapshot.battery_percent = battery_percent;
	state->snapshot.battery_charging = battery_charging == JNI_TRUE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeApplyControlAction(JNIEnv *, jclass, jlong handle,
								  jint action_kind, jint value)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return JNI_FALSE;
	mao::ControlAction action;
	switch (action_kind) {
	case 0:
		action = {mao::ControlActionKind::SetManualRoot, value};
		break;
	case 1:
		action = {mao::ControlActionKind::ShiftManualRoot, value};
		break;
	case 2:
		action = {mao::ControlActionKind::ToggleMode, 0};
		break;
	case 3:
		action = {mao::ControlActionKind::ToggleAutoconnect, 0};
		break;
	default:
		return JNI_FALSE;
	}
	std::lock_guard<std::mutex> lock(state->control_mutex);
	return state->fret_control.apply(action) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeSetManualRoot(JNIEnv *, jclass, jlong handle,
									jint pitch_class)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state || pitch_class < 0 || pitch_class >= 12)
		return JNI_FALSE;
	std::lock_guard<std::mutex> lock(state->control_mutex);
	const bool root_changed = state->fret_control.set_manual_root(pitch_class);
	const bool mode_changed = state->fret_control.set_mode(mao::RootControlMode::Manual);
	return root_changed || mode_changed ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeHandleApcPad(JNIEnv *, jclass, jlong handle, jint note,
								jint velocity)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state || note < 0 || note >= 64 || velocity <= 0)
		return JNI_FALSE;
	std::lock_guard<std::mutex> lock(state->control_mutex);
	return state->fret_control.apply(mao::apc_action_for_pad(static_cast<uint8_t>(note))) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeHandleMvaveSwitch(JNIEnv *, jclass, jlong handle,
								     jint switch_index, jboolean held)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return JNI_FALSE;
	std::lock_guard<std::mutex> lock(state->control_mutex);
	return state->fret_control.apply(mao::mvave_action_for_switch(switch_index, held == JNI_TRUE)) ? JNI_TRUE :
												      JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeSetDeviceState(JNIEnv *, jclass, jlong handle, jint device,
								       jint connection_state)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state || device < 0 || device >= static_cast<int>(mao::ExternalDevice::Count) || connection_state < 0 ||
	    connection_state > static_cast<int>(mao::DeviceConnectionState::Error))
		return;
	std::lock_guard<std::mutex> lock(state->control_mutex);
	state->fret_control.set_device_state(static_cast<mao::ExternalDevice>(device),
					     static_cast<mao::DeviceConnectionState>(connection_state));
}

extern "C" JNIEXPORT jboolean JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeSetAutoconnect(JNIEnv *, jclass, jlong handle,
								       jboolean enabled)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return JNI_FALSE;
	std::lock_guard<std::mutex> lock(state->control_mutex);
	state->fret_control.set_autoconnect(enabled == JNI_TRUE);
	return state->fret_control.autoconnect() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeToggleAutoconnect(JNIEnv *, jclass, jlong handle)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return JNI_FALSE;
	std::lock_guard<std::mutex> lock(state->control_mutex);
	state->fret_control.toggle_autoconnect();
	return state->fret_control.autoconnect() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jint JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeTouchTarget(JNIEnv *, jclass, jlong handle, jint x, jint y)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return -1;
	mao::AnalysisSnapshot snapshot;
	mao::ExternalControlDisplay control;
	{
		std::lock_guard<std::mutex> lock(state->snapshot_mutex);
		snapshot = state->snapshot;
	}
	{
		std::lock_guard<std::mutex> lock(state->control_mutex);
		control = state->fret_control.display();
	}
	return analyzer_touch_target(state->renderer, snapshot, control, x, y);
}

extern "C" JNIEXPORT jlong JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeGetControlRevision(JNIEnv *, jclass, jlong handle)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return 0;
	std::lock_guard<std::mutex> lock(state->control_mutex);
	return static_cast<jlong>(state->fret_control.revision());
}

extern "C" JNIEXPORT jboolean JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeIsAutomaticRootMode(JNIEnv *, jclass, jlong handle)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return JNI_FALSE;
	std::lock_guard<std::mutex> lock(state->control_mutex);
	return state->fret_control.mode() == mao::RootControlMode::Auto ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeGetApcLedMessages(JNIEnv *env, jclass, jlong handle)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return env->NewByteArray(0);
	std::lock_guard<std::mutex> lock(state->control_mutex);
	return copy_byte_array(env, mao::build_apc_led_messages(state->fret_control.effective_root(),
								 state->fret_control.mode()));
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeGetLiteJamPacket(JNIEnv *env, jclass, jlong handle)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return env->NewByteArray(0);
	std::lock_guard<std::mutex> lock(state->control_mutex);
	return copy_byte_array(env, mao::build_litejam_major_scale_packet(state->fret_control.effective_root()));
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeGetFretZealotPacket(JNIEnv *env, jclass, jlong handle)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return env->NewByteArray(0);
	std::lock_guard<std::mutex> lock(state->control_mutex);
	return copy_byte_array(env, mao::build_fret_zealot_major_scale_packet(state->fret_control.effective_root()));
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeGetAuphyScalePixels(JNIEnv *env, jclass, jlong handle,
									      jint max_fret)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state)
		return env->NewByteArray(0);
	std::lock_guard<std::mutex> lock(state->control_mutex);
	return copy_byte_array(env, mao::build_auphy_major_scale_pixels(state->fret_control.effective_root(), max_fret));
}

extern "C" JNIEXPORT void JNICALL
Java_dev_benalu_musicanalyzer_MusicAnalyzerNative_nativeRender(JNIEnv *env, jclass, jlong handle, jobject bitmap,
							       jfloat elapsed_seconds,
							       jfloat snapshot_age_seconds)
{
	AndroidAnalyzer *state = from_handle(handle);
	if (!state || !bitmap)
		return;

	AndroidBitmapInfo info = {};
	if (AndroidBitmap_getInfo(env, bitmap, &info) != ANDROID_BITMAP_RESULT_SUCCESS)
		return;
	if (info.format != ANDROID_BITMAP_FORMAT_RGBA_8888) {
		__android_log_print(ANDROID_LOG_WARN, kLogTag, "bitmap must be RGBA_8888");
		return;
	}

	void *pixels = nullptr;
	if (AndroidBitmap_lockPixels(env, bitmap, &pixels) != ANDROID_BITMAP_RESULT_SUCCESS || !pixels)
		return;

	mao::AnalysisSnapshot snapshot;
	mao::ExternalControlDisplay external_control;
	{
		std::lock_guard<std::mutex> lock(state->snapshot_mutex);
		snapshot = state->snapshot;
	}
	{
		std::lock_guard<std::mutex> lock(state->control_mutex);
		external_control = state->fret_control.display();
	}
	state->renderer.external_control = external_control;

	mao::advance_visualizer_drum_history(&state->renderer, std::max(0.0f, elapsed_seconds));
	mao::append_visualizer_drum_hits(&state->renderer, snapshot);
	mao::render_visualizer(&state->renderer, snapshot, std::max(0.0f, snapshot_age_seconds));
	const std::size_t row_bytes = static_cast<std::size_t>(state->renderer.width) * 4;
	const std::size_t copy_h = std::min<std::size_t>(state->renderer.height, info.height);
	const std::size_t copy_w_bytes = std::min<std::size_t>(row_bytes, static_cast<std::size_t>(info.width) * 4);
	auto *dst = static_cast<uint8_t *>(pixels);
	for (std::size_t y = 0; y < copy_h; ++y) {
		std::memcpy(dst + y * info.stride, state->renderer.pixels.data() + y * row_bytes, copy_w_bytes);
	}

	AndroidBitmap_unlockPixels(env, bitmap);
}

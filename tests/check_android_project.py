#!/usr/bin/env python3
import sys as _makefile_sys
from pathlib import Path as _MakefilePath
_makefile_sys.path.insert(0, str(_MakefilePath(__file__).resolve().parents[1] / 'scripts'))
from makefile_source import read_makefile

from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def require(condition, message):
    if not condition:
        raise SystemExit(f"check_android_project: {message}")


def main():
    app_gradle = read_makefile(ROOT / "android" / "app" / "build.gradle", encoding="utf-8")
    root_gradle = read_makefile(ROOT / "android" / "build.gradle", encoding="utf-8")
    settings_gradle = read_makefile(ROOT / "android" / "settings.gradle", encoding="utf-8")
    gradle_properties = read_makefile(ROOT / "android" / "gradle.properties", encoding="utf-8")
    makefile = read_makefile(ROOT / "Makefile", encoding="utf-8")
    setup_script = read_makefile(ROOT / "scripts" / "setup_android.sh", encoding="utf-8")
    emulator_setup_script = read_makefile(ROOT / "scripts" / "setup_android_emulator.sh", encoding="utf-8")
    route_audio_script = read_makefile(ROOT / "scripts" / "route_android_emulator_audio.sh", encoding="utf-8")
    android_profile_script = read_makefile(ROOT / "scripts" / "profile_android_app.sh", encoding="utf-8")
    android_audio_status_script = read_makefile(ROOT / "scripts" / "android_audio_status.sh", encoding="utf-8")
    android_root_script = read_makefile(ROOT / "scripts" / "set_android_debug_root.sh", encoding="utf-8")
    native_cmake = read_makefile(ROOT / "android" / "app" / "src" / "main" / "cpp" / "CMakeLists.txt",
        encoding="utf-8"
    )
    bridge = read_makefile(ROOT / "android" / "app" / "src" / "main" / "cpp" / "android_bridge.cpp",
        encoding="utf-8"
    )
    activity = read_makefile(ROOT / "android" / "app" / "src" / "main" / "java" / "dev" / "benalu" / "musicanalyzer" / "MainActivity.java", encoding="utf-8")
    manifest = read_makefile(ROOT / "android" / "app" / "src" / "main" / "AndroidManifest.xml", encoding="utf-8")
    native_api = read_makefile(ROOT / "android" / "app" / "src" / "main" / "java" / "dev" / "benalu" / "musicanalyzer" /
        "MusicAnalyzerNative.java", encoding="utf-8")
    external_devices = read_makefile(ROOT / "android" / "app" / "src" / "main" / "java" / "dev" / "benalu" / "musicanalyzer" /
        "ExternalDeviceManager.java", encoding="utf-8")
    fret_zealot_sdk_controller = read_makefile(ROOT / "android" / "app" / "src" / "main" / "java" / "dev" / "benalu" / "musicanalyzer" /
        "FretZealotSdkController.java", encoding="utf-8")
    auphy_sct86pro_controller = read_makefile(ROOT / "android" / "app" / "src" / "main" / "java" / "dev" / "benalu" / "musicanalyzer" /
        "AuphySct86ProController.java", encoding="utf-8")
    fret_zealot_sdk = read_makefile(ROOT / "android" / "fz-android-sdk" / "src" / "main" / "java" / "com" / "fz" / "blelib" /
        "LEDBLELib.java", encoding="utf-8")
    fret_zealot_attributes = read_makefile(ROOT / "android" / "fz-android-sdk" / "src" / "main" / "java" / "com" / "fz" / "blelib" /
        "SampleGattAttributes.java", encoding="utf-8")
    fret_zealot_gatt = read_makefile(ROOT / "android" / "fz-android-sdk" / "src" / "main" / "java" / "com" / "fz" / "blelib" /
        "BluetoothLeService.java", encoding="utf-8")
    fret_zealot_manifest = read_makefile(ROOT / "android" / "fz-android-sdk" / "src" / "main" / "AndroidManifest.xml", encoding="utf-8")
    fret_control = read_makefile(ROOT / "src" / "fret_control.cpp", encoding="utf-8")
    external_control_docs = read_makefile(ROOT / "docs" / "external_fret_control.md", encoding="utf-8")

    require("productFlavors" in app_gradle, "Android app must define product flavors")
    require("complete" in app_gradle, "complete Android flavor missing")
    require("bassGuitar" in app_gradle, "bassGuitar Android flavor missing")
    require('namespace "dev.benalu.musicanalyzer"' in app_gradle and
            'applicationId "dev.benalu.musicanalyzer"' in app_gradle,
            "Android package namespace must use dev.benalu.musicanalyzer")
    require("bass-guitar" in app_gradle, "bass-guitar layout build config missing")
    require('resValue "string", "app_name", "HalfMusic Analyzer"' in app_gradle and
            "DrumBassGuitar Analyzer" not in app_gradle,
            "Android compact flavor must use the HalfMusic Analyzer name")
    require("MAO_LAYOUT" in app_gradle, "complete layout build config missing")
    require('ndkVersion "27.2.12479018"' in app_gradle, "Android app must pin the setup NDK version")
    require("sourceCompatibility JavaVersion.VERSION_17" in app_gradle and
            "targetCompatibility JavaVersion.VERSION_17" in app_gradle,
            "Android app must compile Java without obsolete source/target warnings")
    require("android.javaCompile.suppressSourceTargetDeprecationWarning=true" in gradle_properties,
            "Android Gradle Java source/target deprecation warning must be suppressed")
    require('include ":fz-android-sdk"' in settings_gradle and
            'id "com.android.library" version "8.7.3" apply false' in root_gradle and
            'implementation project(":fz-android-sdk")' in app_gradle,
            "Android app must compile the Fret Zealot SDK compatibility module")
    require('android:name=".BluetoothLeService"' in fret_zealot_manifest and
            'android:exported="false"' in fret_zealot_manifest,
            "Fret Zealot SDK bound service must be private and manifest-registered")

    require("setup-android:" in makefile, "Makefile setup-android target missing")
    require("setup-android-emulator:" in makefile, "Makefile setup-android-emulator target missing")
    require("android-emulator:" in makefile, "Makefile android-emulator target missing")
    require("android-emulator-stop:" in makefile, "Makefile android-emulator-stop target missing")
    require("android-stop-apps:" in makefile, "Makefile android-stop-apps target missing")
    require("android-uninstall-old-packages:" in makefile,
            "Makefile android-uninstall-old-packages target missing")
    require("dev.kyz.musicanalyzer" in makefile,
            "android-stop-apps must stop old package ids during the namespace migration")
    require("emu kill" in makefile, "Makefile must close the emulator through adb emu kill")
    require("android-profile:" in makefile and "android-profile-complete:" in makefile and
            "android-profile-bass-guitar:" in makefile and "scripts/profile_android_app.sh" in makefile,
            "Makefile android-profile target missing")
    require("ANDROID_PROFILE_PACKAGE ?= dev.benalu.musicanalyzer.bassguitar" in makefile,
            "Makefile android-profile must default to the bass-guitar package")
    require("android-audio-status:" in makefile and "scripts/android_audio_status.sh" in makefile,
            "Makefile android-audio-status target missing")
    require("android-route-desktop-audio:" in makefile, "Makefile android-route-desktop-audio target missing")
    require("android-route-desktop-audio-watch:" in makefile,
            "Makefile android-route-desktop-audio-watch target missing")
    require("android-set-root:" in makefile and "scripts/set_android_debug_root.sh" in makefile and
            "ANDROID_DEBUG_ROOT ?= $(ROOT)" in makefile,
            "Makefile debug root target missing")
    require("--watch" in makefile, "Makefile must expose persistent Android audio routing")
    require("--activity-single-top" in android_root_script and "DEBUG_MANUAL_ROOT" in android_root_script and
            "dev.benalu.musicanalyzer.MainActivity" in android_root_script and "Error type" in android_root_script and
            "G) pitch_class=7" in android_root_script and "F\\#|GB" in android_root_script,
            "Android debug root script must map named roots to the running debug app")
    require("android-install-bass-guitar:" in makefile, "Makefile android-install-bass-guitar target missing")
    require("android-run-bass-guitar:" in makefile, "Makefile android-run-bass-guitar target missing")
    require("dev.benalu.musicanalyzer.bassguitar" in makefile,
            "Makefile must launch bass-guitar Android package")
    require("android-grant-permissions:" in makefile and "pm grant" in makefile and
            "android.permission.RECORD_AUDIO" in makefile and "android.permission.BLUETOOTH_SCAN" in makefile and
            "android.permission.BLUETOOTH_CONNECT" in makefile,
            "Makefile must expose and use Android microphone/BLE permission grants")
    require("am force-stop dev.benalu.musicanalyzer.complete" in makefile and
            "am force-stop dev.benalu.musicanalyzer.bassguitar" in makefile,
            "Makefile must stop the other Android flavor before launching")
    require("install -r" in makefile and "BASS_GUITAR_APK" in makefile,
            "Makefile must install Android APKs with adb install -r")
    require("monkey -p" in makefile, "Makefile must launch Android apps through monkey")
    require("android-complete:" in makefile, "Makefile android-complete target missing")
    require("android-bass-guitar:" in makefile, "Makefile android-bass-guitar target missing")
    require("ANDROID_SDK_ROOT" in makefile, "Makefile Android SDK root missing")
    require("android-link-shared-sdk:" in makefile and "android-check-shared-sdk:" in makefile and
            "SHARED_ANDROID_SDK_ROOT" in makefile and "scripts/configure_instrument_sample_store.py" in makefile,
            "Makefile must expose guarded shared Android SDK link and verification targets")
    require("ANDROID_AVD_HOME" in makefile, "Makefile Android AVD home missing")
    require("ANDROID_GRADLE_VERSION" in makefile, "Makefile Android Gradle version missing")
    require("nativeSetManualRoot" in native_api and "nativeSetManualRoot" in bridge and
            "RootControlMode::Manual" in bridge,
            "Android native API must expose manual root control")
    require("EXTRA_DEBUG_MANUAL_ROOT" in activity and "BuildConfig.DEBUG" in activity and
            "onNewIntent(Intent intent)" in activity,
            "Android debug root intent must be debug-only and update the running activity")

    require("sdkmanager" in setup_script, "setup-android must install SDK packages with sdkmanager")
    require("android_sdk_packages_installed" in setup_script,
            "setup-android must check installed SDK packages before sdkmanager")
    require("skipping sdkmanager" in setup_script,
            "setup-android must skip sdkmanager when required packages are already installed")
    require("ndk;" in setup_script, "setup-android must install NDK")
    require("cmake;" in setup_script, "setup-android must install Android CMake")
    require("gradle-" in setup_script, "setup-android must install local Gradle")
    require("ANDROID_JDK_HOME" in setup_script, "setup-android must configure a local JDK fallback")
    require("api.adoptium.net" in setup_script, "setup-android must be able to download JDK 17")
    require("org.gradle.java.home" in setup_script, "setup-android must write Gradle Java home when needed")
    require("android/local.properties" in setup_script, "setup-android must write Android local.properties")

    require('"emulator"' in emulator_setup_script, "setup-android-emulator must install emulator package")
    require("system-images;android-" in emulator_setup_script,
            "setup-android-emulator must install an Android system image")
    require("emulator_packages_installed" in emulator_setup_script,
            "setup-android-emulator must check installed emulator packages before sdkmanager")
    require("skipping sdkmanager" in emulator_setup_script,
            "setup-android-emulator must skip sdkmanager when emulator packages are installed")
    require("avdmanager" in emulator_setup_script, "setup-android-emulator must create an AVD")
    require("ANDROID_AVD_HOME" in emulator_setup_script, "setup-android-emulator must keep AVD files local")
    require("/dev/kvm" in emulator_setup_script, "setup-android-emulator must report KVM availability")

    require("pactl get-default-sink" in route_audio_script,
            "android-route-desktop-audio must default to the current desktop sink monitor")
    require("move-source-output" in route_audio_script,
            "android-route-desktop-audio must move emulator recording streams")
    require("--watch" in route_audio_script, "android-route-desktop-audio must support persistent routing")
    require("ANDROID_ROUTE_INTERVAL" in route_audio_script,
            "android-route-desktop-audio watch interval must be configurable")
    require("Source:" in route_audio_script,
            "android-route-desktop-audio must check the current source before moving streams")
    require("ANDROID_MIC_SOURCE" in route_audio_script,
            "android-route-desktop-audio must allow explicit source override")
    require("qemu-system" in route_audio_script,
            "android-route-desktop-audio must target Android emulator recording streams")
    require("/proc/stat" in android_profile_script and "dumpsys meminfo" in android_profile_script,
            "android-profile must report app CPU and memory through adb")
    require("dumpsys audio" in android_audio_status_script and "logcat" in android_audio_status_script and
            "pactl list sink-inputs" in android_audio_status_script and
            "pactl list source-outputs" in android_audio_status_script,
            "android-audio-status must report Android and host capture routing")

    require("src/analyzer.cpp" in native_cmake, "Android native target must use shared analyzer.cpp")
    require("src/analyzer_input_mode.cpp" in native_cmake,
            "Android native target must link analyzer source-mode helpers")
    require("src/analyzer_window.cpp" in native_cmake,
            "Android native target must link the analyzer window module")
    require("src/visualizer_renderer.cpp" in native_cmake, "Android native target must use shared renderer.cpp")
    require("src/fret_control.cpp" in native_cmake, "Android native target must use shared fret control")
    require("beat_and_tempo_tracking/src/*.c" in native_cmake and
            "beat_and_tempo_tracking\"" in native_cmake,
            "Android native target must compile the pinned beat-tracker sources")
    require("android_bridge.cpp" in native_cmake, "Android native bridge missing from native target")
    require("jnigraphics" in native_cmake, "Android native target must link jnigraphics for AndroidBitmap")
    require("SDL" not in native_cmake, "Android target must not use SDL")

    require("AnalysisInputMode::FullMix" in bridge, "Android analyzer must use FullMix mode")
    require("VisualizerLayoutMode::BassGuitar" in bridge, "Android bridge must expose bass-guitar layout")
    require("render_visualizer" in bridge, "Android bridge must render through shared renderer")
    require("advance_visualizer_drum_history" in bridge, "Android bridge must advance shared drum history")

    require("AudioRecord" in activity, "Android app must capture device audio input")
    require("AudioSource.UNPROCESSED" in activity,
            "Android app must prefer unprocessed audio capture for music analysis")
    require("isProbablyEmulator" in activity and "AudioSource.DEFAULT" in activity and
            "AudioSource.MIC" in activity,
            "Android app must use emulator-friendly capture sources before UNPROCESSED on emulators")
    require("GET_DEVICES_INPUTS" in activity and "setPreferredDevice(inputChoice.device)" in activity,
            "Android app must enumerate and select input devices such as USB audio interfaces")
    require("cycleInputDevice" in activity and "KEYCODE_SPACE" in activity and
            "nativeTouchTarget" in activity and "target == 0" in activity and
            "setOnClickListener" not in activity,
            "Android app must cycle inputs only from the source-label touch target or keyboard")
    require("nativeSetSourceName" in activity and "nativeSetSourceName" in bridge,
            "Android selected input label must flow into the shared renderer")
    require("using AudioRecord source" in activity and "capture source=" in activity,
            "Android app must log capture source and capture RMS/peak in debug builds")
    require("Process.getElapsedCpuTime()" in activity, "Android app must sample app process CPU usage")
    require("readTotalCpu" not in activity and "/proc/stat" not in activity,
            "Android app must not rely on restricted /proc/stat for on-screen CPU")
    require("Debug.getPss()" in activity, "Android app must sample app RAM usage")
    require("nativeSetRuntimeMetrics" in activity and "nativeSetRuntimeMetrics" in bridge,
            "Android runtime metrics must flow into the shared renderer")
    require("BatteryManager.BATTERY_PROPERTY_CAPACITY" in activity and "readBatteryPercent()" in activity and
            "BatteryManager.BATTERY_PROPERTY_STATUS" in activity and "readBatteryCharging()" in activity and
            "battery_percent" in bridge and "battery_charging" in bridge,
            "Android battery percentage and charging state must flow into the shared renderer")
    require("postInvalidateDelayed" in activity, "Android rendering must be frame-rate bounded")
    require("420 : 540" in activity, "Android compact layout height must match the shared renderer")
    require("AudioTrack" in activity, "Android app must explicitly monitor input to an output device")
    require("GET_DEVICES_OUTPUTS" in activity, "Android app must inspect output devices before monitoring")
    require("setPreferredDevice" in activity, "Android app must route monitor audio to the chosen output")
    require("WRITE_NON_BLOCKING" in activity, "Android app must write monitor audio without blocking analysis")
    require("TYPE_BUILTIN_SPEAKER" not in activity, "Android app must not intentionally monitor through speaker")
    require("BuildConfig.MAO_LAYOUT" in activity, "Android app must select layout from flavor")
    require("setKeepScreenOn(true)" in activity, "Android app must keep the analyzer screen awake")
    require("postInvalidateOnAnimation" in activity, "Android app must repaint continuously while running")
    require("std::vector<float> local" not in bridge and "std::vector<float> samples" not in bridge,
            "Android JNI audio push must avoid per-callback temporary vectors")
    require("std::array<float, mao::kAnalysisWindow> ring" in bridge and "analysis_window" in bridge,
            "Android JNI audio buffer must use preallocated ring and analysis-window storage")
    require("decimation_factor" in bridge and "decimated_buffer.resize" in bridge,
            "Android analyzer must preallocate and use decimated analysis input")
    require("analysis_interval_seconds = 0.10f" in bridge,
            "Android analyzer must use the lower-CPU 100 ms analysis hop")
    require("kAndroidIdleAnalysisSeconds" in bridge and "should_skip_silent_analysis" in bridge,
            "Android analyzer must throttle expensive analysis during sustained silence")
    require("append_visualizer_drum_hits(&state->renderer" not in bridge.split("nativePushSamples", 1)[1].split(
        "nativeSetRuntimeMetrics", 1)[0],
            "Android audio thread must not mutate renderer state")
    require("snapshot_mutex" in bridge and "std::atomic<float>" in bridge,
            "Android renderer must copy snapshots without blocking audio analysis")
    require("nativeHandleApcPad" in bridge and "apc_action_for_pad" in bridge,
            "Android JNI must route APC pads through the shared control map")
    require("nativeHandleMvaveSwitch" in bridge and "mvave_action_for_switch" in bridge,
            "Android JNI must route M-VAVE press/hold actions through the shared control map")
    require("nativeGetLiteJamPacket" in bridge and "nativeGetFretZealotPacket" in bridge and
            "nativeGetAuphyScalePixels" in bridge and
            "nativeGetApcLedMessages" in bridge and "nativeIsAutomaticRootMode" in bridge,
            "Android JNI must expose all external-device output encoders")

    require("android.permission.BLUETOOTH_SCAN" in manifest and
            "android.permission.BLUETOOTH_CONNECT" in manifest,
            "Android manifest must request modern BLE scan/connect permissions")
    require('android:usesPermissionFlags="neverForLocation"' in manifest,
            "Android BLE scanning must declare that scan results are not used for location")
    require("android.software.midi" in manifest and "android.hardware.bluetooth_le" in manifest,
            "Android manifest must declare optional MIDI and BLE features")
    require('android:icon="@mipmap/ic_launcher"' in manifest and
            'android:roundIcon="@mipmap/ic_launcher"' in manifest,
            "Android manifest must use the generated launcher icon")
    for density in ("mdpi", "hdpi", "xhdpi", "xxhdpi", "xxxhdpi"):
        icon = ROOT / "android" / "app" / "src" / "main" / "res" / f"mipmap-{density}" / "ic_launcher.png"
        require(icon.is_file() and icon.stat().st_size > 0,
                f"Android {density} launcher icon is missing")
        bass_guitar_icon = (ROOT / "android" / "app" / "src" / "bassGuitar" / "res" /
                            f"mipmap-{density}" / "ic_launcher.png")
        require(bass_guitar_icon.is_file() and bass_guitar_icon.stat().st_size > 0,
                f"Android Bass + Guitar {density} launcher icon is missing")
    require("ExternalDeviceManager" in activity and "setOnLongClickListener" in activity and
            "nativeToggleAutoconnect" in activity,
            "Android activity must own device discovery and expose the autoconnect toggle")
    require("deviceIndexForTouchTarget(target)" in activity and
            "toggleDeviceAutoconnect(deviceIndex)" in activity and
            "nativeTouchTarget" in bridge and "nativeTouchTarget" in native_api,
            "Android device labels must expose per-device autoconnect touch targets")
    renderer = read_makefile(ROOT / "src" / "visualizer_renderer.cpp", encoding="utf-8")
    require("kDeviceDisplayOrder = {4, 0, 1, 2, 3}" in renderer and
            "kDeviceNames = {\"AU\", \"LJ\", \"FZ\", \"APC\", \"MV\"}" in renderer and
            "devices[kDeviceDisplayOrder[i]]" in renderer,
            "Android status strip must render AUPHY first while preserving its device state")
    require("DEVICE_INDEX_BY_LABEL_POSITION = {4, 0, 1, 2, 3}" in activity and
            "deviceIndexForTouchTarget(target)" in activity and
            "toggleDeviceAutoconnect(deviceIndex)" in activity,
            "Android AUPHY-first status strip must map taps back to device indices")
    require("kRootModeTouchTarget = 6" in bridge and
            "return kRootModeTouchTarget" in bridge and
            "ROOT_MODE_TOUCH_TARGET = 6" in activity and
            "nativeApplyControlAction(nativeHandle, 2, 0)" in activity,
            "Android MAN/AUTO label must toggle the shared root-control mode")
    require("BLUETOOTH_SCAN" in activity and "BLUETOOTH_CONNECT" in activity,
            "Android activity must request runtime BLE permissions")
    require("readAppCpuPercent" in activity and "Math.min(999.0f" not in activity,
            "Android app CPU must remain uncapped so multi-core usage is visible")
    require("nativeGetControlRevision" in native_api and "nativeSetDeviceState" in native_api and
            "nativeIsAutomaticRootMode" in native_api,
            "Android native API must expose synchronized external control state")

    require("Lite Jam RGB".lower() in external_devices.lower() and
            "0000ee04-0000-1000-8000-00805f9b34fb" in external_devices and
            "WRITE_TYPE_NO_RESPONSE" in external_devices,
            "Android BLE manager must discover and write LiteJam LEDs without response")
    require("FretZealotSdkController" in external_devices and
            "fretZealot.connect(result.getDevice())" in external_devices and
            "fretZealot.sendPacket" in external_devices and
            "connectBle(fretZealot" not in external_devices,
            "Android BLE manager must delegate Fret Zealot connection and output to the SDK")
    require("basic_pitch_onnx_decoder.cpp" not in native_cmake and
            "basic_pitch_onnx_runtime.cpp" not in native_cmake and
            "basic_pitch_onnx_worker.cpp" not in native_cmake and
            "basic_pitch_pcm_history.cpp" not in native_cmake,
            "Android default build must compile out the optional Basic Pitch support units")
    require("ONNX Runtime is unavailable in this Android build" in
            read_makefile(ROOT / "src" / "basic_pitch_onnx_runtime.cpp", encoding="utf-8"),
            "Android must compile the Basic Pitch runtime adapter without desktop ONNX headers")
    require("AudioDeviceCallback" in activity and
            "registerAudioDeviceCallback" in activity and
            "unregisterAudioDeviceCallback" in activity and
            "AudioRecord.ERROR_DEAD_OBJECT" in activity,
            "Android audio capture must recover from input-device route changes")
    require("state->input_buffer.resize(static_cast<std::size_t>(read_len))" not in bridge and
            "state->decimated_buffer.resize(max_decimated)" not in bridge,
            "Android JNI audio callback must not allocate when input block sizes fluctuate")
    require("lastFretZealotPacket" in external_devices and
            "pendingFretZealotPacket" in external_devices and
            "FRET_ZEALOT_AUTO_ROOT_STABLE_MILLIS" in external_devices and
            "FRET_ZEALOT_FRAME_IDLE_RETRY_MILLIS" in external_devices and
            "refreshOutputs(true)" in external_devices,
            "Fret Zealot must preserve the latest scale across reconnect and settle AUTO roots")
    require("AuphySct86ProController" in external_devices and
            "isAuphySct86ProName" in external_devices and
            "auphySct86Pro.connect(result.getDevice())" in external_devices and
            "nativeGetAuphyScalePixels" in external_devices and
            "DEVICE_AUPHY_SCT_86PRO = 4" in external_devices and
            "boolean[] deviceAutoconnect = {false, true, true, false, false}" in external_devices,
            "Android must independently discover and render the optional AUPHY SCT-86PRO")
    require("0000fff0-0000-1000-8000-00805f9b34fb" in auphy_sct86pro_controller and
            "0000fff3-0000-1000-8000-00805f9b34fb" in auphy_sct86pro_controller and
            "0000fff4-0000-1000-8000-00805f9b34fb" in auphy_sct86pro_controller and
            "COMMAND_BATCH_DATA = 0x16" in auphy_sct86pro_controller and
            "COMMAND_GROUP_MAP = 0x19" in auphy_sct86pro_controller and
            "COMMAND_BATCH_BEGIN = 0x1c" in auphy_sct86pro_controller and
            "COMMAND_BATCH_END = 0x1d" in auphy_sct86pro_controller and
            "params[0] = 0x01;" in auphy_sct86pro_controller and
            "params[1] = (byte) count;" in auphy_sct86pro_controller and
            "enqueueCommand(COMMAND_BATCH_BEGIN, new byte[] {0x01});" in
            auphy_sct86pro_controller and
            "enqueueCommand(COMMAND_BATCH_DATA, params);" in auphy_sct86pro_controller and
            "enqueueCommand(COMMAND_BATCH_END, new byte[0]);" in auphy_sct86pro_controller and
            "COMMAND_QUERY_LED_CONFIG" in auphy_sct86pro_controller and
            "value[0] & 0xff) != 0xcc" in auphy_sct86pro_controller,
            "AUPHY must render root notes through the captured one-packet sparse batch")
    require("AUPHY frame queued" in auphy_sct86pro_controller and
            "AUPHY write accepted" in auphy_sct86pro_controller and
            "AUPHY MTU callback" in auphy_sct86pro_controller and
            "AUPHY notification" in auphy_sct86pro_controller,
            "AUPHY transport must log its handshake, frames, and device responses for hardware diagnosis")
    require("PROPERTY_WRITE_NO_RESPONSE) != 0" in auphy_sct86pro_controller and
            "boolean withoutResponse = supportsWithoutResponse;" in auphy_sct86pro_controller,
            "AUPHY must match the vendor's no-response static-frame transport")
    require("AUPHY output refresh" in external_devices and
            "litPixels=" in auphy_sct86pro_controller,
            "AUPHY diagnostics must distinguish a missing root refresh from an all-black scale frame")
    require("SINGLE_NOTE_SCALE_FRAMES" not in auphy_sct86pro_controller and
            "MAX_LEDS_PER_PACKET = 59" not in auphy_sct86pro_controller,
            "AUPHY must not retain the disproven oversized or single-note renderer experiments")
    require("enqueueCommand(COMMAND_QUERY_VERSION, new byte[0]);" in auphy_sct86pro_controller and
            "enqueueCommand(COMMAND_QUERY_LED_CONFIG, new byte[0]);" in auphy_sct86pro_controller and
            "enqueueCommand(COMMAND_GROUP_MAP, new byte[0]);" not in auphy_sct86pro_controller and
            "listener.onReady();" in auphy_sct86pro_controller,
            "AUPHY startup must not enter the legacy firmware's persistent blank group channel")
    require("private byte[] completeFrame(byte[] litPixels)" not in auphy_sct86pro_controller and
            "byte[] pixels = selectedPixels;" in auphy_sct86pro_controller,
            "AUPHY must use the vendor's selected-cell group frame rather than an invalid full-board batch")
    require("FRET_ZEALOT_AUTO_ROOT_STABLE_MILLIS = 1250" in external_devices and
            "nativeIsAutomaticRootMode" in external_devices and
            "sendStableFretZealotPacket" in external_devices and
            "fretZealotAutoReconciliationScheduled" in external_devices and
            "handler.removeCallbacks(sendStableFretZealotPacket);" in external_devices and
            "fretZealot.isScaleFrameInFlight()" in external_devices and
            "FRET_ZEALOT_FRAME_IDLE_RETRY_MILLIS" in external_devices and
            "retryFretZealotAutoReconciliation();" in external_devices and
            "handler.removeCallbacks(sendStableFretZealotPacket);" in external_devices and
            "Once a complete frame is visible" in external_devices,
            "Android AUTO root replacements must remain stabilized")
    require("if (fretZealot.needsInitialScaleReset())" in external_devices and
            "fretZealot.prepareForAutomaticScale()" in external_devices and
            "transient startup root" in external_devices and
            "fretZealot.sendPacket(packet, true);" in external_devices,
            "Android must debounce AUTO startup without delaying manual Fret Zealot scales")
    require("if (!force && Arrays.equals(packet, lastFretZealotPacket)) {\n            // A device-state revision" in external_devices and
            "cancelling it leaves a first-generation board showing only the" in external_devices,
            "An unchanged Fret Zealot packet must not cancel its scheduled AUTO reconciliation")
    require("fretZealotAutoInitialScalePending" in external_devices and
            "if (fretZealotAutoInitialScalePending) {\n            // Preserve the first connection timer" in external_devices and
            "fretZealotAutoInitialScalePending = false;" in external_devices,
            "Android must send an initial AUTO scale despite continuing root revisions")
    require("LEDBLELib.getInstance" in fret_zealot_sdk_controller and
            "sendCommandBufferClear" in fret_zealot_sdk_controller and
            "sdk.set_all" in fret_zealot_sdk_controller and
            "sdk.set(" in fret_zealot_sdk_controller and
            "sendCommandFlush" in fret_zealot_sdk_controller,
            "Fret Zealot output must use the official SDK command API")
    require("boolean isScaleFrameInFlight()" in fret_zealot_sdk_controller and
            "return activeScaleFrame != null;" in fret_zealot_sdk_controller,
            "Fret Zealot AUTO updates must wait for an active legacy frame to finish")
    require("LOWEST_SDK_INTENSITY = 3" in fret_zealot_sdk_controller and
            "LOWEST_CHANNEL_MAX = 3" in fret_zealot_sdk_controller and
            "byte red = dimChannel(packet[offset + 1] & 0x0f)" in fret_zealot_sdk_controller and
            "byte green = dimChannel((packet[offset + 2] >>> 4) & 0x0f)" in fret_zealot_sdk_controller and
            "byte blue = dimChannel(packet[offset + 2] & 0x0f)" in fret_zealot_sdk_controller,
            "Fret Zealot output must preserve scale hues at low LED intensity")
    require("red,\n                green,\n                blue,\n                LOWEST_SDK_INTENSITY" in fret_zealot_sdk_controller,
            "Fret Zealot adapter must compensate for the vendor SDK's swapped RGB arguments")
    require("6e400002-b5a3-f393-e0a9-e50e24dcca9e" in fret_zealot_attributes and
            "fb1e4002-54ae-4a28-9f74-dfccb248601d" in fret_zealot_attributes and
            "SampleGattAttributes.LED_2_CH" in fret_zealot_sdk and
            "SampleGattAttributes.LED_CH" in fret_zealot_sdk,
            "Fret Zealot SDK module must support both Fret Zealot LED generations")
    require("if (SampleGattAttributes.LED_2_CH.equals(uuid))" in fret_zealot_sdk and
            "FRET_ZEALOT_2_COMMAND_BYTES = 500" in fret_zealot_sdk and
            "service.maxWritePayloadBytes()" in fret_zealot_sdk and
            "SampleGattAttributes.LED_CH.equals(uuid)" in fret_zealot_sdk,
            "Fret Zealot SDK must use the legacy LED endpoint with Fret Zealot 2 batches")
    require("REQUESTED_MTU = 517" in fret_zealot_gatt and
            "gatt.requestMtu(REQUESTED_MTU)" in fret_zealot_gatt and
            "onMtuChanged" in fret_zealot_gatt,
            "Fret Zealot 2 must negotiate the official app's MTU before service discovery")
    require("BluetoothGatt.CONNECTION_PRIORITY_HIGH" in fret_zealot_gatt and
            "gatt.requestConnectionPriority" in fret_zealot_gatt,
            "Fret Zealot's callback-paced legacy writes must request a high-priority BLE link")
    require("writeCharacteristic(ledCharacteristic, chunk)" in fret_zealot_sdk and
            "WRITE_TYPE_DEFAULT" in fret_zealot_gatt and
            "writeInFlight = true" in fret_zealot_sdk,
            "Fret Zealot frame deltas must wait for transport acknowledgement before committing")
    require("LEGACY_CHUNK_SETTLE_MILLIS = 20L" in fret_zealot_sdk and
            "writeChunkBytes <= LEGACY_CHUNK_BYTES" in fret_zealot_sdk and
            "mainHandler.postDelayed(sendNextChunkTask, settleMillis)" in fret_zealot_sdk,
            "First-generation Fret Zealot packets must be paced for its LED processor")
    require("LEGACY_BATCH_SETTLE_MILLIS = 750L" in fret_zealot_sdk_controller and
            "finishScaleFrameBatch(completed, batchId)" in fret_zealot_sdk_controller and
            "batchId != activeScaleFrameBatchId" in fret_zealot_sdk_controller and
            "activeScaleFrame != completed" in fret_zealot_sdk_controller and
            "LEGACY_FRAME_SETTLE_MILLIS = 300L" in fret_zealot_sdk_controller,
            "Fret Zealot must not commit a root frame before its LEDs settle")
    require("enableNotifications" in fret_zealot_gatt and
            "CLIENT_CHARACTERISTIC_CONFIG" in fret_zealot_attributes and
            "ledNotificationCharacteristic" in fret_zealot_sdk,
            "Fret Zealot LED notifications must be enabled before commands are sent")
    require("readFirmwareRevision" in fret_zealot_sdk,
            "Fret Zealot SDK must retain device-information support")
    require("command == 0x04" in fret_zealot_sdk_controller and
            "needsInitialScaleReset" in fret_zealot_sdk_controller and
            "if (containsScaleResetMarker && needsInitialScaleReset)" in fret_zealot_sdk_controller,
            "Fret Zealot scale packets must reset the board only after a new connection")
    require("ScaleFrame" in fret_zealot_sdk_controller and
            "boolean prepareForAutomaticScale()" in fret_zealot_sdk_controller and
            "startScaleFrame(new ScaleFrame(), true, true);" in fret_zealot_sdk_controller and
            "flushNextScaleFrameBatch" in fret_zealot_sdk_controller and
            "LEGACY_SCALE_COMMANDS_PER_FLUSH = 12" in fret_zealot_sdk_controller and
            "STRING_COUNT" in fret_zealot_sdk_controller and
            "FRET_COUNT" in fret_zealot_sdk_controller and
            "queuedScaleFrameRequiresReconciliation" in fret_zealot_sdk_controller and
            "activeScaleFrameReconcilesWholeBoard" in fret_zealot_sdk_controller and
            "activeScaleFrameClearsNonTargets" in fret_zealot_sdk_controller,
            "Fret Zealot AUTO root changes must use capped target and stale-clear phases")
    require("sdk.set_all((byte) 0, (byte) 0, (byte) 0" in fret_zealot_sdk_controller,
            "Fret Zealot must use the vendor full-board black reset command once per session")
    require("fretZealotPixelForStandardTuningString" in fret_zealot_sdk_controller and
            "return (byte) (5 - lowToHighString);" in fret_zealot_sdk_controller,
            "Fret Zealot output must map analyzer E-A-D-G-B-E strings to hardware order")
    require("target.red[string][fret] = red" in fret_zealot_sdk_controller and
            "target.green[string][fret] = green" in fret_zealot_sdk_controller and
            "target.blue[string][fret] = blue" in fret_zealot_sdk_controller,
            "Fret Zealot output must preserve the shared RGB scale palette")
    require("queuedScaleFrame" in fret_zealot_sdk_controller and
            "if (activeScaleFrame != null)" in fret_zealot_sdk_controller and
            "startScaleFrame(queued, false, reconcileWholeBoard)" in fret_zealot_sdk_controller,
            "Fret Zealot root changes must coalesce safely while BLE writes are active")
    require("activeScaleFramePhase == 0" in fret_zealot_sdk_controller and
            "boolean needsTarget" in fret_zealot_sdk_controller and
            "boolean needsClear" in fret_zealot_sdk_controller,
            "Fret Zealot must light new notes before turning obsolete notes off")
    require("sdk.set_all((byte) 0, (byte) 0, (byte) 0" in fret_zealot_sdk_controller and
            "commands < LEGACY_SCALE_COMMANDS_PER_FLUSH" in fret_zealot_sdk_controller and
            "sdk.sendCommandFlush(() -> onScaleFrameFlushed(target, batchId))" in fret_zealot_sdk_controller and
            "scheduleScaleFrameBatchFallback(target, batchId)" in fret_zealot_sdk_controller,
            "Fret Zealot target and stale-clear phases must wait for transport and LED settlement")
    require("Fret Zealot LED service ready; sending current scale" in fret_zealot_sdk_controller and
            "listener.onReady();" in fret_zealot_sdk_controller,
            "Fret Zealot must render the current scale directly after its session is ready")
    require("strand, red, green, blue, pixel" in fret_zealot_sdk and
            "((green & 0x0f) << 4) | (blue & 0x0f)" in fret_zealot_sdk,
            "Fret Zealot SDK adaptation must preserve the official R/B/G API and wire ordering")
    require("03b80e5a-ede8-4b33-a751-6ce34ec4c700" in external_devices and
            "7772e5db-3868-4112-a1a9-f2669d106bf3" in external_devices and
            "connectGatt" in external_devices and "writeDescriptor" in external_devices and
            "onCharacteristicChanged" in external_devices and
            "openOutputPort" in external_devices and "openInputPort" in external_devices,
            "Android device manager must support direct BLE MIDI, controller input, and APC LED output")
    require("getBondedDevices" in external_devices and "openBondedMvaveIfAvailable" in external_devices,
            "Android MIDI manager must reopen an already bonded M-VAVE controller")
    require("boolean[] deviceAutoconnect = {false, true, true, false, false}" in external_devices and
            "toggleDeviceAutoconnect" in external_devices and "shouldAutoconnectDevice" in external_devices and
            "allEnabledBleDevicesConnected" in external_devices,
            "Android must default to Fret Zealot/APC-only autoconnect and toggle each device independently")
    require("MVAVE_HOLD_MILLIS" in external_devices and "mvaveRelease" in external_devices and
            "controller >= 32 && controller <= 35" in external_devices and
            "controller % 4" in external_devices and "mvaveProgramToSwitch" in external_devices and
            "displayedSuffix" in external_devices and "M-VAVE MIDI" in external_devices and
            "M-VAVE BLE raw" in external_devices,
            "M-VAVE handling must capture arbitrary MIDI values, program banks, and hardware diagnostics")
    require("kMajorColors" in fret_control and "kFretZealotMajorColors" in fret_control and
            "build_litejam_major_scale_packet" in fret_control and
            "build_fret_zealot_major_scale_packet" in fret_control and
            "build_auphy_major_scale_pixels" in fret_control and "build_apc_led_messages" in fret_control,
            "shared fret control must contain rainbow scale and APC output encoders")
    require("CubeSuite" in external_control_docs and "Note On" in external_control_docs and
            "Long-press" in external_control_docs,
            "external control documentation must cover M-VAVE setup and autoconnect UI")

    print("check_android_project: ok")


if __name__ == "__main__":
    main()

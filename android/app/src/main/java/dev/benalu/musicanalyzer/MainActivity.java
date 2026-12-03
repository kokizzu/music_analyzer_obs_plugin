package dev.benalu.musicanalyzer;

import android.Manifest;
import android.app.Activity;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.RectF;
import android.media.AudioAttributes;
import android.media.AudioDeviceCallback;
import android.media.AudioDeviceInfo;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioRecord;
import android.media.AudioTrack;
import android.media.MediaRecorder;
import android.os.BatteryManager;
import android.os.Build;
import android.os.Bundle;
import android.os.Debug;
import android.os.Process;
import android.os.SystemClock;
import android.util.Log;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import java.util.ArrayList;
import java.util.List;

public final class MainActivity extends Activity {
    private static final String TAG = "MusicAnalyzer";
    private static final int REQUEST_PERMISSIONS = 10;
    private static final int SAMPLE_RATE = 48000;
    private static final long METRICS_INTERVAL_NANOS = 1_000_000_000L;
    private static final long ACTIVE_FRAME_DELAY_MS = 50;
    private static final long IDLE_FRAME_DELAY_MS = 250;
    private static final long CAPTURE_LOG_INTERVAL_NANOS = 1_000_000_000L;
    private static final long AUDIO_ROUTE_RESTART_DEBOUNCE_NANOS = 250_000_000L;
    private static final long AUDIO_RESTART_DELAY_MS = 250L;
    private static final String EXTRA_DEBUG_MANUAL_ROOT =
            "dev.benalu.musicanalyzer.DEBUG_MANUAL_ROOT";
    private static final String EXTRA_DEBUG_AUPHY_COMMAND =
            "dev.benalu.musicanalyzer.DEBUG_AUPHY_COMMAND";

    private AnalyzerView analyzerView;
    private ExternalDeviceManager externalDevices;
    private volatile boolean running;
    private Thread audioThread;
    private long nativeHandle;
    private long lastAnalysisNanos;
    private long lastMetricsNanos;
    private long lastCaptureLogNanos;
    private long lastProcessCpuMillis;
    private final Object inputLock = new Object();
    private final ArrayList<InputChoice> inputChoices = new ArrayList<>();
    private int inputChoiceIndex;
    private int selectedInputDeviceId = Integer.MIN_VALUE;
    private int preferredInputDeviceId = Integer.MIN_VALUE;
    private String preferredInputDeviceLabel = "";
    private volatile String selectedInputLabel = "ANDROID";
    private volatile boolean audioRouteChangeRequested;
    private volatile long audioRouteRequestNanos;
    private volatile boolean destroyed;
    private boolean audioDeviceCallbackRegistered;
    private final AudioDeviceCallback audioDeviceCallback = new AudioDeviceCallback() {
        @Override
        public void onAudioDevicesAdded(AudioDeviceInfo[] addedDevices) {
            if (containsInputDevice(addedDevices)) {
                requestAudioRouteRestart();
            }
        }

        @Override
        public void onAudioDevicesRemoved(AudioDeviceInfo[] removedDevices) {
            if (containsInputDevice(removedDevices)) {
                requestAudioRouteRestart();
            }
        }
    };

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        boolean bassGuitar = "bass-guitar".equals(BuildConfig.MAO_LAYOUT);
        int width = bassGuitar ? 960 : 960;
        int height = bassGuitar ? 420 : 540;
        nativeHandle = MusicAnalyzerNative.nativeCreate(SAMPLE_RATE, width, height, bassGuitar);
        lastAnalysisNanos = System.nanoTime();
        lastMetricsNanos = lastAnalysisNanos;
        lastProcessCpuMillis = Process.getElapsedCpuTime();
        refreshInputDevices(true);
        registerAudioDeviceCallback();
        analyzerView = new AnalyzerView(this, width, height);
        analyzerView.setKeepScreenOn(true);
        analyzerView.setFocusable(true);
        analyzerView.setFocusableInTouchMode(true);
        analyzerView.setOnLongClickListener(v -> {
            if (nativeHandle == 0 || externalDevices == null) {
                return false;
            }
            boolean enabled = MusicAnalyzerNative.nativeToggleAutoconnect(nativeHandle);
            externalDevices.setAutoconnect(enabled);
            analyzerView.invalidate();
            return true;
        });
        setContentView(analyzerView);
        analyzerView.requestFocus();

        externalDevices = new ExternalDeviceManager(this, nativeHandle, () -> analyzerView.invalidate());
        externalDevices.start();
        applyDebugManualRootIntent(getIntent());
        applyDebugAuphyCommandIntent(getIntent());

        if (hasPermission(Manifest.permission.RECORD_AUDIO)) {
            startAudio();
        }
        requestMissingPermissions();
    }

    @Override
    protected void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        setIntent(intent);
        applyDebugManualRootIntent(intent);
        applyDebugAuphyCommandIntent(intent);
    }

    private void applyDebugManualRootIntent(Intent intent) {
        if (!BuildConfig.DEBUG || nativeHandle == 0 || intent == null
                || !intent.hasExtra(EXTRA_DEBUG_MANUAL_ROOT)) {
            return;
        }
        int pitchClass = intent.getIntExtra(EXTRA_DEBUG_MANUAL_ROOT, -1);
        if (pitchClass < 0 || pitchClass >= 12) {
            Log.w(TAG, "Ignoring invalid debug manual root " + pitchClass);
            return;
        }
        if (MusicAnalyzerNative.nativeSetManualRoot(nativeHandle, pitchClass)) {
            if (externalDevices != null) {
                externalDevices.onAnalyzerChanged();
            }
            if (analyzerView != null) {
                analyzerView.invalidate();
            }
        }
    }

    private void applyDebugAuphyCommandIntent(Intent intent) {
        if (!BuildConfig.DEBUG || intent == null || externalDevices == null
                || !intent.hasExtra(EXTRA_DEBUG_AUPHY_COMMAND)) {
            return;
        }
        String specification = intent.getStringExtra(EXTRA_DEBUG_AUPHY_COMMAND);
        // An Activity recreation must not replay a hardware command.
        intent.removeExtra(EXTRA_DEBUG_AUPHY_COMMAND);
        if (!externalDevices.sendAuphyDebugCommand(specification)) {
            Log.w(TAG, "AUPHY debug command was not accepted; see MusicAnalyzerAUPHY log");
        }
    }

    @Override
    public boolean onKeyDown(int keyCode, KeyEvent event) {
        if (keyCode == KeyEvent.KEYCODE_SPACE && event.getRepeatCount() == 0) {
            cycleInputDevice();
            return true;
        }
        return super.onKeyDown(keyCode, event);
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (requestCode == REQUEST_PERMISSIONS) {
            if (hasPermission(Manifest.permission.RECORD_AUDIO)) {
                startAudio();
            }
            if (externalDevices != null) {
                externalDevices.onPermissionsChanged();
            }
        }
    }

    private boolean hasPermission(String permission) {
        return checkSelfPermission(permission) == PackageManager.PERMISSION_GRANTED;
    }

    private void requestMissingPermissions() {
        List<String> missing = new ArrayList<>();
        if (!hasPermission(Manifest.permission.RECORD_AUDIO)) {
            missing.add(Manifest.permission.RECORD_AUDIO);
        }
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            if (!hasPermission(Manifest.permission.BLUETOOTH_SCAN)) {
                missing.add(Manifest.permission.BLUETOOTH_SCAN);
            }
            if (!hasPermission(Manifest.permission.BLUETOOTH_CONNECT)) {
                missing.add(Manifest.permission.BLUETOOTH_CONNECT);
            }
        } else {
            if (!hasPermission(Manifest.permission.ACCESS_COARSE_LOCATION)) {
                missing.add(Manifest.permission.ACCESS_COARSE_LOCATION);
            }
            if (!hasPermission(Manifest.permission.ACCESS_FINE_LOCATION)) {
                missing.add(Manifest.permission.ACCESS_FINE_LOCATION);
            }
        }
        if (!missing.isEmpty()) {
            requestPermissions(missing.toArray(new String[0]), REQUEST_PERMISSIONS);
        }
    }

    @Override
    protected void onPause() {
        stopAudio();
        super.onPause();
    }

    @Override
    protected void onResume() {
        super.onResume();
        if (!destroyed && nativeHandle != 0 && hasPermission(Manifest.permission.RECORD_AUDIO)) {
            startAudio();
        }
    }

    @Override
    protected void onDestroy() {
        destroyed = true;
        audioRouteChangeRequested = false;
        audioRouteRequestNanos = 0L;
        unregisterAudioDeviceCallback();
        stopAudio();
        if (externalDevices != null) {
            externalDevices.close();
            externalDevices = null;
        }
        if (nativeHandle != 0) {
            MusicAnalyzerNative.nativeDestroy(nativeHandle);
            nativeHandle = 0;
        }
        super.onDestroy();
    }

    private void startAudio() {
        if (running || destroyed) {
            return;
        }
        running = true;
        audioThread = new Thread(this::captureAudio, "MusicAnalyzerAudio");
        audioThread.start();
    }

    private void stopAudio() {
        running = false;
        if (audioThread != null) {
            try {
                audioThread.join(800);
            } catch (InterruptedException ignored) {
                Thread.currentThread().interrupt();
            }
            audioThread = null;
        }
    }

    private static boolean containsInputDevice(AudioDeviceInfo[] devices) {
        if (devices == null) {
            return false;
        }
        for (AudioDeviceInfo device : devices) {
            if (device != null && device.isSource()) {
                return true;
            }
        }
        return false;
    }

    private void requestAudioRouteRestart() {
        if (destroyed) {
            return;
        }
        long now = System.nanoTime();
        long previous = audioRouteRequestNanos;
        if (audioRouteChangeRequested || now - previous < AUDIO_ROUTE_RESTART_DEBOUNCE_NANOS) {
            return;
        }
        audioRouteRequestNanos = now;
        audioRouteChangeRequested = true;
    }

    private void registerAudioDeviceCallback() {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.M) {
            return;
        }
        AudioManager audioManager = getSystemService(AudioManager.class);
        if (audioManager != null && !audioDeviceCallbackRegistered) {
            audioManager.registerAudioDeviceCallback(audioDeviceCallback, null);
            audioDeviceCallbackRegistered = true;
        }
    }

    private void unregisterAudioDeviceCallback() {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.M || !audioDeviceCallbackRegistered) {
            return;
        }
        AudioManager audioManager = getSystemService(AudioManager.class);
        if (audioManager != null) {
            audioManager.unregisterAudioDeviceCallback(audioDeviceCallback);
        }
        audioDeviceCallbackRegistered = false;
    }

    private static float clampPercent(float value) {
        if (!Float.isFinite(value)) {
            return -1.0f;
        }
        return Math.max(0.0f, Math.min(100.0f, value));
    }

    private float readAppRamMb() {
        long pssKb = Debug.getPss();
        if (pssKb < 0) {
            return -1.0f;
        }
        return (float) pssKb / 1024.0f;
    }

    private float readBatteryPercent() {
        BatteryManager batteryManager = getSystemService(BatteryManager.class);
        if (batteryManager == null) {
            return -1.0f;
        }
        int batteryPercent = batteryManager.getIntProperty(BatteryManager.BATTERY_PROPERTY_CAPACITY);
        if (batteryPercent < 0 || batteryPercent > 100) {
            return -1.0f;
        }
        return (float) batteryPercent;
    }

    private boolean readBatteryCharging() {
        BatteryManager batteryManager = getSystemService(BatteryManager.class);
        return batteryManager != null
                && batteryManager.getIntProperty(BatteryManager.BATTERY_PROPERTY_STATUS)
                == BatteryManager.BATTERY_STATUS_CHARGING;
    }

    private float readAppCpuPercent(long nowNanos) {
        long cpuMillis = Process.getElapsedCpuTime();
        long elapsedNanos = nowNanos - lastMetricsNanos;
        long cpuDeltaMillis = cpuMillis - lastProcessCpuMillis;
        lastProcessCpuMillis = cpuMillis;
        if (elapsedNanos <= 0 || cpuDeltaMillis < 0) {
            return -1.0f;
        }

        float elapsedMillis = (float) elapsedNanos / 1_000_000.0f;
        if (elapsedMillis <= 0.0f) {
            return -1.0f;
        }
        return Math.max(0.0f, (cpuDeltaMillis * 100.0f) / elapsedMillis);
    }

    private void updateRuntimeMetrics(long nowNanos) {
        if (nativeHandle == 0 || nowNanos - lastMetricsNanos < METRICS_INTERVAL_NANOS) {
            return;
        }
        float cpuPercent = readAppCpuPercent(nowNanos);
        lastMetricsNanos = nowNanos;
        MusicAnalyzerNative.nativeSetRuntimeMetrics(
                nativeHandle,
                cpuPercent,
                readAppRamMb(),
                readBatteryPercent(),
                readBatteryCharging());
    }

    private static boolean isProbablyEmulator() {
        String fingerprint = Build.FINGERPRINT == null ? "" : Build.FINGERPRINT;
        String model = Build.MODEL == null ? "" : Build.MODEL;
        String product = Build.PRODUCT == null ? "" : Build.PRODUCT;
        String hardware = Build.HARDWARE == null ? "" : Build.HARDWARE;
        return fingerprint.contains("generic")
                || fingerprint.contains("emulator")
                || model.contains("sdk")
                || model.contains("Emulator")
                || product.contains("sdk")
                || hardware.contains("goldfish")
                || hardware.contains("ranchu");
    }

    private static int[] captureSources() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.N) {
            if (isProbablyEmulator()) {
                return new int[] {
                    MediaRecorder.AudioSource.DEFAULT,
                    MediaRecorder.AudioSource.MIC,
                    MediaRecorder.AudioSource.UNPROCESSED
                };
            }
            return new int[] {
                MediaRecorder.AudioSource.UNPROCESSED,
                MediaRecorder.AudioSource.DEFAULT,
                MediaRecorder.AudioSource.MIC
            };
        }
        return new int[] {
            MediaRecorder.AudioSource.DEFAULT,
            MediaRecorder.AudioSource.MIC
        };
    }

    private static boolean isUsbInput(InputChoice inputChoice) {
        if (inputChoice == null || inputChoice.device == null) {
            return false;
        }
        int type = inputChoice.device.getType();
        return type == AudioDeviceInfo.TYPE_USB_DEVICE || type == AudioDeviceInfo.TYPE_USB_HEADSET;
    }

    private static int[] captureSources(InputChoice inputChoice) {
        if (isUsbInput(inputChoice)) {
            return new int[] {
                MediaRecorder.AudioSource.DEFAULT,
                MediaRecorder.AudioSource.UNPROCESSED,
                MediaRecorder.AudioSource.MIC
            };
        }
        return captureSources();
    }

    private static final class InputChoice {
        final AudioDeviceInfo device;
        final int deviceId;
        final String label;

        InputChoice(AudioDeviceInfo device, int deviceId, String label) {
            this.device = device;
            this.deviceId = deviceId;
            this.label = label;
        }
    }

    private static final class RecorderSelection {
        final AudioRecord recorder;
        final int source;
        final boolean floatEncoding;

        RecorderSelection(AudioRecord recorder, int source, boolean floatEncoding) {
            this.recorder = recorder;
            this.source = source;
            this.floatEncoding = floatEncoding;
        }
    }

    private static String inputTypeLabel(int type) {
        switch (type) {
            case AudioDeviceInfo.TYPE_USB_DEVICE:
                return "USB";
            case AudioDeviceInfo.TYPE_USB_HEADSET:
                return "USB HEADSET";
            case AudioDeviceInfo.TYPE_WIRED_HEADSET:
                return "WIRED HEADSET";
            case AudioDeviceInfo.TYPE_BUILTIN_MIC:
                return "BUILT-IN MIC";
            case AudioDeviceInfo.TYPE_LINE_ANALOG:
                return "LINE IN";
            case AudioDeviceInfo.TYPE_BLUETOOTH_SCO:
                return "BT SCO";
            default:
                return "INPUT";
        }
    }

    private static String inputDeviceLabel(AudioDeviceInfo device) {
        if (device == null) {
            return "ANDROID DEFAULT";
        }
        CharSequence productName = device.getProductName();
        String name = productName == null ? "" : productName.toString().trim();
        String prefix = inputTypeLabel(device.getType());
        if (name.isEmpty() || name.equals(prefix)) {
            return prefix;
        }
        return prefix + " " + name;
    }

    private ArrayList<InputChoice> discoverInputChoices() {
        ArrayList<InputChoice> choices = new ArrayList<>();
        choices.add(new InputChoice(null, Integer.MIN_VALUE, "ANDROID DEFAULT"));

        AudioManager audioManager = getSystemService(AudioManager.class);
        if (audioManager == null) {
            return choices;
        }

        for (AudioDeviceInfo device : audioManager.getDevices(AudioManager.GET_DEVICES_INPUTS)) {
            if (device == null || !device.isSource()) {
                continue;
            }
            choices.add(new InputChoice(device, device.getId(), inputDeviceLabel(device)));
        }
        return choices;
    }

    private static String numberedSourceLabel(int index, int count, String label) {
        if (count <= 1) {
            return label;
        }
        return (index + 1) + "/" + count + " " + label;
    }

    private void updateSelectedInputLabelLocked() {
        if (inputChoices.isEmpty()) {
            inputChoices.add(new InputChoice(null, Integer.MIN_VALUE, "ANDROID DEFAULT"));
        }
        inputChoiceIndex = Math.max(0, Math.min(inputChoiceIndex, inputChoices.size() - 1));
        InputChoice choice = inputChoices.get(inputChoiceIndex);
        selectedInputDeviceId = choice.deviceId;
        selectedInputLabel = numberedSourceLabel(inputChoiceIndex, inputChoices.size(), choice.label);
    }

    private void updateNativeSourceName() {
        if (nativeHandle != 0) {
            MusicAnalyzerNative.nativeSetSourceName(nativeHandle, selectedInputLabel);
        }
    }

    private void refreshInputDevices(boolean keepCurrentDevice) {
        ArrayList<InputChoice> discovered = discoverInputChoices();
        synchronized (inputLock) {
            int nextIndex = 0;
            int targetDeviceId = keepCurrentDevice ? preferredInputDeviceId : selectedInputDeviceId;
            if (targetDeviceId != Integer.MIN_VALUE) {
                for (int i = 0; i < discovered.size(); ++i) {
                    if (discovered.get(i).deviceId == targetDeviceId) {
                        nextIndex = i;
                        break;
                    }
                }
                if (nextIndex == 0 && !discovered.isEmpty() && discovered.get(0).deviceId != targetDeviceId
                        && keepCurrentDevice && !preferredInputDeviceLabel.isEmpty()) {
                    for (int i = 0; i < discovered.size(); ++i) {
                        if (discovered.get(i).label.equals(preferredInputDeviceLabel)) {
                            nextIndex = i;
                            break;
                        }
                    }
                }
            } else if (inputChoiceIndex < discovered.size()) {
                nextIndex = inputChoiceIndex;
            }
            inputChoices.clear();
            inputChoices.addAll(discovered);
            inputChoiceIndex = nextIndex;
            updateSelectedInputLabelLocked();
        }
        updateNativeSourceName();
    }

    private InputChoice selectedInputChoice() {
        synchronized (inputLock) {
            if (inputChoices.isEmpty()) {
                inputChoices.add(new InputChoice(null, Integer.MIN_VALUE, "ANDROID DEFAULT"));
                updateSelectedInputLabelLocked();
            }
            return inputChoices.get(inputChoiceIndex);
        }
    }

    private void cycleInputDevice() {
        refreshInputDevices(false);
        synchronized (inputLock) {
            if (inputChoices.size() <= 1) {
                return;
            }
            inputChoiceIndex = (inputChoiceIndex + 1) % inputChoices.size();
            updateSelectedInputLabelLocked();
            InputChoice selected = inputChoices.get(inputChoiceIndex);
            preferredInputDeviceId = selected.deviceId;
            preferredInputDeviceLabel = selected.device == null ? "" : selected.label;
        }
        updateNativeSourceName();
        if (checkSelfPermission(Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED) {
            stopAudio();
            startAudio();
        }
    }

    private RecorderSelection createAudioRecord(int bufferFrames, InputChoice inputChoice) {
        for (int source : captureSources(inputChoice)) {
            for (int encoding : new int[] {
                    AudioFormat.ENCODING_PCM_FLOAT,
                    AudioFormat.ENCODING_PCM_16BIT
            }) {
                int bytesPerSample = encoding == AudioFormat.ENCODING_PCM_FLOAT ? 4 : 2;
                int minBuffer = AudioRecord.getMinBufferSize(
                        SAMPLE_RATE,
                        AudioFormat.CHANNEL_IN_MONO,
                        encoding);
                if (minBuffer <= 0) {
                    continue;
                }
                int bufferBytes = Math.max(minBuffer, bufferFrames * bytesPerSample);
                try {
                    AudioRecord recorder = new AudioRecord(
                            source,
                            SAMPLE_RATE,
                            AudioFormat.CHANNEL_IN_MONO,
                            encoding,
                            bufferBytes);
                    if (recorder.getState() == AudioRecord.STATE_INITIALIZED) {
                        if (inputChoice.device != null && !recorder.setPreferredDevice(inputChoice.device)) {
                            recorder.release();
                            continue;
                        }
                        if (BuildConfig.DEBUG) {
                            String encodingName = encoding == AudioFormat.ENCODING_PCM_FLOAT ? "PCM_FLOAT" : "PCM16";
                            Log.i(TAG, "using AudioRecord source " + source + " encoding=" + encodingName
                                    + " input=" + selectedInputLabel);
                        }
                        return new RecorderSelection(recorder, source,
                                encoding == AudioFormat.ENCODING_PCM_FLOAT);
                    }
                    recorder.release();
                } catch (IllegalArgumentException | UnsupportedOperationException | SecurityException ignored) {
                }
            }
        }
        return null;
    }

    private AudioDeviceInfo chooseMonitorOutputDevice() {
        AudioManager audioManager = getSystemService(AudioManager.class);
        if (audioManager == null) {
            return null;
        }

        AudioDeviceInfo fallback = null;
        for (AudioDeviceInfo device : audioManager.getDevices(AudioManager.GET_DEVICES_OUTPUTS)) {
            switch (device.getType()) {
                case AudioDeviceInfo.TYPE_USB_DEVICE:
                case AudioDeviceInfo.TYPE_USB_HEADSET:
                case AudioDeviceInfo.TYPE_WIRED_HEADPHONES:
                case AudioDeviceInfo.TYPE_WIRED_HEADSET:
                case AudioDeviceInfo.TYPE_LINE_ANALOG:
                    return device;
                case AudioDeviceInfo.TYPE_BLUETOOTH_A2DP:
                case AudioDeviceInfo.TYPE_BLUETOOTH_SCO:
                case AudioDeviceInfo.TYPE_HDMI:
                    if (fallback == null) {
                        fallback = device;
                    }
                    break;
                default:
                    break;
            }
        }
        return fallback;
    }

    private AudioTrack createMonitorTrack(int bufferFrames) {
        AudioDeviceInfo outputDevice = chooseMonitorOutputDevice();
        if (outputDevice == null) {
            return null;
        }

        int minBuffer = AudioTrack.getMinBufferSize(
                SAMPLE_RATE,
                AudioFormat.CHANNEL_OUT_MONO,
                AudioFormat.ENCODING_PCM_FLOAT);
        if (minBuffer <= 0) {
            return null;
        }

        try {
            AudioFormat format = new AudioFormat.Builder()
                    .setSampleRate(SAMPLE_RATE)
                    .setChannelMask(AudioFormat.CHANNEL_OUT_MONO)
                    .setEncoding(AudioFormat.ENCODING_PCM_FLOAT)
                    .build();
            AudioAttributes attributes = new AudioAttributes.Builder()
                    .setUsage(AudioAttributes.USAGE_MEDIA)
                    .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
                    .build();
            AudioTrack track = new AudioTrack.Builder()
                    .setAudioAttributes(attributes)
                    .setAudioFormat(format)
                    .setBufferSizeInBytes(Math.max(minBuffer, bufferFrames * 4 * 2))
                    .setTransferMode(AudioTrack.MODE_STREAM)
                    .build();
            if (!track.setPreferredDevice(outputDevice)) {
                track.release();
                return null;
            }
            track.play();
            return track;
        } catch (RuntimeException ignored) {
            return null;
        }
    }

    private void logCaptureLevel(float[] samples, int count, int source) {
        if (!BuildConfig.DEBUG || count <= 0) {
            return;
        }

        double squareSum = 0.0;
        float peak = 0.0f;
        for (int i = 0; i < count; ++i) {
            float sample = samples[i];
            squareSum += (double) sample * (double) sample;
            peak = Math.max(peak, Math.abs(sample));
        }

        long now = System.nanoTime();
        if (now - lastCaptureLogNanos < CAPTURE_LOG_INTERVAL_NANOS) {
            return;
        }
        lastCaptureLogNanos = now;
        float rms = (float) Math.sqrt(squareSum / (double) count);
        Log.i(TAG, "capture source=" + source + " frames=" + count + " rms=" + rms + " peak=" + peak);
    }

    private boolean runAudioCaptureSession(int bufferFrames, float[] samples, short[] pcmSamples) {
        AudioRecord recorder = null;
        int recorderSource = MediaRecorder.AudioSource.DEFAULT;
        AudioTrack monitor = null;
        boolean restartAudio = false;
        try {
            InputChoice inputChoice = selectedInputChoice();
            RecorderSelection selection = createAudioRecord(bufferFrames, inputChoice);
            if (selection == null) {
                Log.w(TAG, "AudioRecord is unavailable; retrying the selected input");
                audioRouteChangeRequested = true;
                return true;
            }
            recorder = selection.recorder;
            recorderSource = selection.source;
            monitor = createMonitorTrack(bufferFrames);
            try {
                recorder.startRecording();
            } catch (RuntimeException error) {
                Log.w(TAG, "AudioRecord could not start; retrying the input route", error);
                restartAudio = true;
            }

            if (!restartAudio) {
                while (running && !audioRouteChangeRequested) {
                    int count;
                    try {
                        if (selection.floatEncoding) {
                            count = recorder.read(samples, 0, samples.length, AudioRecord.READ_BLOCKING);
                        } else {
                            count = recorder.read(pcmSamples, 0, pcmSamples.length, AudioRecord.READ_BLOCKING);
                            if (count > 0) {
                                for (int i = 0; i < count; ++i) {
                                    samples[i] = pcmSamples[i] / 32768.0f;
                                }
                            }
                        }
                    } catch (RuntimeException error) {
                        Log.w(TAG, "AudioRecord read failed; retrying the input route", error);
                        restartAudio = true;
                        break;
                    }
                    if (count == AudioRecord.ERROR_DEAD_OBJECT || count < 0) {
                        Log.w(TAG, "AudioRecord returned error " + count + "; retrying the input route");
                        audioRouteChangeRequested = true;
                        restartAudio = true;
                        break;
                    }
                    if (count > 0 && nativeHandle != 0) {
                        logCaptureLevel(samples, count, recorderSource);
                        boolean changed = MusicAnalyzerNative.nativePushSamples(nativeHandle, samples, count);
                        if (changed) {
                            lastAnalysisNanos = System.nanoTime();
                            if (externalDevices != null) {
                                externalDevices.onAnalyzerChanged();
                            }
                            analyzerView.postInvalidateOnAnimation();
                        }
                    }
                    if (count > 0 && monitor != null) {
                        try {
                            int written = monitor.write(samples, 0, count, AudioTrack.WRITE_NON_BLOCKING);
                            if (written < 0) {
                                Log.w(TAG, "AudioTrack monitor returned error " + written + "; continuing without passthrough");
                                try {
                                    monitor.stop();
                                } catch (IllegalStateException ignored) {
                                }
                                monitor.release();
                                monitor = null;
                            }
                        } catch (RuntimeException error) {
                            Log.w(TAG, "AudioTrack monitor stopped; continuing capture", error);
                            try {
                                monitor.stop();
                            } catch (IllegalStateException ignored) {
                            }
                            monitor.release();
                            monitor = null;
                        }
                    }
                }
                restartAudio = running && (restartAudio || audioRouteChangeRequested);
            }
        } catch (SecurityException error) {
            Log.e(TAG, "AudioRecord permission was lost", error);
            running = false;
        } catch (RuntimeException error) {
            Log.w(TAG, "Audio capture session failed; retrying the input route", error);
            restartAudio = true;
        } finally {
            if (monitor != null) {
                try {
                    monitor.stop();
                } catch (IllegalStateException ignored) {
                }
                monitor.release();
            }
            if (recorder != null) {
                try {
                    recorder.stop();
                } catch (IllegalStateException ignored) {
                }
                recorder.release();
            }
        }
        return restartAudio && running && !destroyed;
    }

    private void captureAudio() {
        Process.setThreadPriority(Process.THREAD_PRIORITY_AUDIO);
        while (running && !destroyed) {
            int bufferFrames = Math.max(1024, SAMPLE_RATE / 10);
            float[] samples = new float[bufferFrames];
            short[] pcmSamples = new short[bufferFrames];
            boolean restartAudio = runAudioCaptureSession(bufferFrames, samples, pcmSamples);
            if (!restartAudio) {
                break;
            }
            if (audioRouteChangeRequested) {
                audioRouteChangeRequested = false;
                runOnUiThread(() -> {
                    if (!destroyed) {
                        refreshInputDevices(true);
                        updateNativeSourceName();
                    }
                });
            }
            SystemClock.sleep(AUDIO_RESTART_DELAY_MS);
        }
    }

    private final class AnalyzerView extends View {
        // The native renderer presents AUPHY first, while ExternalDeviceManager
        // keeps its long-standing AUPHY state at index 4.
        private static final int[] DEVICE_INDEX_BY_LABEL_POSITION = {4, 0, 1, 2, 3};
        private static final int ROOT_MODE_TOUCH_TARGET = 6;
        private final Bitmap bitmap;
        private final Paint paint = new Paint(Paint.FILTER_BITMAP_FLAG);
        private final RectF destination = new RectF();
        private long lastDrawNanos = System.nanoTime();
        private int pressedTouchTarget = -1;

        AnalyzerView(Activity activity, int width, int height) {
            super(activity);
            bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
            setBackgroundColor(Color.BLACK);
        }

        private int touchTarget(float viewX, float viewY) {
            if (nativeHandle == 0 || destination.width() <= 0.0f || destination.height() <= 0.0f
                    || !destination.contains(viewX, viewY)) {
                return -1;
            }
            int bitmapX = Math.round((viewX - destination.left) * bitmap.getWidth() / destination.width());
            int bitmapY = Math.round((viewY - destination.top) * bitmap.getHeight() / destination.height());
            int target = MusicAnalyzerNative.nativeTouchTarget(nativeHandle, bitmapX, bitmapY);
            if (BuildConfig.DEBUG) {
                Log.d(TAG, "Touch view=" + viewX + "," + viewY + " bitmap=" + bitmapX + "," + bitmapY
                        + " target=" + target);
            }
            return target;
        }

        private int deviceIndexForTouchTarget(int target) {
            int labelPosition = target - 1;
            if (labelPosition < 0 || labelPosition >= DEVICE_INDEX_BY_LABEL_POSITION.length) {
                return -1;
            }
            return DEVICE_INDEX_BY_LABEL_POSITION[labelPosition];
        }

        @Override
        public boolean onTouchEvent(MotionEvent event) {
            int action = event.getActionMasked();
            if (action == MotionEvent.ACTION_DOWN) {
                pressedTouchTarget = touchTarget(event.getX(), event.getY());
                if (pressedTouchTarget >= 0) {
                    return true;
                }
            } else if (pressedTouchTarget >= 0) {
                if (action == MotionEvent.ACTION_UP) {
                    int releasedTarget = touchTarget(event.getX(), event.getY());
                    int target = pressedTouchTarget;
                    pressedTouchTarget = -1;
                    if (releasedTarget == target) {
                        if (target == 0) {
                            cycleInputDevice();
                        } else if (target == ROOT_MODE_TOUCH_TARGET) {
                            boolean modeChanged = MusicAnalyzerNative.nativeApplyControlAction(nativeHandle, 2, 0);
                            if (modeChanged && externalDevices != null) {
                                externalDevices.onAnalyzerChanged();
                            }
                        } else if (externalDevices != null) {
                            int deviceIndex = deviceIndexForTouchTarget(target);
                            if (deviceIndex >= 0) {
                                externalDevices.toggleDeviceAutoconnect(deviceIndex);
                            }
                        }
                        invalidate();
                    }
                } else if (action == MotionEvent.ACTION_CANCEL) {
                    pressedTouchTarget = -1;
                }
                return true;
            }
            return super.onTouchEvent(event);
        }

        @Override
        protected void onDraw(Canvas canvas) {
            long now = System.nanoTime();
            float elapsed = Math.max(0.0f, (now - lastDrawNanos) / 1_000_000_000.0f);
            float age = Math.max(0.0f, (now - lastAnalysisNanos) / 1_000_000_000.0f);
            lastDrawNanos = now;
            updateRuntimeMetrics(now);
            if (nativeHandle != 0) {
                MusicAnalyzerNative.nativeRender(nativeHandle, bitmap, elapsed, age);
            }

            float viewW = getWidth();
            float viewH = getHeight();
            float scale = Math.min(viewW / bitmap.getWidth(), viewH / bitmap.getHeight());
            float drawW = bitmap.getWidth() * scale;
            float drawH = bitmap.getHeight() * scale;
            float left = (viewW - drawW) * 0.5f;
            float top = (viewH - drawH) * 0.5f;
            canvas.drawColor(Color.BLACK);
            destination.set(left, top, left + drawW, top + drawH);
            canvas.drawBitmap(bitmap, null, destination, paint);
            if (running) {
                postInvalidateDelayed(age < 1.5f ? ACTIVE_FRAME_DELAY_MS : IDLE_FRAME_DELAY_MS);
            }
        }
    }
}

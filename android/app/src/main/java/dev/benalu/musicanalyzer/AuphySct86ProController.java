package dev.benalu.musicanalyzer;

import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothGatt;
import android.bluetooth.BluetoothGattCallback;
import android.bluetooth.BluetoothGattCharacteristic;
import android.bluetooth.BluetoothGattDescriptor;
import android.bluetooth.BluetoothGattService;
import android.bluetooth.BluetoothProfile;
import android.content.Context;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import java.io.Closeable;
import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.util.UUID;

/**
 * Native Android implementation of the public FretSpark SCT-86PRO transport.
 *
 * It deliberately follows the SDK's runtime path: FFF0/FFF3 writes, FFF4
 * notifications, 247-byte MTU, the 0xBC/0x55 frame envelope, configuration
 * queries, and learning-LED batches. OTA and classroom features are not part
 * of the analyzer output path.
 */
@SuppressWarnings("deprecation")
final class AuphySct86ProController implements Closeable {
    private static final String TAG = "MusicAnalyzerAUPHY";
    private static final UUID SERVICE = UUID.fromString("0000fff0-0000-1000-8000-00805f9b34fb");
    private static final UUID WRITE = UUID.fromString("0000fff3-0000-1000-8000-00805f9b34fb");
    private static final UUID NOTIFY = UUID.fromString("0000fff4-0000-1000-8000-00805f9b34fb");
    private static final UUID CLIENT_CHARACTERISTIC_CONFIG =
            UUID.fromString("00002902-0000-1000-8000-00805f9b34fb");
    private static final int REQUESTED_MTU = 247;
    private static final int DEFAULT_LED_COUNT = 90;
    // Captured from the official AUPHY GT app: the direct 0x22 renderer shows
    // only its last six pixels. The batch-data renderer commits up to eighteen
    // index/RGB entries per transaction packet.
    private static final long WRITE_WITHOUT_RESPONSE_DELAY_MILLIS = 12;
    // Measured in the official AUPHY app's successful legacy sparse-batch
    // capture: begin->data was about 212 ms and data->end about 513 ms.
    private static final long BATCH_BEGIN_SETTLE_MILLIS = 220;
    private static final long BATCH_DATA_SETTLE_MILLIS = 520;

    // FretSpark application-to-firmware commands.
    private static final int COMMAND_POWER = 0x01;
    private static final int COMMAND_LIGHTING_CONFIGURATION = 0x05;
    private static final int COMMAND_QUERY_VERSION = 0x1e;
    private static final int COMMAND_QUERY_LED_CONFIG = 0x1f;
    private static final int COMMAND_BATCH_DATA = 0x16;
    private static final int COMMAND_GROUP_MAP = 0x19;
    private static final int COMMAND_BATCH_BEGIN = 0x1c;
    private static final int COMMAND_BATCH_END = 0x1d;
    private static final int MAX_DEBUG_PARAMETER_BYTES = 240;
    private static final Set<Integer> DEBUG_COMMANDS = Collections.unmodifiableSet(new HashSet<>(Arrays.asList(
            0x01, 0x02, 0x03, 0x04, 0x05, 0x06,
            0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1c, 0x1d, 0x1e, 0x1f,
            0x22, 0x27, 0x28)));

    interface Listener {
        void onConnecting();
        void onReady();
        void onLedCountChanged();
        void onDisconnected();
        void onError();
    }

    private final Context context;
    private final Listener listener;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private final ArrayDeque<byte[]> writeQueue = new ArrayDeque<>();

    private BluetoothGatt gatt;
    private BluetoothGattCharacteristic writeCharacteristic;
    private BluetoothGattCharacteristic notifyCharacteristic;
    private boolean active;
    private boolean ready;
    private boolean closing;
    private boolean discovering;
    private boolean writing;
    private boolean writeWithoutResponse;
    private int ledCount = DEFAULT_LED_COUNT;
    private final ArrayDeque<DebugCommand> pendingDebugCommands = new ArrayDeque<>();

    AuphySct86ProController(Context context, Listener listener) {
        this.context = context.getApplicationContext();
        this.listener = listener;
    }

    boolean isActive() {
        return active;
    }

    boolean isReady() {
        return ready;
    }

    int maxFret() {
        return Math.max(0, Math.min(41, ledCount / 6 - 1));
    }

    void connect(BluetoothDevice device) {
        if (active || device == null) {
            return;
        }
        Log.d(TAG, "AUPHY connect requested");
        active = true;
        ready = false;
        closing = false;
        discovering = false;
        ledCount = DEFAULT_LED_COUNT;
        listener.onConnecting();
        try {
            gatt = device.connectGatt(context, false, callback, BluetoothDevice.TRANSPORT_LE);
            if (gatt == null) {
                fail();
            }
        } catch (SecurityException exception) {
            Log.w(TAG, "Unable to connect SCT-86PRO", exception);
            fail();
        }
    }

    /** Sends the verified vendor learning-LED scale sequence. */
    void sendScalePixels(byte[] rawPixels) {
        if (!ready || rawPixels == null || rawPixels.length == 0 || rawPixels.length % 4 != 0) {
            Log.w(TAG, "AUPHY frame ignored: ready=" + ready + " rawBytes="
                    + (rawPixels == null ? 0 : rawPixels.length));
            return;
        }
        byte[] selectedPixels = filterPixels(rawPixels);
        if (selectedPixels.length == 0) {
            Log.w(TAG, "AUPHY frame has no usable LEDs after filtering");
            return;
        }
        byte[] pixels = selectedPixels;
        int count = pixels.length / 4;
        int litPixels = 0;
        int firstIndex = -1;
        int lastIndex = -1;
        for (int offset = 0; offset < pixels.length; offset += 4) {
            if ((pixels[offset + 1] | pixels[offset + 2] | pixels[offset + 3]) == 0) {
                continue;
            }
            ++litPixels;
            int index = pixels[offset] & 0xff;
            if (firstIndex < 0) {
                firstIndex = index;
            }
            lastIndex = index;
        }
        Log.d(TAG, "AUPHY frame queued: rawPixels=" + (rawPixels.length / 4)
                + " usablePixels=" + count + " litPixels=" + litPixels
                + " indexes=" + firstIndex + ".." + lastIndex + " ledCount=" + ledCount);
        // This SCT-86PRO firmware accepts the sparse static batch used by its
        // official app, but not the newer SDK group-map/group-color channel.
        byte[] params = new byte[2 + pixels.length];
        params[0] = 0x01;
        params[1] = (byte) count;
        System.arraycopy(pixels, 0, params, 2, pixels.length);
        enqueueCommand(COMMAND_BATCH_BEGIN, new byte[] {0x01});
        enqueueCommand(COMMAND_BATCH_DATA, params);
        enqueueCommand(COMMAND_BATCH_END, new byte[0]);
    }

    /** Queues one atomic debug-only transaction in CMDHEX[:PARAMHEX][,...] form. */
    boolean sendDebugCommand(String specification) {
        if (!BuildConfig.DEBUG) {
            return rejectDebugCommand("bridge is disabled in release builds");
        }
        if (specification == null) {
            return rejectDebugCommand("missing command; expected CMDHEX[:PARAMHEX], for example 1e");
        }
        String[] commandSpecifications = specification.split(",", -1);
        ArrayList<DebugCommand> commands = new ArrayList<>();
        for (String commandSpecification : commandSpecifications) {
            DebugCommand command = parseDebugCommand(commandSpecification.trim());
            if (command == null) {
                return false;
            }
            commands.add(command);
        }
        if (commands.isEmpty()) {
            return rejectDebugCommand("transaction has no commands");
        }
        if (!ready) {
            pendingDebugCommands.clear();
            pendingDebugCommands.addAll(commands);
            for (DebugCommand command : commands) {
                byte[] frame = buildCommandFrame(command.command, command.parameters);
                Log.i(TAG, "AUPHY debug frame pending until ready: " + toHex(frame));
            }
            Log.i(TAG, "AUPHY debug transaction pending until ready: commands=" + commands.size());
            return true;
        }
        return enqueueDebugTransaction(commands);
    }

    private DebugCommand parseDebugCommand(String value) {
        int separator = value.indexOf(':');
        if (separator != value.lastIndexOf(':')) {
            rejectDebugCommand("too many ':' separators in '" + value + "'");
            return null;
        }
        String commandHex = separator < 0 ? value : value.substring(0, separator);
        String parameterHex = separator < 0 ? "" : value.substring(separator + 1);
        if (commandHex.length() != 2 || !isHex(commandHex)) {
            rejectDebugCommand("command must be exactly two hex digits, got '" + commandHex + "'");
            return null;
        }
        if ((parameterHex.length() & 1) != 0) {
            rejectDebugCommand("parameter hex must contain complete bytes, got "
                    + parameterHex.length() + " digits");
            return null;
        }
        if (!isHex(parameterHex)) {
            rejectDebugCommand("parameters contain a non-hex character: '" + parameterHex + "'");
            return null;
        }
        int command = Integer.parseInt(commandHex, 16);
        if (!DEBUG_COMMANDS.contains(command)) {
            rejectDebugCommand("command 0x" + commandHex + " is not in the safe LED/query allowlist");
            return null;
        }
        byte[] parameters = parseHex(parameterHex);
        if (parameters.length > MAX_DEBUG_PARAMETER_BYTES) {
            rejectDebugCommand("parameters are " + parameters.length + " bytes; maximum is "
                    + MAX_DEBUG_PARAMETER_BYTES + " for MTU 247");
            return null;
        }
        return new DebugCommand(command, parameters);
    }

    private boolean enqueueDebugTransaction(List<DebugCommand> commands) {
        if (!ready || gatt == null || writeCharacteristic == null) {
            return rejectDebugCommand("BLE transport is not ready");
        }
        for (DebugCommand command : commands) {
            byte[] frame = enqueueCommand(command.command, command.parameters);
            if (frame == null) {
                return rejectDebugCommand("BLE transport stopped while queueing transaction");
            }
            Log.i(TAG, "AUPHY debug frame queued: " + toHex(frame));
        }
        Log.i(TAG, "AUPHY debug transaction queued: commands=" + commands.size());
        return true;
    }

    void cancelPendingDebugCommand() {
        pendingDebugCommands.clear();
    }

    @Override
    public void close() {
        closing = true;
        active = false;
        ready = false;
        discovering = false;
        writeQueue.clear();
        cancelPendingDebugCommand();
        writing = false;
        BluetoothGatt closingGatt = gatt;
        gatt = null;
        writeCharacteristic = null;
        notifyCharacteristic = null;
        if (closingGatt != null) {
            try {
                closingGatt.disconnect();
                closingGatt.close();
            } catch (SecurityException exception) {
                Log.w(TAG, "Unable to close SCT-86PRO", exception);
            }
        }
        closing = false;
    }

    private byte[] filterPixels(byte[] rawPixels) {
        byte[] result = new byte[rawPixels.length];
        int output = 0;
        boolean[] seen = new boolean[Math.min(256, Math.max(1, ledCount))];
        for (int offset = 0; offset < rawPixels.length; offset += 4) {
            int index = rawPixels[offset] & 0xff;
            if (index >= ledCount || index >= seen.length || seen[index]) {
                continue;
            }
            seen[index] = true;
            System.arraycopy(rawPixels, offset, result, output, 4);
            output += 4;
        }
        return Arrays.copyOf(result, output);
    }

    private void discoverServices() {
        if (gatt == null || discovering) {
            return;
        }
        discovering = true;
        try {
            boolean accepted = gatt.discoverServices();
            Log.d(TAG, "AUPHY service discovery accepted=" + accepted);
            if (!accepted) {
                fail();
            }
        } catch (SecurityException exception) {
            Log.w(TAG, "Unable to discover SCT-86PRO services", exception);
            fail();
        }
    }

    private void configureCharacteristics(BluetoothGatt connectedGatt) {
        BluetoothGattService service = connectedGatt.getService(SERVICE);
        BluetoothGattCharacteristic write = service == null ? null : service.getCharacteristic(WRITE);
        BluetoothGattCharacteristic notify = service == null ? null : service.getCharacteristic(NOTIFY);
        if (write == null || notify == null) {
            Log.w(TAG, "SCT-86PRO is missing FFF0/FFF3/FFF4");
            fail();
            return;
        }
        Log.d(TAG, "AUPHY characteristics: writeProperties=0x"
                + Integer.toHexString(write.getProperties()) + " notifyProperties=0x"
                + Integer.toHexString(notify.getProperties()));
        BluetoothGattDescriptor descriptor = notify.getDescriptor(CLIENT_CHARACTERISTIC_CONFIG);
        if (descriptor == null) {
            Log.w(TAG, "SCT-86PRO FFF4 has no CCCD");
            fail();
            return;
        }
        try {
            if (!connectedGatt.setCharacteristicNotification(notify, true)) {
                fail();
                return;
            }
            boolean accepted;
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                accepted = connectedGatt.writeDescriptor(descriptor, BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE)
                        == android.bluetooth.BluetoothStatusCodes.SUCCESS;
            } else {
                descriptor.setValue(BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE);
                accepted = connectedGatt.writeDescriptor(descriptor);
            }
            if (!accepted) {
                fail();
                return;
            }
            Log.d(TAG, "AUPHY notifications enabled; waiting for descriptor callback");
            writeCharacteristic = write;
            notifyCharacteristic = notify;
        } catch (SecurityException exception) {
            Log.w(TAG, "Unable to subscribe SCT-86PRO notifications", exception);
            fail();
        }
    }

    private void becameReady() {
        if (!active || ready || writeCharacteristic == null || notifyCharacteristic == null) {
            return;
        }
        ready = true;
        Log.d(TAG, "AUPHY ready: queueing official setup and current scale");
        // This is the vendor application's setup sequence captured from an
        // SCT-86PRO: enable output, then apply its six-byte LED configuration.
        enqueueCommand(COMMAND_POWER, new byte[] {0x01});
        enqueueCommand(COMMAND_LIGHTING_CONFIGURATION,
                new byte[] {0x03, (byte) 0xe8, 0x00, 0x00, 0x00, 0x00});
        // The official app queries before its first 0x22 learning frame. On
        // this firmware, clearing or rendering before those responses leaves
        // the otherwise acknowledged RGB frame blank.
        enqueueCommand(COMMAND_QUERY_VERSION, new byte[0]);
        enqueueCommand(COMMAND_QUERY_LED_CONFIG, new byte[0]);
        // Do not send an empty group map here. The working AUPHY capture does
        // not include it, and this legacy SCT-86PRO firmware remains in a
        // blank group-render channel after receiving one.
        if (!pendingDebugCommands.isEmpty()) {
            ArrayList<DebugCommand> commands = new ArrayList<>(pendingDebugCommands);
            pendingDebugCommands.clear();
            enqueueDebugTransaction(commands);
        }
        listener.onReady();
    }

    private byte[] enqueueCommand(int command, byte[] params) {
        if (gatt == null || writeCharacteristic == null || params == null || params.length > 250) {
            Log.w(TAG, "AUPHY command dropped: cmd=0x" + Integer.toHexString(command)
                    + " gatt=" + (gatt != null) + " write=" + (writeCharacteristic != null)
                    + " params=" + (params == null ? -1 : params.length));
            return null;
        }
        byte[] frame = buildCommandFrame(command, params);
        writeQueue.add(frame);
        Log.d(TAG, "AUPHY command queued: cmd=0x" + Integer.toHexString(command)
                + " bytes=" + frame.length + " waiting=" + writeQueue.size());
        writeNext();
        return frame;
    }

    private static byte[] buildCommandFrame(int command, byte[] params) {
        byte[] frame = new byte[params.length + 4];
        frame[0] = (byte) 0xbc;
        frame[1] = (byte) command;
        frame[2] = (byte) params.length;
        System.arraycopy(params, 0, frame, 3, params.length);
        frame[frame.length - 1] = 0x55;
        return frame;
    }

    private static boolean isHex(String value) {
        for (int index = 0; index < value.length(); ++index) {
            if (Character.digit(value.charAt(index), 16) < 0) {
                return false;
            }
        }
        return true;
    }

    private static byte[] parseHex(String value) {
        byte[] result = new byte[value.length() / 2];
        for (int index = 0; index < result.length; ++index) {
            int offset = index * 2;
            result[index] = (byte) Integer.parseInt(value.substring(offset, offset + 2), 16);
        }
        return result;
    }

    private static String toHex(byte[] value) {
        char[] digits = "0123456789abcdef".toCharArray();
        char[] result = new char[value.length * 2];
        for (int index = 0; index < value.length; ++index) {
            int unsigned = value[index] & 0xff;
            result[index * 2] = digits[unsigned >>> 4];
            result[index * 2 + 1] = digits[unsigned & 0x0f];
        }
        return new String(result);
    }

    private static boolean rejectDebugCommand(String reason) {
        Log.w(TAG, "AUPHY debug command rejected: " + reason);
        return false;
    }

    private static final class DebugCommand {
        final int command;
        final byte[] parameters;

        DebugCommand(int command, byte[] parameters) {
            this.command = command;
            this.parameters = Arrays.copyOf(parameters, parameters.length);
        }
    }

    private void writeNext() {
        if (writing || gatt == null || writeCharacteristic == null) {
            return;
        }
        byte[] frame = writeQueue.pollFirst();
        if (frame == null) {
            return;
        }
        int properties = writeCharacteristic.getProperties();
        boolean supportsWithResponse = (properties & BluetoothGattCharacteristic.PROPERTY_WRITE) != 0;
        boolean supportsWithoutResponse =
                (properties & BluetoothGattCharacteristic.PROPERTY_WRITE_NO_RESPONSE) != 0;
        // The SCT-86PRO advertises both modes, but its companion application
        // sends every captured learning-LED frame without response. The board
        // treats the fast burst as one rendered update; callback-paced writes
        // leave only the final six-cell fragment visible.
        boolean withoutResponse = supportsWithoutResponse;
        if (!supportsWithResponse && !supportsWithoutResponse) {
            Log.w(TAG, "AUPHY write characteristic has no supported write mode");
            fail();
            return;
        }
        int writeType = withoutResponse
                ? BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE
                : BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT;
        boolean accepted;
        try {
            writing = true;
            writeWithoutResponse = withoutResponse;
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                accepted = gatt.writeCharacteristic(writeCharacteristic, frame, writeType)
                        == android.bluetooth.BluetoothStatusCodes.SUCCESS;
            } else {
                writeCharacteristic.setWriteType(writeType);
                writeCharacteristic.setValue(frame);
                accepted = gatt.writeCharacteristic(writeCharacteristic);
            }
        } catch (SecurityException exception) {
            Log.w(TAG, "AUPHY write rejected by Android security: cmd=0x"
                    + Integer.toHexString(frame[1] & 0xff), exception);
            accepted = false;
        }
        Log.d(TAG, "AUPHY write accepted: cmd=0x" + Integer.toHexString(frame[1] & 0xff)
                + " bytes=" + frame.length + " mode="
                + (withoutResponse ? "without-response" : "with-response")
                + " accepted=" + accepted);
        if (!accepted) {
            writing = false;
            fail();
            return;
        }
        if (withoutResponse) {
            handler.postDelayed(() -> {
                writing = false;
                writeNext();
            }, writeDelayMillis(frame[1] & 0xff));
        }
    }

    private static long writeDelayMillis(int command) {
        if (command == COMMAND_BATCH_BEGIN) {
            return BATCH_BEGIN_SETTLE_MILLIS;
        }
        if (command == COMMAND_BATCH_DATA) {
            return BATCH_DATA_SETTLE_MILLIS;
        }
        return WRITE_WITHOUT_RESPONSE_DELAY_MILLIS;
    }

    private void handleNotify(byte[] value) {
        if (value == null || value.length < 4 || (value[0] & 0xff) != 0xcc
                || (value[value.length - 1] & 0xff) != 0xaa) {
            Log.w(TAG, "AUPHY notification ignored: bytes=" + (value == null ? 0 : value.length));
            return;
        }
        int command = value[1] & 0xff;
        int length = value[2] & 0xff;
        if (value.length != length + 4) {
            Log.w(TAG, "AUPHY notification has invalid length: cmd=0x" + Integer.toHexString(command)
                    + " declared=" + length + " actual=" + value.length);
            return;
        }
        Log.d(TAG, "AUPHY notification: cmd=0x" + Integer.toHexString(command)
                + " payload=" + length);
        if (command == COMMAND_QUERY_LED_CONFIG && length >= 2) {
            int receivedLedCount = ((value[3] & 0xff) << 8) | (value[4] & 0xff);
            if (receivedLedCount >= 6 && receivedLedCount <= 255 && receivedLedCount != ledCount) {
                ledCount = receivedLedCount;
                listener.onLedCountChanged();
            }
        }
    }

    private void disconnected() {
        boolean notify = active && !closing;
        active = false;
        ready = false;
        discovering = false;
        writing = false;
        writeQueue.clear();
        BluetoothGatt disconnectedGatt = gatt;
        gatt = null;
        writeCharacteristic = null;
        notifyCharacteristic = null;
        if (disconnectedGatt != null) {
            try {
                disconnectedGatt.close();
            } catch (SecurityException ignored) {
            }
        }
        if (notify) {
            listener.onDisconnected();
        }
    }

    private void fail() {
        boolean notify = active && !closing;
        close();
        if (notify) {
            listener.onError();
        }
    }

    private final BluetoothGattCallback callback = new BluetoothGattCallback() {
        @Override
        public void onConnectionStateChange(BluetoothGatt callbackGatt, int status, int newState) {
            handler.post(() -> {
                if (callbackGatt != gatt) {
                    try {
                        callbackGatt.close();
                    } catch (SecurityException ignored) {
                    }
                    return;
                }
                if (status == BluetoothGatt.GATT_SUCCESS && newState == BluetoothProfile.STATE_CONNECTED) {
                    Log.d(TAG, "AUPHY connected; requesting MTU " + REQUESTED_MTU);
                    listener.onConnecting();
                    try {
                        if (!callbackGatt.requestMtu(REQUESTED_MTU)) {
                            discoverServices();
                        }
                    } catch (SecurityException exception) {
                        discoverServices();
                    }
                } else if (newState == BluetoothProfile.STATE_DISCONNECTED) {
                    Log.w(TAG, "AUPHY disconnected: status=" + status);
                    disconnected();
                } else if (status != BluetoothGatt.GATT_SUCCESS) {
                    Log.w(TAG, "AUPHY connection failed: status=" + status + " state=" + newState);
                    fail();
                }
            });
        }

        @Override
        public void onMtuChanged(BluetoothGatt callbackGatt, int mtu, int status) {
            handler.post(() -> {
                if (callbackGatt == gatt) {
                    Log.d(TAG, "AUPHY MTU callback: mtu=" + mtu + " status=" + status);
                    discoverServices();
                }
            });
        }

        @Override
        public void onServicesDiscovered(BluetoothGatt callbackGatt, int status) {
            handler.post(() -> {
                if (callbackGatt != gatt) return;
                Log.d(TAG, "AUPHY services discovered: status=" + status);
                if (status == BluetoothGatt.GATT_SUCCESS) {
                    configureCharacteristics(callbackGatt);
                } else {
                    fail();
                }
            });
        }

        @Override
        public void onDescriptorWrite(BluetoothGatt callbackGatt, BluetoothGattDescriptor descriptor, int status) {
            handler.post(() -> {
                if (callbackGatt == gatt && NOTIFY.equals(descriptor.getCharacteristic().getUuid())) {
                    Log.d(TAG, "AUPHY notification descriptor: status=" + status);
                    if (status == BluetoothGatt.GATT_SUCCESS) {
                        becameReady();
                    } else {
                        fail();
                    }
                }
            });
        }

        @Override
        public void onCharacteristicWrite(BluetoothGatt callbackGatt, BluetoothGattCharacteristic characteristic,
                                          int status) {
            handler.post(() -> {
                if (callbackGatt != gatt || writeWithoutResponse) return;
                Log.d(TAG, "AUPHY write callback: status=" + status);
                writing = false;
                if (status == BluetoothGatt.GATT_SUCCESS) {
                    writeNext();
                } else {
                    fail();
                }
            });
        }

        @Override
        public void onCharacteristicChanged(BluetoothGatt callbackGatt, BluetoothGattCharacteristic characteristic,
                                            byte[] value) {
            if (callbackGatt == gatt && NOTIFY.equals(characteristic.getUuid()) && value != null) {
                byte[] packet = Arrays.copyOf(value, value.length);
                handler.post(() -> handleNotify(packet));
            }
        }

        @Override
        public void onCharacteristicChanged(BluetoothGatt callbackGatt, BluetoothGattCharacteristic characteristic) {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU || callbackGatt != gatt
                    || !NOTIFY.equals(characteristic.getUuid())) {
                return;
            }
            byte[] value = characteristic.getValue();
            if (value != null) {
                byte[] packet = Arrays.copyOf(value, value.length);
                handler.post(() -> handleNotify(packet));
            }
        }
    };
}

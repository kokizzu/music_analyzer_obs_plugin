#!/usr/bin/env python3
import sys as _makefile_sys
from pathlib import Path as _MakefilePath
_makefile_sys.path.insert(0, str(_MakefilePath(__file__).resolve().parents[1] / 'scripts'))
from makefile_source import read_makefile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def require(source: str, needle: str, description: str) -> None:
    if needle not in source:
        raise AssertionError(description)


main_activity = read_makefile(ROOT / "android/app/src/main/java/dev/benalu/musicanalyzer/MainActivity.java")
manager = read_makefile(ROOT / "android/app/src/main/java/dev/benalu/musicanalyzer/ExternalDeviceManager.java")
controller = read_makefile(ROOT / "android/app/src/main/java/dev/benalu/musicanalyzer/AuphySct86ProController.java")
makefile = read_makefile(ROOT / "Makefile")
script_path = ROOT / "scripts/send_android_auphy_debug_command.sh"
if not script_path.is_file():
    raise AssertionError("AUPHY runtime debug command script is missing")
script = read_makefile(script_path)
command_file = ROOT / "android/auphy_debug_command.txt"
if not command_file.is_file():
    raise AssertionError("AUPHY runtime debug command file is missing")
if "enqueueCommand(COMMAND_GROUP_MAP, new byte[0]);" in controller:
    raise AssertionError(
        "AUPHY startup must not send the vendor-disproved empty group map that leaves legacy firmware blank"
    )

require(
    main_activity,
    '"dev.benalu.musicanalyzer.DEBUG_AUPHY_COMMAND"',
    "MainActivity must expose a private debug-only AUPHY intent extra",
)
require(
    main_activity,
    "applyDebugAuphyCommandIntent(getIntent());",
    "AUPHY debug commands must work when the app is initially launched",
)
require(
    main_activity,
    "applyDebugAuphyCommandIntent(intent);",
    "AUPHY debug commands must work through onNewIntent without restarting",
)
require(
    main_activity,
    "if (!BuildConfig.DEBUG",
    "the runtime command bridge must be unavailable in release builds",
)
require(
    main_activity,
    "intent.removeExtra(EXTRA_DEBUG_AUPHY_COMMAND);",
    "a debug command must not replay after an Activity recreation",
)
require(
    main_activity,
    "externalDevices.sendAuphyDebugCommand(specification)",
    "MainActivity must forward validated intent input to ExternalDeviceManager",
)

require(
    manager,
    "private boolean auphyDebugOverride;",
    "ExternalDeviceManager must track whether runtime debugging owns AUPHY output",
)
require(
    manager,
    'if ("AUTO".equalsIgnoreCase(specification))',
    "AUTO must leave runtime-debug mode",
)
require(
    manager,
    "auphyDebugOverride = false;",
    "AUTO must restore normal AUPHY output",
)
require(
    manager,
    "refreshOutputs(true);",
    "AUTO must immediately restore the current analyzer frame",
)
require(
    manager,
    "auphyDebugOverride = true;",
    "a successful raw command must pause normal AUPHY output",
)
require(
    manager,
    "setDeviceAutoconnect(DEVICE_AUPHY_SCT_86PRO, true);",
    "a runtime command must enable only AUPHY so it can connect without a tap race",
)
require(
    manager,
    "auphySct86Pro.isReady() && !auphyDebugOverride",
    "normal refreshes must not overwrite an active AUPHY debug experiment",
)

require(
    controller,
    "boolean sendDebugCommand(String specification)",
    "the controller must provide one validated runtime command entry point",
)
require(
    controller,
    "pendingDebugCommand",
    "a valid runtime command must survive until the AUPHY BLE link becomes ready",
)
require(
    controller,
    'Log.i(TAG, "AUPHY debug frame pending until ready: " + toHex(frame));',
    "a deferred runtime command must log the exact pending frame",
)
require(
    controller,
    "cancelPendingDebugCommand()",
    "AUTO must be able to cancel a command that has not reached the board",
)
require(
    controller,
    "DEBUG_COMMANDS.contains(command)",
    "only the explicit AUPHY debug command allowlist may be sent",
)
require(
    controller,
    "0x01, 0x02, 0x03, 0x04, 0x05, 0x06",
    "the safe debug allowlist must include global HSL and effect-mode commands",
)
require(
    controller,
    "parameters.length > MAX_DEBUG_PARAMETER_BYTES",
    "parameters must fit one negotiated-MTU BLE write",
)
require(
    controller,
    'Log.i(TAG, "AUPHY debug frame queued: " + toHex(frame));',
    "the exact BLE frame must be logged for every accepted debug command",
)
require(
    controller,
    'Log.w(TAG, "AUPHY debug command rejected:',
    "invalid commands must produce an actionable log message",
)

require(
    makefile,
    "android-auphy-debug-command:",
    "Makefile must expose the generic runtime AUPHY debug command target",
)
require(
    makefile,
    "android-auphy-debug-auto:",
    "Makefile must expose a convenient normal-output restore target",
)
require(
    makefile,
    "android-auphy-debug-log:",
    "Makefile must expose the AUPHY-tagged Android log target",
)
require(
    script,
    "--activity-single-top",
    "the command script must reuse the running Activity instead of restarting it",
)
require(
    script,
    "DEBUG_AUPHY_COMMAND",
    "the command script must send the matching explicit intent extra",
)
require(
    script,
    "01|02|03|04|05|06",
    "the sender safety allowlist must match the app's HSL and effect-mode support",
)
require(
    script,
    "validate_command 06:0002",
    "the validator self-test must cover SDK rainbow effect mode 2",
)
require(
    script,
    "dev.benalu.musicanalyzer.complete/dev.benalu.musicanalyzer.MainActivity",
    "the command script must address the flavor application ID and source-package Activity",
)
require(
    script,
    "android/auphy_debug_command.txt",
    "the generic Make target must read its command without Make or environment variables",
)
require(
    script,
    "--validate-only",
    "the command syntax must be independently testable without a phone",
)
require(
    script,
    "--self-test",
    "the command validator must have focused success and failure tests",
)

print("Android AUPHY runtime debug bridge checks passed")

#!/usr/bin/env python3
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CONTROLLER = ROOT / "android/app/src/main/java/dev/benalu/musicanalyzer/AuphySct86ProController.java"
SENDER = ROOT / "scripts/send_android_auphy_debug_command.sh"


def require(source: str, needle: str, message: str) -> None:
    if needle not in source:
        raise AssertionError(message)


controller = CONTROLLER.read_text(encoding="utf-8")
sender = SENDER.read_text(encoding="utf-8")

require(
    controller,
    'specification.split(",", -1)',
    "AUPHY debug bridge must parse one shell-safe comma-separated transaction",
)
require(
    controller,
    "ArrayList<DebugCommand> commands",
    "AUPHY debug bridge must validate into a complete command list before writing",
)
require(
    controller,
    "enqueueDebugTransaction(commands)",
    "AUPHY debug bridge must enqueue the validated transaction contiguously",
)
require(
    controller,
    "pendingDebugCommands",
    "AUPHY debug bridge must preserve the whole pending transaction until BLE is ready",
)
require(
    controller,
    "BATCH_BEGIN_SETTLE_MILLIS = 220",
    "legacy batch data must wait for the captured vendor begin settle time",
)
require(
    controller,
    "BATCH_DATA_SETTLE_MILLIS = 520",
    "legacy batch end must wait for the captured vendor data settle time",
)
require(
    controller,
    "writeDelayMillis(frame[1] & 0xff)",
    "the BLE write queue must pace each legacy batch command by command type",
)
require(
    sender,
    "transaction=$(IFS=','",
    "AUPHY sender must combine command-file lines into one intent transaction",
)
if sender.count("shell am start --activity-single-top") != 1:
    raise AssertionError("AUPHY sender must launch exactly one Android intent per transaction")

print("Android AUPHY atomic debug transaction checks passed")

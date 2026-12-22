# Offline source-separation measurement; never part of the live analyzer path.
DEFORMER_CHECKPOINT ?= $(INSTRUMENT_SAMPLE_STORE)/DeFormer/deformer_s.pt
DEFORMER_CHECKPOINT_STAGE ?= $(DEFORMER_CHECKPOINT).part
DEFORMER_CHECKPOINT_SHA256 ?= b29e871046261030f0d8a589d7d5f6db57b5779897cd9c0c4ede0c9f18dd2718
DEFORMER_SOURCE ?=
DEFORMER_DEVICE ?= auto
DEFORMER_WARMUPS ?= 1
DEFORMER_REPETITIONS ?= 7
DEFORMER_TIMEOUT_SECONDS ?= 180
DEFORMER_SCRATCH ?=
DEFORMER_SCRATCH_INVENTORY_SHA256 ?=
DEFORMER_CORE_DUMP_FINGERPRINT ?=

.PHONY: prepare-separator-deformer-checkpoint check-separator-deformer-script measure-separator-deformer-window plan-cleanup-separator-deformer-scratch cleanup-separator-deformer-scratch plan-cleanup-separator-deformer-core-dump cleanup-separator-deformer-core-dump
prepare-separator-deformer-checkpoint: scripts/measure_deformer_window.py
	.separator-venv/bin/python scripts/measure_deformer_window.py --promote-from "$(DEFORMER_CHECKPOINT_STAGE)" --promote-to "$(DEFORMER_CHECKPOINT)" --expected-sha256 "$(DEFORMER_CHECKPOINT_SHA256)"

check-separator-deformer-script: scripts/measure_deformer_window.py
	.separator-venv/bin/python scripts/measure_deformer_window.py --help

measure-separator-deformer-window: scripts/measure_deformer_window.py
	.separator-venv/bin/python scripts/measure_deformer_window.py --source "$(DEFORMER_SOURCE)" --checkpoint "$(DEFORMER_CHECKPOINT)" --device "$(DEFORMER_DEVICE)" --warmups "$(DEFORMER_WARMUPS)" --repetitions "$(DEFORMER_REPETITIONS)" --timeout-seconds "$(DEFORMER_TIMEOUT_SECONDS)"

plan-cleanup-separator-deformer-scratch: scripts/measure_deformer_window.py
	.separator-venv/bin/python scripts/measure_deformer_window.py --plan-cleanup-scratch "$(DEFORMER_SCRATCH)"

cleanup-separator-deformer-scratch: scripts/measure_deformer_window.py
	.separator-venv/bin/python scripts/measure_deformer_window.py --cleanup-scratch "$(DEFORMER_SCRATCH)" --expected-inventory-sha256 "$(DEFORMER_SCRATCH_INVENTORY_SHA256)"

plan-cleanup-separator-deformer-core-dump: scripts/measure_deformer_window.py
	.separator-venv/bin/python scripts/measure_deformer_window.py --plan-cleanup-core-dump

cleanup-separator-deformer-core-dump: scripts/measure_deformer_window.py
	.separator-venv/bin/python scripts/measure_deformer_window.py --cleanup-core-dump --expected-core-dump-fingerprint "$(DEFORMER_CORE_DUMP_FINGERPRINT)"

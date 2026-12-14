#!/usr/bin/env python3
import importlib.util
from pathlib import Path
import tempfile


ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "scripts" / "summarize_piano_chord_progression_audit.py"
SPEC = importlib.util.spec_from_file_location("piano_chord_progression_audit", SCRIPT)
MODULE = importlib.util.module_from_spec(SPEC)
assert SPEC and SPEC.loader
SPEC.loader.exec_module(MODULE)


def main() -> int:
    with tempfile.TemporaryDirectory() as temporary:
        path = Path(temporary) / "progression.tsv"
        path.write_text(
            "recording\tsequence\tframe\ttime_seconds\texpected_chords\tkeyboard_chord\tchord_hit\n"
            "maps-1\tseq-1\t0\t0.00\tC\tC\t1\n"
            "maps-1\tseq-1\t1\t0.05\tC\t--\t0\n"
            "maps-1\tseq-1\t2\t0.10\tC\tC\t1\n"
            "maps-1\tseq-1\t3\t0.15\tG\tC\t0\n"
            "maps-1\tseq-1\t4\t0.20\tG\tG\t1\n"
            "maps-1\tseq-1\t5\t0.25\tG\tG\t1\n"
            "maps-1\tseq-1\t6\t0.30\tAm\tAm\t1\n"
            "maps-1\tseq-1\t7\t0.35\tAm\tAm\t1\n"
            "maps-1\tseq-1\t8\t0.40\tAm\tAm\t1\n"
            "maps-1\tseq-1\t9\t0.45\t\tAm\t0\n",
            encoding="utf-8",
        )
        summary = MODULE.summarize(path)
        assert summary["sequences"] == 1
        assert summary["frames"] == 10
        assert summary["eligible_frames"] == 9
        assert summary["correct"] == 7
        assert summary["no_label"] == 1
        assert summary["wrong"] == 1
        assert summary["transient_losses"] == 1
        assert summary["chord_transitions"] == 2
        assert summary["resolved_transitions"] == 2
        assert summary["transitions_resolved_within_200ms"] == 2
        assert abs(summary["mean_resolved_transition_delay_seconds"] - 0.025) < 1e-9
    print("test_summarize_piano_chord_progression_audit: ok")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

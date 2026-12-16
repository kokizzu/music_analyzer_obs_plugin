#!/usr/bin/env python3
import json
import os
import sys
import tempfile
import unittest
import wave


sys.path.insert(0, os.path.dirname(__file__))
from prepare_guitarset_manifest import write_manifest  # noqa: E402

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "scripts"))
from evaluate_guitarset_instructed_chords import evaluate_files, parse_chord_symbol  # noqa: E402


def chord_annotation(metadata, label):
    return {
        "annotation_metadata": metadata,
        "namespace": "chord",
        "data": [{"time": 0.0, "duration": 1.0, "value": label, "confidence": None}],
    }


def empty_annotation_metadata():
    return {
        "curator": {"name": "", "email": ""},
        "annotator": {},
        "version": "",
        "corpus": "",
        "annotation_tools": "",
        "annotation_rules": "",
        "validation": "",
        "data_source": "",
    }


class GuitarSetInstructedChordImportTest(unittest.TestCase):
    def test_half_diminished_spellings_share_one_quality(self):
        self.assertEqual(parse_chord_symbol("F:hdim7"), parse_chord_symbol("Fm7b5"))

    def test_manifest_separates_instructed_and_derived_chord_labels(self):
        jams = {
            "annotations": [
                {
                    "namespace": "note_midi",
                    "data": [{"time": 0.0, "duration": 0.5, "value": 60}],
                },
                chord_annotation(empty_annotation_metadata(), "C:maj"),
                chord_annotation(
                    {
                        "version": 0.9,
                        "annotation_rules": (
                            "Chord sheet-informed transcription from note annotations, "
                            "with segmentation and root derived from sheet music."
                        ),
                        "data_source": "Semi-automatic chord transcription with manual verification",
                    },
                    "C:maj7/1",
                ),
                chord_annotation({"data_source": "unrecognized source"}, "C:6"),
            ]
        }

        with tempfile.TemporaryDirectory(prefix="guitarset-human-chords-") as root:
            annotations = os.path.join(root, "annotation")
            audio = os.path.join(root, "audio")
            os.makedirs(annotations)
            os.makedirs(audio)
            with open(os.path.join(annotations, "track.jams"), "w", encoding="utf-8") as stream:
                json.dump(jams, stream)
            with wave.open(os.path.join(audio, "track_mic.wav"), "wb") as output:
                output.setnchannels(1)
                output.setsampwidth(2)
                output.setframerate(44100)
                output.writeframes(b"\0\0" * 4410)

            manifest = os.path.join(root, "manifest.tsv")
            self.assertEqual(1, write_manifest(root, manifest))
            with open(manifest, "r", encoding="utf-8") as stream:
                rows = [line.rstrip("\n").split("\t") for line in stream if not line.startswith("#")]

        self.assertIn(["CHORD_INSTRUCTED", "track", "0.000000", "1.000000", "C:maj"], rows)
        self.assertIn(["CHORD_PERFORMED", "track", "0.000000", "1.000000", "C:maj7/1"], rows)
        self.assertIn(["CHORD", "track", "0.000000", "1.000000", "C:6"], rows)
        self.assertNotIn(["CHORD_INSTRUCTED", "track", "0.000000", "1.000000", "C:6"], rows)

    def test_evaluation_scores_instructed_chords_at_window_centers(self):
        with tempfile.TemporaryDirectory(prefix="guitarset-human-chord-score-") as root:
            manifest_path = os.path.join(root, "manifest.tsv")
            predictions_path = os.path.join(root, "predictions.tsv")
            with open(manifest_path, "w", encoding="utf-8") as stream:
                stream.write("# GuitarSet analyzer manifest v2\n")
                stream.write("CHORD_INSTRUCTED\ttrack\t0\t2\tC:maj\n")
                stream.write("CHORD_INSTRUCTED\ttrack\t2\t4\tG:min\n")
                stream.write("CHORD_INSTRUCTED\ttrack\t4\t5\tA:maj\n")
                stream.write("CHORD_PERFORMED\ttrack\t0\t5\tC:maj7/1\n")
            with open(predictions_path, "w", encoding="utf-8") as stream:
                stream.write("recording_id\tcenter_seconds\tguitar_chord\n")
                stream.write("track\t1.0\tCmaj=F\n")
                stream.write("track\t2.0\tGm=F\n")
                stream.write("track\t3.0\tBb=Gm\n")
                stream.write("track\t4.5\t--\n")

            report = evaluate_files(manifest_path, predictions_path)

        self.assertEqual(4, report["windows"])
        self.assertEqual(2, report["exact_first_label"]["hits"])
        self.assertEqual(3, report["exact_any_alias"]["hits"])
        self.assertEqual(2, report["root_first_label"]["hits"])
        self.assertEqual(2, report["major_minor_first_label"]["hits"])
        self.assertEqual({}, report["unsupported_reference_labels"])


if __name__ == "__main__":
    unittest.main()

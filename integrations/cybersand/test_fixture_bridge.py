#!/usr/bin/env python3
import json
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import fixture_bridge
import generate_workloads

class FixtureBridgeTests(unittest.TestCase):
    def make_fixture(self, root):
        generated = root / "generated"
        generate_workloads.generate(generated, 16, 42, ["coord", "physical-cell"], ["blank", "dense"])
        return generated

    def test_build_verify_and_determinism(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            generated = self.make_fixture(root)
            contract = HERE / "workloads-v1.json"
            a = fixture_bridge.validate(contract, generated / "index.json", generated)
            b = fixture_bridge.validate(contract, generated / "index.json", generated)
            self.assertEqual(a, b)
            self.assertEqual(a["source_label"], "synthetic-source-shaped")
            self.assertFalse(a["real_stream_capture"])
            out = root / "bridge.json"
            fixture_bridge.write_manifest(a, out)
            self.assertEqual(fixture_bridge.verify_manifest(out, generated), a)

    def test_rejects_tamper_unindexed_and_contract_drift(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            generated = self.make_fixture(root)
            contract = HERE / "workloads-v1.json"
            index = json.loads((generated / "index.json").read_text())
            first = generated / index["cases"][0]["file"]
            original = first.read_bytes()
            first.write_bytes(original + b"x")
            with self.assertRaises(ValueError):
                fixture_bridge.validate(contract, generated / "index.json", generated)
            first.write_bytes(original)
            (generated / "stale.bin").write_bytes(b"stale")
            with self.assertRaises(ValueError):
                fixture_bridge.validate(contract, generated / "index.json", generated)
            (generated / "stale.bin").unlink()
            index["cases"][0]["record_bytes"] += 1
            bad = generated / "bad-index.json"
            bad.write_text(json.dumps(index))
            with self.assertRaises(ValueError):
                fixture_bridge.validate(contract, bad, generated)

    def test_rejects_path_traversal_and_false_provenance(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            generated = self.make_fixture(root)
            contract = HERE / "workloads-v1.json"
            index = json.loads((generated / "index.json").read_text())
            index["cases"][0]["file"] = "../escape.bin"
            bad = generated / "bad-index.json"
            bad.write_text(json.dumps(index))
            with self.assertRaises(ValueError):
                fixture_bridge.validate(contract, bad, generated)
            manifest = fixture_bridge.validate(contract, generated / "index.json", generated)
            manifest["source_label"] = "captured-real-stream"
            out = root / "bad-bridge.json"
            fixture_bridge.write_manifest(manifest, out)
            with self.assertRaises(ValueError):
                fixture_bridge.verify_manifest(out, generated)

if __name__ == "__main__":
    unittest.main()

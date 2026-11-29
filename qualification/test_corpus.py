import hashlib
import json
from pathlib import Path
import tempfile
import unittest
import corpus
import evaluate

class CorpusTests(unittest.TestCase):
    def test_reproducible_and_parse(self):
        with tempfile.TemporaryDirectory() as tmp:
            a,b=Path(tmp)/"a",Path(tmp)/"b"
            corpus.write(a);corpus.write(b)
            for name in ("keys.bin","manifest.json"):
                self.assertEqual((a/name).read_bytes(),(b/name).read_bytes())
            m,keys=corpus.read(a)
            self.assertEqual(len(keys),m["key_count"])
            self.assertTrue(any(k==b"" for k in keys))
            av=[k for r,k in zip(m["records"],keys) if r["family"]=="avalanche-bit0"]
            self.assertEqual(len(av),8192);self.assertEqual(len(set(av)),8192)
            self.assertTrue(all(int.from_bytes(x,"little")^int.from_bytes(y,"little")==1 for x,y in zip(av[::2],av[1::2])))
            (a/"keys.bin").write_bytes(b"tampered")
            with self.assertRaises(ValueError):corpus.read(a)
    def test_collision_duplicates(self):
        r=evaluate.collision_stats([(b"a",b"\x00"),(b"a",b"\x00"),(b"b",b"\x00"),(b"c",b"\x00")],8)
        self.assertEqual(r["duplicate_inputs"],1);self.assertEqual(r["collision_pairs"],3)
        self.assertEqual(r["expected_random_pairs"],3/256)
        with self.assertRaises(AssertionError):evaluate.collision_stats([(b"a",b"\x00"),(b"a",b"\x01")],8)
    def test_negative_control(self):
        pairs=[((i.to_bytes(16,"little"),b"\0"*4),((i+1).to_bytes(16,"little"),b"\0"*4)) for i in range(0,8192,2)]
        r=evaluate.avalanche(pairs,32)
        self.assertEqual(len(r["flagged_bits"]),32)
        self.assertEqual(r["zero_differences"],4096)
        with self.assertRaises(ValueError):evaluate.avalanche(pairs[:-1],32)
if __name__=="__main__":unittest.main()

import copy
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
import replay
import fixture

class ReplayTests(unittest.TestCase):
    def setUp(self):
        self.t=fixture.build()

    def reject(self, alter):
        t=copy.deepcopy(self.t)
        alter(t)
        with self.assertRaises(replay.Refusal):
            replay.verify(t)

    def test_full_replay(self):
        result=replay.verify(self.t)
        self.assertEqual(len(result["checkpoints"]),10)
        self.assertEqual(result["events"],10)
        self.assertEqual(result["checkpoints"][1],result["checkpoints"][2])
        self.assertNotEqual(result["checkpoints"][2],result["checkpoints"][3])
        self.assertNotEqual(result["checkpoints"][3],result["checkpoints"][4])
        self.assertEqual(result["checkpoints"][4:8],[result["checkpoints"][4]]*4)
        self.assertEqual(result["native_capture"],"NOT_RUN")
        self.assertEqual(replay.fnv(b"abc"),16242233503745875709)

    def test_order_independence_of_structured_maps(self):
        state=copy.deepcopy(self.t["initial"]["state"])
        original=replay.encode(state)
        state["chunks"]=dict(reversed(list(state["chunks"].items())))
        for ch in state["chunks"].values():
            for key in ("activity","cells"):
                ch[key]=dict(reversed(list(ch[key].items())))
        self.assertEqual(original,replay.encode(state))

    def test_empty_epoch_and_inactive_activity_omission(self):
        s=copy.deepcopy(self.t["initial"]["state"])
        original=replay.encode(s)
        s["chunks"]["0,0"]["cells"]["0"]["epoch"]=1
        s["chunks"]["0,0"]["activity"]["15"]["quiet_ticks"]=0
        s["chunks"]["0,0"]["activity"]["2"]["quiet_ticks"]=999
        del s["chunks"]["1,0"]
        self.assertEqual(original,replay.encode(s))
        s["chunks"]["0,0"]["cells"]["0"]["temperature"]=200
        self.assertNotEqual(original,replay.encode(s))

    def test_independent_order_has_no_shared_mutable_path(self):
        c=self.t["checkpoints"][0]
        path=c["events"][0]["path"]
        self.assertIsNot(path,c["independent_order"][0])
        path[-1]="126"
        self.assertEqual(c["independent_order"][0][-1],"127")
        with self.assertRaises(replay.Refusal):
            replay.verify(self.t)

    def test_omission_equivalent_missing_structural_event(self):
        c=self.t["checkpoints"][1]
        c["events"].clear()
        c["independent_order"].clear()
        c["fence"]["end_seq"]=c["fence"]["begin_seq"]
        # Digest unchanged by this deletion; logical snapshot still catches it.
        self.assertEqual(c["witness"],self.t["checkpoints"][0]["witness"])
        with self.assertRaisesRegex(replay.Refusal,"logical replay mismatch"):
            replay.verify(self.t)

    def test_same_tick_noncommit_mutation(self):
        c=self.t["checkpoints"][4]
        c["after"]["quantity"]["pair_events"][1]+=1
        c["witness"]=fixture.witness(c["after"])
        with self.assertRaisesRegex(replay.Refusal,"noncommit changed state"):
            replay.verify(self.t)

    def test_receipt_publication(self):
        with tempfile.TemporaryDirectory() as td:
            trace=Path(td)/"trace.json"
            out=Path(td)/"receipt.json"
            script=Path(replay.__file__).resolve()
            def run():
                return subprocess.run([sys.executable,str(script),str(trace),"--receipt",str(out)],
                                      capture_output=True,timeout=15)
            broken=copy.deepcopy(self.t)
            broken["initial"]["witness"]["observed_fnv"]=0
            trace.write_bytes(replay.canon(broken))
            self.assertEqual(run().returncode,2)
            self.assertFalse(out.exists())
            trace.write_bytes(replay.canon(self.t))
            self.assertEqual(run().returncode,0)
            before=out.read_bytes()
            self.assertEqual(run().returncode,2)
            self.assertEqual(out.read_bytes(),before)

    def test_seed_variants(self):
        s=copy.deepcopy(self.t["initial"]["state"])
        seed=s["quantity"]["construction"]
        seed.update(normalization_produced=0,expected_final_water=17,
                    normalization_receipt_digest=None,
                    prepared_setup_identity=seed["original_setup_identity"],
                    prepared_payload_digest=seed["original_payload_digest"])
        self.assertEqual(replay.encode(s),fixture.reference(s))
        seed["prepared_setup_identity"]="ff"*32
        with self.assertRaises(replay.Refusal):
            replay.encode(s)

    def test_fail_closed(self):
        def cp(t,i=0):return t["checkpoints"][i]
        def missing_with_resequence(t):
            c=cp(t)
            c["events"].pop(0); c["independent_order"].pop(0)
            for i,e in enumerate(c["events"]):e["seq"]=i
            c["fence"]["end_seq"]-=1
        def reordered_with_resequence(t):
            c=cp(t)
            c["events"][0],c["events"][1]=c["events"][1],c["events"][0]
            for i,e in enumerate(c["events"]):e["seq"]=i
        def duplicate(t):
            c=cp(t)
            c["events"].insert(1,copy.deepcopy(c["events"][0]))
            c["independent_order"].insert(1,c["independent_order"][0])
            c["fence"]["end_seq"]+=1
            for i,e in enumerate(c["events"]):e["seq"]=i
        cases=[
            ("missing",lambda t:cp(t)["events"].pop()),
            ("missing-resequence",missing_with_resequence),
            ("duplicate-resequence",duplicate),
            ("reordered",lambda t:cp(t)["events"].reverse()),
            ("reordered-resequence",reordered_with_resequence),
            ("missing-global",lambda t:cp(t,3)["events"].clear()),
            ("fence-incomplete",lambda t:cp(t)["fence"].update(complete=False)),
            ("fence-missing",lambda t:cp(t).pop("fence")),
            ("stale-gen",lambda t:cp(t)["events"][0].update(generation=0)),
            ("stale-tx",lambda t:cp(t)["events"][0].update(transaction=0)),
            ("wrong-old",lambda t:cp(t)["events"][0].update(old={"present":False})),
            ("clock",lambda t:cp(t)["fence"].update(completed_tick=0)),
            ("bytes",lambda t:t["initial"]["witness"].update(raw_hex="00")),
            ("original",lambda t:t["initial"]["witness"].update(observed_fnv=0)),
            ("oracle",lambda t:t["initial"]["witness"].update(per_byte_oracle_fnv=0)),
            ("custody",lambda t:t["initial"]["witness"].update(raw_sha256="00"*32)),
            ("native-kind",lambda t:t.update(evidence_kind="NATIVE")),
            ("unknown-source",lambda t:t.update(engine_commit="00"*20)),
            ("unknown-field",lambda t:t["initial"]["state"].update(new_field=0)),
            ("unknown-mode",lambda t:t["initial"]["state"]["modes"].update(future_mode=False)),
            ("unknown-schema",lambda t:t["initial"]["state"]["quantity"].update(schema_version=2)),
            ("missing-quantity",lambda t:t["initial"]["state"]["quantity"].pop("pair_events")),
            ("transport",lambda t:t["initial"]["state"]["config"].update(transport_configured=1)),
            ("unverified-profile",lambda t:t["initial"]["state"]["config"].update(policy_profile="NATIVE")),
            ("wrong-width",lambda t:t["initial"]["state"]["config"].update(ambient_temperature=65535)),
            ("bool-int",lambda t:t["initial"]["state"]["config"].update(backend=True)),
            ("in-progress",lambda t:t["initial"]["state"]["clock"].update(in_progress=True)),
            ("pending-explosion",lambda t:t["initial"]["state"].update(pending_explosions=[1])),
            ("mask",lambda t:t["initial"]["state"].update(occupied_masks=[1])),
            ("bad-cell-sidecar",lambda t:t["initial"]["state"]["chunks"]["0,0"]["cells"]["0"].update(gas=1)),
            ("out-of-bounds",lambda t:t["initial"]["state"]["chunks"].update({"8,0":fixture.chunk()})),
            ("refusal-mutation",lambda t:cp(t,4).update(after=copy.deepcopy(t["initial"]["state"]),witness=t["initial"]["witness"])),
            ("reuse-owner",lambda t:cp(t,7)["fence"].update(owner="fixture-A")),
            ("reuse-generation",lambda t:cp(t,7)["fence"].update(generation=1)),
            ("old-owner",lambda t:cp(t,8)["events"][0].update(owner="fixture-A")),
        ]
        cases.extend((mode,lambda t,m=mode:t["initial"]["state"]["modes"].update({m:True}))
                     for mode in self.t["initial"]["state"]["modes"])
        for name,alter in cases:
            with self.subTest(name=name):self.reject(alter)

    def test_duplicate_key_and_input_limit(self):
        with tempfile.TemporaryDirectory() as td:
            p=Path(td)/"trace.json"
            p.write_text('{"a":1,"a":2}')
            with self.assertRaises(replay.Refusal):replay.load(p)
            with p.open("wb") as f:f.truncate(replay.MAX_TRACE+1)
            with self.assertRaises(replay.Refusal):replay.load(p)

if __name__=="__main__":
    unittest.main()

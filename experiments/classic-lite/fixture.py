#!/usr/bin/env python3
"""Consume only a verified MSH-FIXTURE-BRIDGE-V1 manifest; record-level timing."""
import argparse,csv,hashlib,importlib.util,json,pathlib,subprocess,sys
ROOT=pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"integrations/cybersand"))
from fixture_bridge import verify_manifest
sys.path.insert(0,str(ROOT/"benchmarks"))
from summarize import summarize
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser()
    for name in ("manifest","root","exe","out","overlay-manifest"):p.add_argument("--"+name,type=pathlib.Path,required=True)
    a=p.parse_args()
    a.out.mkdir(parents=True,exist_ok=False)
    m=verify_manifest(a.manifest,a.root)
    result={"schema":"msh-classic-fixture-v1","source_label":m["source_label"],"real_stream_capture":False,
        "manifest_sha256":sha(a.manifest),"overlay_manifest_sha256":sha(a.overlay_manifest),
        "binary_sha256":sha(a.exe),"timing_boundary":"validated byte records, padded aligned slots, no generation/encoding/traversal or equality cost",
        "source":m["source"],"cases":[],"disposition":"HOLD"}
    for i,c in enumerate(m["cases"]):
        raw=a.out/f"{i}.raw.csv";summary=a.out/f"{i}.summary.csv"
        # This workflow uses generator seed 42; the CSV input_seed field is fixed accordingly.
        if m["generator_seed"]!=42:raise ValueError("fixture timing v1 requires generator seed 42")
        if c["record_bytes"]*c["records"]!=c["bytes"]:raise ValueError("record/count mismatch")
        cmd=[str(a.exe.resolve()),"--fixture",str((a.root/c["file"]).resolve()),str(c["record_bytes"]),str(c["records"])]
        with raw.open("wb") as f,(a.out/f"{i}.stderr.txt").open("wb") as e:
            rc=subprocess.run(cmd,stdout=f,stderr=e).returncode
        if rc:raise RuntimeError(f"fixture case {i} failed {rc}; raw retained")
        summarize(raw,summary)
        with summary.open(newline="") as f:
            rows=list(csv.DictReader(f))
        if not rows or any(x["trials"]!="5" for x in rows):raise ValueError("incomplete fixture trials")
        result["cases"].append(dict(c,raw_sha256=sha(raw),summary_sha256=sha(summary),command=cmd))
        (a.out/"manifest.json").write_text(json.dumps(result,indent=2)+"\n")
    print(f"fixture execution complete: {len(result['cases'])} synthetic-source-shaped cases")
if __name__=="__main__":main()

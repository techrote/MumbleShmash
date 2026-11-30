#!/usr/bin/env python3
"""Record reproducible evidence; any missing required check fails the job."""
import argparse
import csv
import hashlib
import json
import os
import platform
import statistics
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BRIDGE = ROOT / "integrations/cybersand"

def call(args, dest):
    with dest.open("wb") as f:
        subprocess.run([str(a) for a in args], cwd=ROOT, stdout=f, stderr=subprocess.STDOUT, check=True)

def digest(p):
    h = hashlib.sha256()
    with p.open("rb") as f:
        for block in iter(lambda:f.read(1024*1024), b""):
            h.update(block)
    return h.hexdigest()

def read_csv(p):
    with p.open(newline="") as f:
        return list(csv.DictReader(f))

KEYS = ("side","occupancy","dirty_per_mille","shape","rep","seed","trace_id","ops")
def key(r):
    return tuple(r[k] for k in KEYS)

def summarize(out):
    rows=read_csv(out/"raw.csv")
    groups={}
    for r in rows:
        if r["cohort"]=="holdout":
            group=groups.setdefault(key(r),{})
            assert r["method"] not in group, "duplicate trial"
            group[r["method"]]=r
    expected={"old","full","inc","adaptive","oracle_on","bounded"}
    ratios={}
    manifest=[]
    dense_regressions=[]
    for k,group in sorted(groups.items()):
        assert set(group)==expected and len({r["root"] for r in group.values()})==1
        a=group["full"]
        scenario=k[:4]
        vals=ratios.setdefault(scenario,{m:[] for m in expected})
        for method,r in group.items():
            vals[method].append(float(r["ms"]))
        manifest.append(dict(zip(KEYS,k),root=a["root"]))
        if float(group["inc"]["ms"])>float(a["ms"]):
            dense_regressions.append(dict(zip(KEYS,k),inc_ms=float(group["inc"]["ms"]),full_ms=float(a["ms"])))
    summary=[]
    for k,vals in sorted(ratios.items()):
        summary.append(dict(zip(KEYS[:4],k),methods={m:{"n":len(v),"median_ms":statistics.median(v),"min_ms":min(v),"max_ms":max(v)} for m,v in sorted(vals.items())}))
    train=[]
    for r in rows:
        if r["cohort"]=="train" and r["method"]=="full":
            train.append(dict(zip(KEYS,key(r)),root=r["root"]))
    (out/"trace-manifests.json").write_text(json.dumps({"train":train,"holdout":manifest},indent=2)+"\n")
    (out/"summary.json").write_text(json.dumps({"matched_holdout_groups":len(groups),"scenarios":summary,"inc_regressions":dense_regressions,"uncertainty":"raw min/median/max; hosted n=1, no estimate of within-scenario dispersion; full n=3"},indent=2)+"\n")
    return rows

def run(args):
    out=args.out.resolve()
    out.mkdir(parents=True,exist_ok=False)
    exe=args.exe.resolve()
    git=lambda *x: subprocess.check_output(["git",*x],cwd=ROOT,text=True).strip()
    (out/"provenance.json").write_text(json.dumps({
        "source":git("rev-parse","HEAD"),"tree":git("rev-parse","HEAD^{tree}"),
        "status":git("status","--porcelain"),"exe_sha256":digest(exe),
        "platform":platform.platform(),"machine":platform.machine(),"processor":platform.processor(),
        "cpu_count":os.cpu_count(),"python":sys.version,"profile":args.profile,
        "engine_capture":"NOT_RUN","owner_physical":"NOT_RUN"
    },indent=2)+"\n")
    if (args.build/"CMakeCache.txt").exists():
        (out/"CMakeCache.txt").write_bytes((args.build/"CMakeCache.txt").read_bytes())
    if sys.platform.startswith("linux"):
        (out/"cpuinfo.txt").write_bytes(Path("/proc/cpuinfo").read_bytes())
    elif sys.platform=="win32":
        call(["powershell","-NoProfile","-Command","Get-CimInstance Win32_Processor | Format-List *"],out/"cpuinfo.txt")
    try:
        call([exe,"--test"],out/"canonical.txt")
        fixtures=out/"fixtures"
        call([sys.executable,BRIDGE/"generate_workloads.py","--out",fixtures,"--side","16","--seed","42","--kind","physical-cell"],out/"bridge-generate.log")
        # Generate the complete original fixture population for the strict bridge,
        # because the frozen contract may require every supported kind.
        all_f=out/"bridge-fixtures"
        call([sys.executable,BRIDGE/"generate_workloads.py","--out",all_f,"--side","16","--seed","42"],out/"bridge-all.log")
        call([sys.executable,BRIDGE/"fixture_bridge.py","build","--contract",BRIDGE/"workloads-v1.json","--index",all_f/"index.json","--root",all_f,"--out",out/"bridge.json"],out/"bridge-build.log")
        call([sys.executable,BRIDGE/"fixture_bridge.py","verify","--manifest",out/"bridge.json","--root",all_f],out/"bridge-verify.log")
        bridge={}
        for entry in json.loads((fixtures/"index.json").read_text())["cases"]:
            assert entry["kind"]=="physical-cell"
            name=entry["file"]
            log=out/(name+".parity.txt")
            call([exe,"--bridge",fixtures/name],log)
            bridge[name]=log.read_text().strip()
        (out/"bridge-parity.json").write_text(json.dumps(bridge,sort_keys=True,indent=2)+"\n")
        call([exe,"--bench",args.profile,out/"raw.csv",out/"policy.csv"],out/"bench.log")
        summarize(out)
    finally:
        inventory={str(p.relative_to(out)).replace("\\","/"):digest(p) for p in sorted(out.rglob("*")) if p.is_file()}
        (out/"sha256.json").write_text(json.dumps(inventory,sort_keys=True,indent=2)+"\n")

def parity(a,b):
    for name in ("canonical.txt","bridge-parity.json","trace-manifests.json"):
        assert (a/name).read_text()==(b/name).read_text(), f"cross-platform parity: {name}"
    # Evaluate policy transfer using opposite platform's selected threshold on
    # already measured matched full/inc rows. This is replay of the decision,
    # NOT a separately timed opposite-policy adaptive execution.
    def thresholds(p):
        return {r["occupancy"]:float(r["threshold"]) for r in read_csv(p/"policy.csv")}
    def transfer(p,t):
        groups={}
        for r in read_csv(p/"raw.csv"):
            if r["cohort"]=="holdout" and r["method"] in ("full","inc","adaptive"):
                groups.setdefault(key(r),{})[r["method"]]=r
        choices=[]
        for k,g in sorted(groups.items()):
            f,i,ad=(g[x] for x in ("full","inc","adaptive"))
            chosen=f if float(i["score"])>=t[i["occupancy"]] else i
            choices.append(dict(zip(KEYS,k),transferred_method=chosen["method"],transferred_ms=float(chosen["ms"]),local_adaptive_ms=float(ad["ms"]),best_matched_ms=min(float(f["ms"]),float(i["ms"])),full_ms=float(f["ms"])))
        return choices
    print(json.dumps({"parity":"PASS","a_policy":thresholds(a),"b_policy":thresholds(b),"a_on_b":transfer(b,thresholds(a)),"b_on_a":transfer(a,thresholds(b)),"note":"counterfactual matched-arm replay, not timed adaptive transfer"},indent=2))

if __name__=="__main__":
    ap=argparse.ArgumentParser()
    sub=ap.add_subparsers(dest="cmd",required=True)
    r=sub.add_parser("run")
    r.add_argument("--exe",type=Path,required=True)
    r.add_argument("--build",type=Path,required=True)
    r.add_argument("--out",type=Path,required=True)
    r.add_argument("--profile",choices=["smoke","hosted","full"],default="hosted")
    p=sub.add_parser("parity")
    p.add_argument("linux",type=Path);p.add_argument("windows",type=Path)
    a=ap.parse_args()
    if a.cmd=="run":run(a)
    else:parity(a.linux,a.windows)

#!/usr/bin/env python3
"""Lane-local reproducible evidence. All cases synthetic; no performance gate."""
import argparse
import collections
import csv
import hashlib
import importlib.util
import json
import math
import os
import pathlib
import platform
import statistics
import struct
import subprocess
import sys
import time

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]
BRIDGE = ROOT / "integrations/cybersand"
MASK = (1 << 64) - 1
KINDS = {"state-cell": (1, 8), "coord": (2, 16), "content-cell": (3, 23),
         "physical-cell": (4, 32), "inertial-cell": (5, 38), "proposal40": (6, 40)}
PATTERNS = ("blank", "solid", "striped", "sparse", "dense", "mirror", "thermal", "swap")


def sha(path):
    h = hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def git(*args):
    return subprocess.check_output(["git", "-C", str(ROOT), *args], text=True).strip()


def rot(x, r):
    return ((x << r) | (x >> (64-r))) & MASK


def oracle(kind, p):
    """Independent arbitrary-precision integer implementation; no C++ binding."""
    domain, size = KINDS[kind]
    if len(p) != size:
        raise ValueError("outside fixed domain")
    a = 0x4d53484649580100 ^ (domain << 16) ^ size
    b = MASK ^ a
    c, d = 0x87c37b91114253d5, 0x4cf5ad432745937f
    for i in range(0, size, 8):
        k = int.from_bytes(p[i:i+8], "little")
        if (i // 8) % 2:
            b = (rot(b ^ ((rot((k*d)&MASK, 33)*c)&MASK), 31)*5 + 0x38495ab5)&MASK
        else:
            a = (rot(a ^ ((rot((k*c)&MASK, 31)*d)&MASK), 27)*5 + 0x52dce729)&MASK
    h = (a + rot(b,23))&MASK
    h = ((h^(h>>33))*0xff51afd7ed558ccd)&MASK
    h = ((h^(h>>33))*0xc4ceb9fe1a85ec53)&MASK
    return h^(h>>33)


def capture(cmd, output):
    with output.open("wb") as out, output.with_suffix(output.suffix+".stderr").open("wb") as err:
        subprocess.run([str(x) for x in cmd], cwd=ROOT, stdout=out, stderr=err, check=True)


def analyze_quality(raw, seed):
    counts = {k: [0]*64 for k in KINDS}
    hist = {k: [0]*256 for k in KINDS}
    distinct = {k: set() for k in KINDS}
    digests = {k: collections.Counter() for k in KINDS}
    hamming = {k: collections.Counter() for k in KINDS}
    n = collections.Counter()
    with raw.open(newline="", encoding="ascii") as f:
        for row in csv.DictReader(f):
            k = row["kind"]
            a = bytes.fromhex(row["input_hex"])
            b = bytes([a[0]^1])+a[1:]
            x,y = int(row["hash_a"],16),int(row["hash_b"],16)
            if x != oracle(k,a) or y != oracle(k,b):
                raise RuntimeError("independent fixed oracle divergence")
            for p,h in ((a,x),(b,y)):
                if p in distinct[k]:
                    raise RuntimeError("non-distinct screen keys")
                distinct[k].add(p);digests[k][h]+=1;hist[k][h&255]+=1
            delta = x^y
            hamming[k][delta.bit_count()]+=1
            n[k]+=1
            for bit in range(64):
                counts[k][bit]+=(delta>>bit)&1
    family=6*64*2 # six fixed domains, 64 output bits, two preregistered cohorts
    alpha=.01
    result={}
    for k in KINDS:
        if n[k]!=4096:
            raise RuntimeError("incomplete cohort")
        effects=[abs(v/n[k]-.5) for v in counts[k]]
        pairs=sum(v*(v-1)//2 for v in digests[k].values())
        result[k]={"seed":seed,"n_pairs":n[k],"distinct_keys":len(distinct[k]),"colliding_pairs":pairs,
                   "ideal_expected_pairs":len(distinct[k])*(len(distinct[k])-1)/(2*2**64),
                   "max_flip_deviation":max(effects),"flip_counts":counts[k],"low8_histogram":hist[k],
                   "hamming_histogram":dict(hamming[k]),"family_m":family,"alpha":alpha,
                   "simultaneous_half_width":math.sqrt(math.log(2*family/alpha)/(2*n[k])),
                   "flagged_output_bits":[i for i,d in enumerate(effects) if min(1.,2*family*math.exp(-2*n[k]*d*d))<alpha],
                   "status":"WARN" if pairs or max(effects)>math.sqrt(math.log(2*family/alpha)/(2*n[k])) else "PASS_SCREEN_ONLY"}
    return result


def analyze_structured(raw, fixture, kind):
    """Compiled candidate vs independent oracle, exact duplicate handling."""
    _,n=KINDS[kind]
    data=fixture.read_bytes()
    unique={}
    digest_counts=collections.Counter()
    low=collections.Counter()
    rows=0
    with raw.open(newline="",encoding="ascii") as f:
        for row in csv.DictReader(f):
            if int(row["index"])!=rows:
                raise RuntimeError("noncanonical structured index")
            p=data[rows*n:(rows+1)*n]
            h=int(row["hash_u64_hex"],16)
            if h!=oracle(kind,p):
                raise RuntimeError("structured oracle mismatch")
            if p in unique:
                if unique[p]!=h:
                    raise RuntimeError("non-deterministic duplicate")
            else:
                unique[p]=h;digest_counts[h]+=1;low[h&255]+=1
            rows+=1
    if rows*n!=len(data):
        raise RuntimeError("structured length mismatch")
    return {"rows":rows,"distinct_keys":len(unique),"duplicate_inputs":rows-len(unique),
            "colliding_pairs":sum(v*(v-1)//2 for v in digest_counts.values()),
            "low8_histogram":[low[i] for i in range(256)],
            "classification":"descriptive structured keys, non-IID"}


def fixed_summary(paths):
    out=[]
    for p in paths:
        groups=collections.defaultdict(list)
        for r in csv.DictReader(p.open(newline="")):
            groups[r["algorithm"]].append(int(r["elapsed_ns"])/int(r["calls"]))
        for k,v in groups.items():
            med=statistics.median(v)
            out.append({"case":p.stem,"algorithm":k,"trials":len(v),"median_ns_per_call":med,
                        "mad_ns_per_call":statistics.median(abs(x-med) for x in v),
                        "min":min(v),"max":max(v)})
    return out


def spatial_summary(paths):
    out=[]
    for p in paths:
        groups=collections.defaultdict(list)
        with p.open(newline="") as f:
            for r in csv.DictReader(f):
                groups[tuple(r[k] for k in ("mixer","side","leaf","dense","dirty_per_mille","scattered"))].append(r)
        for key,rows in groups.items():
            med=lambda k:statistics.median(int(r[k]) for r in rows)
            full=med("full_ns");inc=med("incremental_ns");mut=med("mutate_ns")
            out.append({"case":key,"trials":len(rows),"median_full_ns":full,
                        "median_incremental_ns":inc,"median_mutate_ns":mut,
                        "oracle_on_total_ns":statistics.median(sum(int(r[k]) for k in ("mutate_ns","incremental_ns","full_ns")) for r in rows),
                        "root_only_ratio":full/inc if inc else None,
                        "update_plus_root_ratio":full/(inc+mut) if inc+mut else None,
                        "record_scan_fraction":med("records_inc")/med("records_full") if med("records_full") else None,
                        "leaf_capacity_bytes":med("leaf_capacity_bytes"),"entry_capacity_bytes":med("entry_capacity_bytes"),
                        "chunk_object_bytes":med("chunk_object_bytes")})
    return out


def main():
    p=argparse.ArgumentParser()
    p.add_argument("--exe",type=pathlib.Path,required=True)
    p.add_argument("--build-dir",type=pathlib.Path,required=True)
    p.add_argument("--out",type=pathlib.Path,required=True)
    p.add_argument("--profile",choices=("smoke","hosted","full"),default="smoke")
    a=p.parse_args()
    exe=a.exe.resolve();out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
    start=time.time()
    try:
        cpu=platform.processor()
        if sys.platform.startswith("linux"):
            cpu=pathlib.Path("/proc/cpuinfo").read_text().split("\n\n")[0]
        elif sys.platform=="win32":
            cpu=subprocess.check_output(["powershell","-NoProfile","-Command","Get-CimInstance Win32_Processor | Format-List Name,NumberOfCores,NumberOfLogicalProcessors"],text=True)
        metadata={"source":git("rev-parse","HEAD"),"tree":git("rev-parse","HEAD^{tree}"),"dirty":git("status","--porcelain"),
                  "foundation":"d5d585e963daf32229b9daff4a6e30fe18b9f994","profile":a.profile,
                  "engine_main":"2e8d81dd9510657e537e52a6e9e493e9576bf89c","engine_pr800":"e12ccefb5e19b93a33bafbcccf3fabbba18cf719",
                  "platform":platform.platform(),"cpu":cpu,"python":sys.version,"binary_sha256":sha(exe),"binary_bytes":exe.stat().st_size,
                  "source_label":"synthetic-source-shaped + separate synthetic proposal40 and spatial model",
                  "owner_performance":"NOT_RUN","allocation_count":"NOT_RUN; capacity estimates only",
                  "started_utc":time.strftime("%Y-%m-%dT%H:%M:%SZ",time.gmtime(start)),
                  "affinity":sorted(os.sched_getaffinity(0)) if hasattr(os,"sched_getaffinity") else None}
        (out/"metadata.json").write_text(json.dumps(metadata,indent=2),encoding="utf-8")
        (out/"CMakeCache.txt").write_bytes((a.build_dir/"CMakeCache.txt").read_bytes())
        capture([exe,"--test"],out/"parity.txt")
        # Cross-platform independent KAT and all raw screen pairs.
        for k,(_,n) in KINDS.items():
            expected=f"{k},{oracle(k,bytes(range(n))):x}"
            if expected not in (out/"parity.txt").read_text().splitlines():
                raise RuntimeError("KAT not present")
        quality={}
        for seed in (42,43):
            raw=out/f"quality-{seed}.csv";capture([exe,"--quality",seed],raw)
            quality[str(seed)]=analyze_quality(raw,seed)
        (out/"quality-summary.json").write_text(json.dumps(quality,indent=2),encoding="utf-8")
        fixtures=out/"fixtures"
        side={"smoke":16,"hosted":64,"full":128}[a.profile]
        cmd=[sys.executable,BRIDGE/"generate_workloads.py","--out",fixtures,"--side",side,"--seed","42"]
        for k in KINDS:
            if k!="proposal40":cmd.extend(["--kind",k])
        for pattern in PATTERNS:cmd.extend(["--pattern",pattern])
        capture(cmd,out/"generate.log")
        manifest=out/"fixture-bridge.json"
        capture([sys.executable,BRIDGE/"fixture_bridge.py","build","--contract",BRIDGE/"workloads-v1.json","--index",fixtures/"index.json","--root",fixtures,"--out",manifest],out/"bridge-build.log")
        capture([sys.executable,BRIDGE/"fixture_bridge.py","verify","--manifest",manifest,"--root",fixtures],out/"bridge-verify.log")
        cases=json.loads(manifest.read_text())["cases"]
        paths=[]
        structured={}
        for c in cases:
            dest=out/("fixed-"+c["file"]+".csv")
            capture([exe,"--fixed",c["kind"],fixtures/c["file"]],dest);paths.append(dest)
            raw=out/("structured-"+c["file"]+".csv")
            capture([exe,"--structured",c["kind"],fixtures/c["file"]],raw)
            structured[c["id"]]=analyze_structured(raw,fixtures/c["file"],c["kind"])
        # Independently labelled proposal: no foundation bridge support, separate manifest.
        proposal=out/"proposal40.bin"
        with proposal.open("wb") as f:
            for y in range(-side//2,side//2):
                for x in range(-side//2,side//2):
                    f.write(struct.pack("<QQqqQ",1,0x123456789abcdef0,x,y,(x+y)%7))
        (out/"proposal40-manifest.json").write_text(json.dumps({"id":"proposal40-synthetic-v1","sha256":sha(proposal),
             "record_bytes":40,"records":side*side,"source":"engine PR800 world_generation.cpp:1666-1675",
             "real_stream_capture":False},indent=2))
        dest=out/"fixed-proposal40.csv";capture([exe,"--fixed","proposal40",proposal],dest);paths.append(dest)
        raw=out/"structured-proposal40.csv"
        capture([exe,"--structured","proposal40",proposal],raw)
        structured["proposal40/synthetic"]=analyze_structured(raw,proposal,"proposal40")
        (out/"structured-summary.json").write_text(json.dumps(structured,indent=2))
        capture([exe,"--equality"],out/"exact-equality.csv")
        (out/"fixed-summary.json").write_text(json.dumps(fixed_summary(paths),indent=2))
        capture([exe,"--coord-table"],out/"coord-table.csv")
        scenarios=[(128,16,1),(128,32,1),(128,64,1),(512,32,0)]
        if a.profile in ("hosted","full"):
            scenarios += [(512,16,1),(512,32,1),(512,64,1),(2048,32,1),(8192,32,0)]
        spatial=[]
        for s,l,d in scenarios:
            dest=out/f"spatial-{s}-{l}-{d}.csv";capture([exe,"--spatial",s,l,d],dest);spatial.append(dest)
        (out/"spatial-summary.json").write_text(json.dumps(spatial_summary(spatial),indent=2))
        # Intrusive phase clocks: separate runs; never substitute for unprofiled wall time.
        for s,l,d in ([(128,32,1)] if a.profile=="smoke" else [(512,32,1),(2048,32,1),(8192,32,0)]):
            capture([exe,"--spatial-profile",s,l,d],out/f"profiled-spatial-{s}-{l}-{d}.csv")
        metadata["elapsed_seconds"]=time.time()-start
        metadata["status"]="EXECUTED; quality screen flags require review; HOLD"
        (out/"metadata.json").write_text(json.dumps(metadata,indent=2),encoding="utf-8")
    finally:
        # Always retain partial failures, stderr and custody. No self-hash.
        entries={f.relative_to(out).as_posix():sha(f) for f in sorted(out.rglob("*")) if f.is_file() and f.name!="sha256.json"}
        (out/"sha256.json").write_text(json.dumps(entries,indent=2),encoding="utf-8")


if __name__=="__main__":
    main()

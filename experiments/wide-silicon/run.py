#!/usr/bin/env python3
"""Run isolated research; fresh evidence, bridge provenance, exact byte accounting."""
import argparse,csv,hashlib,json,os,pathlib,platform,statistics,subprocess,sys
from collections import defaultdict
ROOT=pathlib.Path(__file__).resolve().parents[2]
def capture(cmd, out, err=None):
    with out.open("wb") as f:
        if err:
            with err.open("wb") as e: subprocess.run(cmd,stdout=f,stderr=e,check=True,cwd=ROOT)
        else: subprocess.run(cmd,stdout=f,stderr=subprocess.STDOUT,check=True,cwd=ROOT)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--build",required=True,type=pathlib.Path)
    p.add_argument("--out",required=True,type=pathlib.Path)
    p.add_argument("--profile",choices=["quick","full"],default="quick")
    p.add_argument("--tests-only",action="store_true")
    a=p.parse_args()
    build=a.build.resolve();out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
    def exe(name):
        for base in (build/"Release",build):
            for suffix in (".exe",""):
                candidate=base/(name+suffix)
                if candidate.is_file():return candidate
        raise FileNotFoundError(name)
    rev=subprocess.check_output(["git","rev-parse","HEAD"],cwd=ROOT,text=True).strip()
    tree=subprocess.check_output(["git","rev-parse","HEAD^{tree}"],cwd=ROOT,text=True).strip()
    dirty=subprocess.check_output(["git","status","--porcelain","--untracked-files=no"],cwd=ROOT,text=True)
    meta={"schema":"msh-wide-evidence-v1","source":rev,"tree":tree,"tracked_dirty":dirty,
          "os":platform.platform(),"cpu":platform.processor(),"profile":a.profile,
          "seed":0,"workload_seed":20261129,"python":sys.version,"binaries":{},
          "provenance":"hosted illustrative unless explicitly separately owner-qualified"}
    if hasattr(os,"sched_getaffinity"):meta["affinity"]=sorted(os.sched_getaffinity(0))
    for name in ["CMakeCache.txt","compile_commands.json"]:
        f=build/name
        if f.exists():(out/name).write_bytes(f.read_bytes())
    cpuinfo=pathlib.Path("/proc/cpuinfo")
    if cpuinfo.exists():(out/"cpuinfo.txt").write_bytes(cpuinfo.read_bytes())
    meminfo=pathlib.Path("/proc/meminfo")
    if meminfo.exists():(out/"meminfo.txt").write_bytes(meminfo.read_bytes())
    def save(): (out/"metadata.json").write_text(json.dumps(meta,indent=2)+"\n")
    test=exe("wide_test");meta["binaries"]["wide_test"]=sha(test);save()
    capture([str(test)],out/"equivalence.txt")
    if a.tests_only:return
    bench=exe("wide_bench");meta["binaries"]["wide_bench"]=sha(bench);save()
    capture([str(bench),a.profile],out/"fixed-bulk.csv",out/"fixed-bulk.stderr")
    meta["cpu_dispatch_witness"]=(out/"fixed-bulk.stderr").read_text().splitlines()[0];save()
    ops=exe("wide_ops");meta["binaries"]["wide_ops"]=sha(ops);save()
    capture([str(ops)],out/"raw-operations.tsv",out/"raw-operations.stderr")
    seam=ROOT/"integrations/cybersand";fixtures=out/"fixtures";manifest=out/"bridge.json"
    subprocess.run([sys.executable,str(seam/"generate_workloads.py"),"--out",str(fixtures),"--side","16","--seed","42","--kind","coord","--kind","physical-cell","--pattern","blank","--pattern","dense"],check=True)
    subprocess.run([sys.executable,str(seam/"fixture_bridge.py"),"build","--contract",str(seam/"workloads-v1.json"),"--index",str(fixtures/"index.json"),"--root",str(fixtures),"--out",str(manifest)],check=True)
    subprocess.run([sys.executable,str(seam/"fixture_bridge.py"),"verify","--manifest",str(manifest),"--root",str(fixtures)],check=True)
    meta["bridge_sha256"]=sha(manifest);save()
    bridge=json.loads(manifest.read_text())
    assert bridge["schema"]=="MSH-FIXTURE-BRIDGE-V1" and bridge["source_label"]=="synthetic-source-shaped" and bridge["real_stream_capture"] is False
    for i,case in enumerate(bridge["cases"]):
        capture([str(bench),"fixture",str(fixtures/case["file"]),str(case["record_bytes"]),str(case["records"])],out/f"fixture-{i}.csv",out/f"fixture-{i}.stderr")
    groups=defaultdict(list); witnesses=defaultdict(set)
    for f in sorted(out.glob("*.csv")):
        for row in csv.DictReader(f.open()):
            n,c,b,t=map(int,(row["length"],row["calls"],row["bytes"],row["elapsed_ns"]))
            if b!=c*n or c<=0 or t<=0:raise ValueError("invalid accounting")
            k=(f.name,)+tuple(row[x] for x in ("workload","algorithm","implementation","bits","length","stride","working_set_label","batch"))
            groups[k].append((t/c,b/t))
            if row["algorithm"]=="murmur3-x86-32":
                wk=(f.name,row["workload"],row["length"],row["stride"],row["working_set_label"],row["batch"],row["calls"],row["trial"])
                witnesses[wk].add(row["witness"])
    if any(len(v)!=1 for v in witnesses.values()):raise ValueError("Murmur32 timed witness mismatch")
    with (out/"summary.csv").open("w",newline="") as f:
        w=csv.writer(f);w.writerow(["file","workload","algorithm","implementation","bits","length","stride","working_set_label","batch","trials","median_ns_per_key","mad_ns_per_key","median_GBps","min_GBps","max_GBps"])
        for k,rows in sorted(groups.items()):
            ns=[r[0] for r in rows];rates=[r[1] for r in rows];m=statistics.median(ns)
            w.writerow([*k,len(rows),m,statistics.median(abs(x-m) for x in ns),*( [statistics.median(rates),min(rates),max(rates)] if int(k[5]) else ["","",""] )])
    meta["raw_sha256"]={f.name:sha(f) for f in sorted([*out.glob("*.csv"),*out.glob("*.tsv")])};save()
if __name__=="__main__":main()

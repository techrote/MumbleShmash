"""Opt-in external GPL-3.0 suite; default MSH build never acquires it."""
import argparse
import hashlib
import json
from pathlib import Path
import platform
import subprocess
import sys

REV="45f870d737f54254656d8968125aa1aa796c14c1"
TREE="46465fa5d7a187296b79b218a451184e4d7ebb60"
URL="https://github.com/fwojcik/smhasher3.git"
BASELINES={
    "MurmurHash3-32": "1d1e051dbeac0a7f252abb7fc10387702feadbca",
    "MurmurHash3-128": "24348eca1906457f575d0291cef037988911c464",
    "MurmurHash3-128.int32": "8bed96145824dc608d09725b929fb10671a6119a",
    "FNV-1a-64": "026321af2a6dc6ed4d3a0c347b221df418d16c40",
    "XXH3-64": "cde1e53e6c698c40ca4151884b5e41144190dbb4",
    "XXH3-128": "5d08e987c565c03203d4394d379f8d2bdbc6451f",
}
def git(src,*args):
    return subprocess.check_output(["git","-C",str(src),*args],text=True).strip()
def check(src):
    if git(src,"rev-parse","HEAD")!=REV or git(src,"rev-parse","HEAD^{tree}")!=TREE:
        raise RuntimeError("SMHasher3 revision/tree mismatch")
    if git(src,"status","--porcelain","--untracked-files=all"):
        raise RuntimeError("SMHasher3 source must be clean; use separate build dir")
def write(path,data):
    path.write_text(json.dumps(data,indent=2,sort_keys=True)+"\n",encoding="utf-8")
def logged(cmd,path,timeout):
    try:
        with path.open("wb") as f:
            p=subprocess.run(cmd,stdout=f,stderr=subprocess.STDOUT,timeout=timeout)
        return p.returncode
    except subprocess.TimeoutExpired:
        return None
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--source",required=True,help="external checkout")
    p.add_argument("--build",required=True);p.add_argument("--out",required=True)
    p.add_argument("--acquire",action="store_true");p.add_argument("--build-suite",action="store_true")
    p.add_argument("--copy-archive",action="store_true",help="optional local copy of archived upstream raw reports")
    p.add_argument("--mode",choices=["smoke","full","extended"],default="smoke")
    p.add_argument("--seed",type=int,default=0);p.add_argument("--randseed",type=int,default=20261129)
    p.add_argument("--ncpu",type=int,default=2);p.add_argument("--timeout",type=int,default=21600)
    p.add_argument("--hash",action="append",choices=sorted(BASELINES))
    a=p.parse_args()
    if not 0<=a.seed<=2**31-1 or not 0<=a.randseed<=2**31-1 or a.ncpu<1 or a.timeout<1:
        p.error("UNSUPPORTED_PARAMETER: cross-platform strtol seed range is 0..2147483647; worker/timeout positive")
    src,build,out=[Path(x).resolve() for x in (a.source,a.build,a.out)]
    if src==build or src in build.parents or src==out or src in out.parents:
        p.error("build and evidence must be outside external checkout")
    if out.exists() and any(out.iterdir()):p.error("use an empty evidence directory; no overwrite")
    out.mkdir(parents=True,exist_ok=True)
    evidence=dict(schema="msh-quality-evidence-v1",campaign="external-smhasher3-"+a.mode,
                  revision=REV,tree=TREE,platform=platform.platform(),python=sys.version,
                  seed=a.seed,randseed=a.randseed,ncpu=a.ncpu,timeout_seconds=a.timeout,
                  source_url=URL,results={},disposition="HOLD")
    def save():write(out/"campaign.json",evidence)
    def step(name,cmd,timeout=1800):
        evidence[name]={"command":cmd,"log":name+".log","status":"NOT_RUN"};save()
        rc=logged(cmd,out/(name+".log"),timeout)
        evidence[name].update(returncode=rc,status="PASS" if rc==0 else "TIMEOUT" if rc is None else "ERROR")
        save()
        if rc!=0:raise RuntimeError(f"{name}: {rc}; see log")
    save()
    try:
        if a.acquire and not src.exists():
            src.parent.mkdir(parents=True,exist_ok=True)
            step("clone",["git","init",str(src)])
            step("remote",["git","-C",str(src),"remote","add","origin",URL])
            step("fetch",["git","-C",str(src),"fetch","--depth","1","origin",REV])
            step("checkout",["git","-C",str(src),"-c","core.autocrlf=false","checkout","--detach",REV])
        check(src)
        # Use Git objects, not checkout newline conversions, for archived evidence.
        archive=out/"upstream-archived"
        if a.copy_archive:archive.mkdir()
        evidence["archived_reports"]={}
        for name,expected in BASELINES.items():
            rel="results/raw/"+name+".txt"
            actual=git(src,"rev-parse",REV+":"+rel)
            if actual!=expected:raise RuntimeError(f"archive blob mismatch: {name}")
            evidence["archived_reports"][name]=dict(path=rel,blob=actual,url=f"https://github.com/fwojcik/smhasher3/blob/{REV}/{rel}")
            if a.copy_archive:
                (archive/(name+".txt")).write_bytes(subprocess.check_output(["git","-C",str(src),"cat-file","blob",expected]))
        save()
        if a.build_suite:
            step("configure",["cmake","-S",str(src),"-B",str(build),"-DCMAKE_BUILD_TYPE=Release","-DCMAKE_POLICY_VERSION_MINIMUM=3.5"])
            step("build",["cmake","--build",str(build),"--config","Release","--parallel",str(a.ncpu)],3600)
        candidates=[build/"SMHasher3",build/"SMHasher3.exe",build/"Release"/"SMHasher3.exe",build/"Release"/"SMHasher3"]
        exe=next((x for x in candidates if x.is_file()),None)
        if exe is None:raise RuntimeError("SMHasher3 executable missing")
        evidence["binary_sha256"]=hashlib.sha256(exe.read_bytes()).hexdigest()
        if (build/"CMakeCache.txt").exists():
            (out/"CMakeCache.txt").write_bytes((build/"CMakeCache.txt").read_bytes())
        for flag in ["version","listnames","tests"]:
            step(flag,[str(exe),"--"+flag],60)
        available={line.strip().casefold() for line in (out/"listnames.log").read_text(errors="replace").splitlines()}
        for name in a.hash or BASELINES:
            if name.casefold() not in available:
                evidence["results"][name]={"status":"UNAVAILABLE","reason":"not present in --listnames"}
                save();continue
            args=[str(exe),name,"--exit-code-on-failure","--force-summary",f"--ncpu={a.ncpu}",f"--seed={a.seed}",f"--randseed={a.randseed}"]
            args+=["--test=Sanity"] if a.mode=="smoke" else ["--notest=Speed,Hashmap"]
            if a.mode=="extended":args+=["--extra"]
            log=out/(name+".log")
            evidence["results"][name]=dict(status="NOT_RUN",command=args,log=log.name);save()
            rc=logged(args,log,a.timeout)
            data=log.read_bytes()
            complete=b"Verification value is " in data and b"Overall result:" in data
            status=("PASS" if rc==0 and complete else "FAIL" if rc==99 and complete
                    else "TIMEOUT" if rc is None else "ERROR")
            evidence["results"][name].update(status=status,returncode=rc,log_sha256=hashlib.sha256(data).hexdigest(),
                                               warning_markers=data.count(b"WARN"),failure_markers=data.count(b"FAIL"))
            print(name,status,flush=True);save()
        check(src)
        return 0 if all(x["status"] in ("PASS","FAIL") for x in evidence["results"].values()) else 2
    except Exception as e:
        evidence["blocker"]=str(e);save();print(str(e),file=sys.stderr);return 2
if __name__=="__main__":sys.exit(main())

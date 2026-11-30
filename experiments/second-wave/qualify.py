#!/usr/bin/env python3
"""Bounded integrated correctness gates; no historical performance claim."""
import argparse, hashlib, json, os, pathlib, platform, re, subprocess, sys
ROOT = pathlib.Path(__file__).resolve().parents[2]
def git(*a):
    return subprocess.check_output(["git", *a], cwd=ROOT, text=True).strip()
def sha(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
def require(v, msg):
    if not v:
        raise RuntimeError(msg)
def normalized(p):
    return p.read_text(encoding="utf-8").splitlines()
def parity(left, right):
    for name in ("wide-canonical.txt", "fixed.txt", "evolution/safety.csv", "novel-witnesses.json",
                 "spatial/canonical.txt", "spatial/bridge-parity.json", "spatial/trace-manifests.json"):
        require(normalized(left/name)==normalized(right/name), "canonical divergence: "+name)
    for p in (left,right):
        receipt=json.loads((p/"receipt.json").read_text())
        require(receipt["result"]=="PASS", "incomplete host")
    a,b=(json.loads((p/"receipt.json").read_text()) for p in (left,right))
    require(a["source"]==b["source"] and a["tree"]==b["tree"], "source mismatch")
    print("PASS exact-source cross-platform deterministic parity")
def qualify(out, mode, expected):
    require(git("rev-parse","HEAD")==expected, "wrong checkout")
    require(not git("status","--porcelain","--untracked-files=no"),"dirty tracked files")
    out=out.resolve()
    out.mkdir(parents=True,exist_ok=False)
    receipt={"source":expected,"tree":git("rev-parse","HEAD^{tree}"),"platform":platform.platform(),
             "mode":mode,"gates":{},"result":"HOLD","binary_sha256":{},
             "external_optional":{"full_historical_timing":"NOT_RUN","extended_smhasher":"NOT_RUN",
             "owner_physical":"NOT_RUN","real_engine_capture":"NOT_RUN"}}
    def save():
        (out/"receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
    def run(name, args, log=None, env=None):
        receipt["gates"][name]="NOT_RUN";save()
        dest=out/(log or name+".log")
        dest.parent.mkdir(parents=True,exist_ok=True)
        with dest.open("wb") as f:
            rc=subprocess.run([str(x) for x in args],cwd=ROOT,stdout=f,stderr=subprocess.STDOUT,env=env).returncode
        receipt["gates"][name]="PASS" if rc==0 else ("UNSUPPORTED" if rc==77 else "FAIL");save()
        require(rc==0, name+" failed or skipped, rc="+str(rc))
        return dest
    def py(name, script, *args):
        return run(name,[sys.executable,ROOT/script,*args])
    def build(name, source, target, flags=()):
        b=out/("build-"+name)
        opts=["-DCMAKE_BUILD_TYPE=Release","-DBUILD_TESTING=ON"]
        if os.name=="nt":
            opts+=["-A","x64"]
        run(name+"-configure",["cmake","-S",ROOT/source,"-B",b,*opts,*flags])
        run(name+"-build",["cmake","--build",b,"--config","Release","--target",target,"--parallel","2"])
        exe=b/target
        if os.name=="nt":
            exe=b/"Release"/(target+".exe")
        require(exe.is_file(),"missing executable: "+str(exe))
        receipt["binary_sha256"][name]=sha(exe);save()
        return exe,b
    try:
        py("portfolio","experiments/second-wave/check_portfolio.py")
        if mode=="native":
            ref,_=build("reference",".","msh_reference_smoke")
            run("reference-digest",[ref])
            baseline,_=build("baseline","benchmarks","msh_bench")
            run("baseline-known-answers",[baseline,"--check"])
            run("baseline-inventory",[baseline,"--inventory"])
            py("corpus","qualification/test_corpus.py")
            py("fixture-generator","integrations/cybersand/generate_workloads.py","--selftest")
            py("fixture-bridge","integrations/cybersand/test_fixture_bridge.py")
        else:
            require(os.name!="nt","portable sanitizer requires Unix Clang")
            receipt["gates"]["reference-baseline-corpus-fixture"]="NOT_RUN: native matrix covers these"
        san=mode=="portable"
        clang=["-DCMAKE_C_COMPILER=clang","-DCMAKE_CXX_COMPILER=clang++"] if san else []
        wide,_=build("wide","experiments/wide-silicon","wide_test",[*clang,*(["-DWIDE_SANITIZE=ON","-DWIDE_DISABLE_X86=ON"] if san else [])])
        w=run("wide-parity",[wide]).read_text()
        match=re.search(r"canonical (\d+);",w)
        require(match and "native PASS" in w,"missing wide parity witness")
        (out/"wide-canonical.txt").write_text(match.group(1)+"\n")
        expected_isa="SKIP" if san else "PASS"
        if "AVX2 "+expected_isa not in w:
            receipt["gates"]["wide-isa"]="UNSUPPORTED" if not san else "FAIL";save()
            raise RuntimeError("wrong/missing wide ISA witness")
        receipt["gates"]["wide-isa"]="PASS"
        evo,_=build("evo","experiments/evolution-128","evo_lab",[*clang,*(["-DEVO_SANITIZE=ON","-DEVO_DISABLE_X86=ON"] if san else [])])
        ev=run("evolution-parity",[evo,"--test"]).read_text()
        if ("AVX2="+("0" if san else "1")) not in ev:
            receipt["gates"]["evolution-isa"]="UNSUPPORTED" if not san else "FAIL";save()
            raise RuntimeError("wrong/missing evolution ISA witness")
        receipt["gates"]["evolution-isa"]="PASS"
        py("evolution-safety","experiments/evolution-128/quality.py","--exe",evo,"--out",out/"evolution","--safety-only")
        q=json.loads((out/"evolution/quality.json").read_text())
        require(q["safety"]["status"]=="PASS" and q["safety"]["cases"]==1440,"incomplete safety corpus")
        py("old-collision-witnesses","experiments/evolution-128/review.py","--exe",evo,"--out",out/"old-review")
        py("novel-structural-witnesses","experiments/second-wave/witnesses.py",evo,out/"novel-witnesses.json")
        fixed,_=build("fixed","experiments/fixed-spatial","msh_fixed_spatial",[*clang,*(["-DMSH_FS_SANITIZE=ON"] if san else [])])
        f=run("fixed-witness",[fixed,"--test"],"fixed.txt").read_text()
        require("known-negative-coordinate-collision,9b1bb2a193629d82" in f and "PASS" in f,"fixed negative witness missing")
        spatial,sb=build("spatial","experiments/spatial-002","msh_spatial_002",[*clang,*(["-DMSH_S2_SANITIZE=ON"] if san else [])])
        if san:
            run("spatial-sanitized-contract",[spatial,"--test"])
        else:
            py("spatial-smoke","experiments/spatial-002/run.py","run","--exe",spatial,"--build",sb,"--out",out/"spatial","--profile","smoke")
            require("PASS spatial002 deterministic contracts" in (out/"spatial/canonical.txt").read_text(),"missing spatial witness")
            require(json.loads((out/"spatial/summary.json").read_text())["matched_holdout_groups"]>0,"missing holdout groups")
        receipt["result"]="PASS"
    except BaseException as exc:
        receipt["result"]="HOLD"
        receipt["error"]=str(exc)
        raise
    finally:
        save()
if __name__=="__main__":
    p=argparse.ArgumentParser()
    sub=p.add_subparsers(dest="cmd",required=True)
    q=sub.add_parser("run");q.add_argument("--out",type=pathlib.Path,required=True);q.add_argument("--mode",choices=["native","portable"],required=True);q.add_argument("--expected",required=True)
    q=sub.add_parser("parity");q.add_argument("linux",type=pathlib.Path);q.add_argument("windows",type=pathlib.Path)
    a=p.parse_args()
    if a.cmd=="run": qualify(a.out,a.mode,a.expected)
    else: parity(a.linux,a.windows)

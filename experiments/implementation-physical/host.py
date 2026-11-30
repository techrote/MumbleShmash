#!/usr/bin/env python3
"""Source-matched hosted gates, provenance, fixture custody and bounded smoke."""
import argparse,hashlib,json,os,pathlib,platform,shutil,subprocess,sys
P=pathlib.Path
ROOT=P(__file__).resolve().parents[2]
HERE=P(__file__).resolve().parent
def sha(p):
    h=hashlib.sha256()
    with p.open("rb") as f:
        for b in iter(lambda:f.read(1048576),b""):h.update(b)
    return h.hexdigest()
def git(*a):return subprocess.check_output(["git",*a],cwd=ROOT,text=True).strip()
def run(args,stdout,stderr=None):
    print("RUN",*[str(x) for x in args],flush=True)
    if stderr is None:
        with stdout.open("wb") as f:subprocess.run([str(x) for x in args],cwd=ROOT,stdout=f,stderr=subprocess.STDOUT,check=True)
    else:
        with stdout.open("wb") as f,stderr.open("wb") as e:subprocess.run([str(x) for x in args],cwd=ROOT,stdout=f,stderr=e,check=True)
def fixtures(dest):
    args=[sys.executable,ROOT/"integrations/cybersand/generate_workloads.py","--out",dest,"--side","64","--seed","560037"]
    for k in ("state-cell","content-cell","physical-cell","inertial-cell"):args+=["--kind",k]
    for p in ("dense","thermal"):args+=["--pattern",p]
    subprocess.run([str(x) for x in args],check=True,cwd=ROOT)
    manifest=json.loads((dest/"index.json").read_text())
    assert manifest["synthetic"] and len(manifest["cases"])==8
    for c in manifest["cases"]:
        f=dest/c["file"];assert sha(f)==c["sha256"] and f.stat().st_size==c["bytes"]==c["records"]*c["record_bytes"]
def main():
    p=argparse.ArgumentParser();p.add_argument("--build",type=P,required=True);p.add_argument("--out",type=P,required=True);p.add_argument("--expected",required=True);p.add_argument("--portable",action="store_true");p.add_argument("--deps",type=P);a=p.parse_args()
    build=a.build.resolve();out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
    exe=build/("Release/msh_physical.exe" if os.name=="nt" else "msh_physical")
    result={"source":git("rev-parse","HEAD"),"tree":git("rev-parse","HEAD^{tree}"),"expected":a.expected,"result":"HOLD","gates":{},"owner_physical":"NOT_RUN","actual_non_avx2_hardware":"NOT_RUN","hosted":True,"platform":platform.platform(),"processor":platform.processor(),"python":sys.version,"working_set_residency":"NOT_VERIFIED","hardware_counters":"NOT_RUN","temperature":"NOT_RUN","affinity":str(sorted(os.sched_getaffinity(0))) if hasattr(os,"sched_getaffinity") else "NOT_RUN"}
    def save():(out/"receipt.json").write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
    def gate(name,args,dest=None,stderr=None):
        result["gates"][name]="NOT_RUN";save()
        try:run(args,out/(dest or name+".log"),out/stderr if stderr else None)
        except BaseException:
            result["gates"][name]="FAIL";save();raise
        result["gates"][name]="PASS";save()
    try:
        assert result["source"]==a.expected and not git("status","--porcelain","--untracked-files=no")
        prereg=json.loads((HERE/"PREREGISTRATION.json").read_text())["predecessor"]
        assert git("rev-parse",prereg["application"]+"^{tree}")==prereg["tree"]
        assert git("rev-parse",prereg["documentation"]+"^{tree}")==prereg["doc_tree"]
        subprocess.run(["git","merge-base","--is-ancestor",prereg["documentation"],"HEAD"],cwd=ROOT,check=True)
        gate("frozen-portfolio",[sys.executable,ROOT/"experiments/second-wave/check_portfolio.py"])
        assert exe.is_file()
        result["binary_sha256"]=sha(exe);result["exe"]=str(exe)
        info=build/"physical-build-Release.txt";assert info.is_file()
        shutil.copy2(info,out/info.name);shutil.copy2(build/"CMakeCache.txt",out/"CMakeCache.txt")
        if (build/"compile_commands.json").is_file():shutil.copy2(build/"compile_commands.json",out/"compile_commands.json")
        else:
            for path in build.rglob("*.vcxproj"):
                shutil.copy2(path,out/path.name)
        info_lines=dict(l.split("=",1) for l in info.read_text().splitlines() if "=" in l)
        compiler=P(info_lines["compiler"]);assert compiler.is_file()
        result["compiler_sha256"]=sha(compiler)
        result["compiler_path"]=str(compiler)
        result["configuration_sha256"]=sha(info)
        result["preregistration_sha256"]=sha(HERE/"PREREGISTRATION.json")
        prereg_blob=subprocess.check_output(["git","show","HEAD:experiments/implementation-physical/PREREGISTRATION.json"],cwd=ROOT)
        assert (HERE/"PREREGISTRATION.json").read_bytes().replace(b"\r\n",b"\n")==prereg_blob
        result["preregistration_git_blob_sha256"]=hashlib.sha256(prereg_blob).hexdigest()
        result["xxhash"]="NOT_RUN"
        if a.deps:
            header=a.deps.resolve()/"xxhash/xxhash.h"
            result["xxhash"]={"pin":"e626a72bc2321cd320e953a0ccf1584cad60f363","header_sha256":sha(header)}
        save()
        gate("probe",[exe,"--probe"],"probe.txt","probe.stderr")
        gate("correctness",[exe,"--test"],"correctness.txt","correctness.stderr")
        if a.portable:
            assert "GUARDED_DIRECT_SYMBOL_INVOCATION=NOT_RUN_NO_ISA_OBJECT" in (out/"probe.txt").read_text()
            result["gates"]["hosted-timing"]="NOT_RUN_SANITIZER"
        else:
            if os.name=="nt":
                dumpbin=compiler.parent/"dumpbin.exe";assert dumpbin.is_file()
                gate("dependencies",[dumpbin,"/DEPENDENTS",exe],"dependencies.txt")
                objects=[x for x in build.rglob("avx2.obj") if x.is_file()]
                assert len(objects)==2,objects
                for i,obj in enumerate(sorted(objects)):
                    gate(f"disassembly-{i}",[dumpbin,"/DISASM",obj],f"avx2-{i}.txt")
            else:
                gate("dependencies",["ldd",exe],"dependencies.txt")
                objects=list(build.rglob("avx2.cpp.o"));assert len(objects)==2
                for i,obj in enumerate(sorted(objects)):
                    gate(f"disassembly-{i}",["objdump","-d","-C",obj],f"avx2-{i}.txt")
            for i in range(2):
                dis=(out/f"avx2-{i}.txt").read_text(errors="replace").lower()
                assert "vpmulld" in dis and "ymm" in dis,"AVX2 object instruction witness absent"
            result["gates"]["instruction-object-witness"]="PASS";save()
            fixtures(out/"fixtures")
            gate("bench-smoke",[exe,"--bench","--smoke","--fixtures",out/"fixtures"],"raw.csv","raw.stderr")
            gate("canonical-smoke",[exe,"--spatial","--smoke"],"spatial.csv","spatial.stderr")
            gate("component-smoke",[exe,"--components","--smoke"],"components.csv","components.stderr")
            gate("reduction",[sys.executable,HERE/"reduce.py",out,"--smoke","--fixtures"])
        result["result"]="PASS"
    except BaseException as e:
        result["error"]=str(e);raise
    finally:save()
if __name__=="__main__":main()

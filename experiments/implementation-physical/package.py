#!/usr/bin/env python3
"""Assemble exact-source native Windows package; no installer or hidden Python dependency."""
import argparse,hashlib,json,pathlib,shutil,subprocess,zipfile
P=pathlib.Path
HERE=P(__file__).resolve().parent
ROOT=HERE.parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def git(*a):return subprocess.check_output(["git",*a],cwd=ROOT,text=True).strip()
def main():
    p=argparse.ArgumentParser();p.add_argument("--build",type=P,required=True);p.add_argument("--host",type=P,required=True);p.add_argument("--deps",type=P,required=True);p.add_argument("--out",type=P,required=True);a=p.parse_args()
    out=a.out.resolve();out.mkdir(parents=True,exist_ok=False)
    stage=out/"stage";stage.mkdir()
    host=a.host.resolve();build=a.build.resolve();deps=a.deps.resolve()
    rec=json.loads((host/"receipt.json").read_text())
    assert rec["result"]=="PASS" and rec["source"]==git("rev-parse","HEAD") and rec["tree"]==git("rev-parse","HEAD^{tree}")
    exe=build/"Release/msh_physical.exe"
    assert sha(exe)==rec["binary_sha256"]
    shutil.copy2(exe,stage/exe.name);shutil.copy2(host/"receipt.json",stage/"build-receipt.json")
    for name in ("Run-Evaluator.ps1","Run-Evaluator.cmd","README.md","PREREGISTRATION.json","reduce.py"):
        shutil.copy2(HERE/name,stage/name)
    shutil.copytree(host/"fixtures",stage/"fixtures")
    for name in ("physical-build-Release.txt","CMakeCache.txt","dependencies.txt","avx2-0.txt","avx2-1.txt","probe.txt","correctness.txt","reduction.json"):
        shutil.copy2(host/name,stage/("hosted-"+name))
    for project in host.glob("*.vcxproj"):shutil.copy2(project,stage/project.name)
    subprocess.run(["git","archive","--format=zip","-o",str(stage/"source.zip"),rec["source"],"experiments/implementation-physical","experiments/wide-silicon","experiments/evolution-128","experiments/spatial-002","experiments/fixed-spatial","upstream/murmur3","benchmarks","integrations/cybersand"],cwd=ROOT,check=True)
    x=stage/"dependency-xxhash";x.mkdir()
    for name in ("xxhash.h","LICENSE"):shutil.copy2(deps/"xxhash"/name,x/name)
    assert sha(x/"xxhash.h")==rec["xxhash"]["header_sha256"]
    files=[{"path":f.relative_to(stage).as_posix(),"bytes":f.stat().st_size,"sha256":sha(f)} for f in sorted(stage.rglob("*")) if f.is_file()]
    m={"schema":"msh-physical-package-v1","source":rec["source"],"tree":rec["tree"],"exe_sha256":rec["binary_sha256"],"compiler_sha256":rec["compiler_sha256"],"configuration_sha256":rec["configuration_sha256"],"dependency":rec["xxhash"],"files":files}
    (stage/"manifest.json").write_text(json.dumps(m,indent=2)+"\n",encoding="utf-8")
    archive=out/("MumbleShmash-Physical-Windows-x64-"+rec["source"][:12]+".zip")
    with zipfile.ZipFile(archive,"w",zipfile.ZIP_DEFLATED) as z:
        for f in sorted(stage.rglob("*")):
            if f.is_file():z.write(f,f.relative_to(stage).as_posix())
    (out/"SHA256SUMS.txt").write_text(f"{sha(archive)}  {archive.name}\n",encoding="ascii")
    print("PACKAGE",archive,sha(archive),rec["binary_sha256"])
if __name__=="__main__":main()

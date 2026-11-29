#!/usr/bin/env python3
"""Disposable, pinned external suite; logs only, no linked binary redistribution."""
import argparse,hashlib,json,pathlib,subprocess,sys
from reference import IDS,WIDTHS,reference
HERE=pathlib.Path(__file__).resolve().parent
REV="45f870d737f54254656d8968125aa1aa796c14c1"
TREE="46465fa5d7a187296b79b218a451184e4d7ebb60"
NAMES=("MSH-Classic-Independent128-v1","MSH-Classic-Stripe32-v1","MSH-Classic-Single64-v1","MSH-Lite-Xor64-v1")
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def git(p,*args):return subprocess.check_output(["git","-C",str(p),*args],text=True).strip()
def main():
    p=argparse.ArgumentParser()
    for name in ("source","build","out"):p.add_argument("--"+name,type=pathlib.Path,required=True)
    p.add_argument("--mode",choices=["bounded","full","extended"],default="bounded")
    p.add_argument("--timeout",type=int,default=120)
    p.add_argument("--seed",type=int,default=0)
    a=p.parse_args();src,build,out=map(pathlib.Path.resolve,(a.source,a.build,a.out))
    if any(x.exists() for x in (src,build,out)):raise ValueError("use new independent directories")
    out.mkdir(parents=True);src.mkdir(parents=True)
    report={"schema":"msh-classic-external-v1","suite_commit":REV,"suite_tree":TREE,"candidate_source":git(HERE,"rev-parse","HEAD"),
            "candidate_tree":git(HERE,"rev-parse","HEAD^{tree}"),"mode":a.mode,"seed":a.seed,"randseed":20261129,"disposition":"HOLD","steps":{},"results":{}}
    def save():(out/"campaign.json").write_text(json.dumps(report,indent=2)+"\n")
    def step(name,args,timeout=1200):
        log=out/(name+".log")
        report["steps"][name]={"argv":list(map(str,args)),"status":"NOT_RUN"};save()
        try:
            with log.open("wb") as f:rc=subprocess.run(args,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
        except subprocess.TimeoutExpired:rc=None
        report["steps"][name].update(rc=rc,log_sha256=sha(log),status="PASS" if rc==0 else "TIMEOUT" if rc is None else "ERROR");save()
        if rc!=0:raise RuntimeError(name+" failed")
    save()
    step("init",["git","-C",str(src),"init"])
    step("fetch",["git","-C",str(src),"fetch","--depth=1","https://github.com/fwojcik/smhasher3.git",REV])
    step("checkout",["git","-C",str(src),"checkout","--detach","FETCH_HEAD"])
    if git(src,"rev-parse","HEAD")!=REV or git(src,"rev-parse","HEAD^{tree}")!=TREE or git(src,"status","--porcelain"):
        raise ValueError("external pin or cleanliness mismatch")
    # C++20 separately compiled C ABI. The C++11 framework receives canonical bytes only.
    obj=out/"candidate.o";lib=out/"libcandidate.a"
    step("compile-candidate",["c++","-std=c++20","-O3","-c",str(HERE/"smhasher_abi.cpp"),"-o",str(obj)])
    step("archive-candidate",["ar","rcs",str(lib),str(obj)])
    report["candidate_library_sha256"]=sha(lib)
    vectors=[];lines=['#include "Platform.h"','#include "Hashlib.h"',
        'extern "C" void msh_classic_abi(unsigned,const void*,size_t,uint64_t,void*);',
        'REGISTER_FAMILY(msh_classic_local, $.src_status = HashFamilyInfo::SRC_UNKNOWN);']
    for i,(name,w) in enumerate(zip(NAMES,WIDTHS)):
        stream=b"".join(bytes.fromhex(reference(bytes(range(j)),256-j)[i]) for j in range(256))
        v=int.from_bytes(bytes.fromhex(reference(stream,0)[i])[:4],"little")
        if not v:raise ValueError("zero verification requires review")
        vectors.append({"id":IDS[i],"suite_name":name,"verification":f"{v:08x}"})
        token=name.replace("-","_")
        lines.extend([f"static void candidate{i}(const void* p,size_t n,seed_t s,void* out) {{msh_classic_abi({i},p,n,uint64_t(s),out);}}",
            f'REGISTER_HASH({token}, $.desc = "Experimental Murmur-derived candidate HOLD",',
            '  $.hash_flags = FLAG_HASH_SMALL_SEED | FLAG_HASH_ENDIAN_INDEPENDENT,',
            '  $.impl_flags = FLAG_IMPL_CANONICAL_BOTH,',
            f'  $.bits = {w}, $.verification_LE = 0x{v:08x}, $.verification_BE = 0x{v:08x},',
            f'  $.hashfn_native = candidate{i}, $.hashfn_bswap = candidate{i});'])
    adapter=src/"hashes/msh_classic_local.cpp";adapter.write_text("\n".join(lines)+"\n")
    hs=src/"hashes/Hashsrc.cmake";s=hs.read_text();anchor="set(HASH_SRC_FILES\n"
    if s.count(anchor)!=1:raise ValueError("external source list drift")
    hs.write_text(s.replace(anchor,anchor+"  hashes/msh_classic_local.cpp\n"))
    cm=src/"CMakeLists.txt"
    with cm.open("a") as f:f.write('\ntarget_link_libraries(SMHasher3 "'+lib.as_posix()+'")\n')
    report["verification"]=vectors
    (out/"adapter.cpp.txt").write_bytes(adapter.read_bytes())
    (out/"external.diff").write_text(git(src,"diff","HEAD")+"\n")
    report["adapter_sha256"]=sha(adapter);report["patch_sha256"]=sha(out/"external.diff");save()
    step("configure",["cmake","-S",str(src),"-B",str(build),"-DCMAKE_BUILD_TYPE=Release","-DCMAKE_POLICY_VERSION_MINIMUM=3.5"])
    step("build",["cmake","--build",str(build),"--parallel","2"],1800)
    exe=build/"SMHasher3";report["suite_binary_sha256"]=sha(exe)
    (out/"CMakeCache.txt").write_bytes((build/"CMakeCache.txt").read_bytes())
    for flag in ("version","listnames","tests"):step(flag,[str(exe),"--"+flag],60)
    names={x.casefold() for x in (out/"listnames.log").read_text().splitlines()}
    for name in NAMES:
        if name.casefold() not in names:raise ValueError("candidate not registered: "+name)
        tests=["--test=Sanity","--test=Zeroes","--test=Cyclic"] if a.mode=="bounded" else ["--notest=Speed,Hashmap"]
        if a.mode=="extended":tests.append("--extra")
        # Run bounded tests separately so timeout on one does not suppress others.
        for test in tests:
            args=[str(exe),name,"--exit-code-on-failure","--force-summary","--ncpu=2",f"--seed={a.seed}","--randseed=20261129",test]
            key=name+"-"+test.split("=")[-1];log=out/(key+".log")
            try:
                with log.open("wb") as f:rc=subprocess.run(args,stdout=f,stderr=subprocess.STDOUT,timeout=a.timeout).returncode
            except subprocess.TimeoutExpired:rc=None
            complete=b"Verification value " in log.read_bytes()
            status="TIMEOUT" if rc is None else "FAIL" if rc==99 and complete else "PASS" if rc==0 and complete else "ERROR"
            report["results"][key]={"argv":args,"returncode":rc,"status":status,"log_sha256":sha(log)};save()
            print(key,status,flush=True)
    obj.unlink();lib.unlink()
    if any(x["status"]=="ERROR" for x in report["results"].values()):raise RuntimeError("external harness error")
if __name__=="__main__":main()

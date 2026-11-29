#!/usr/bin/env python3
"""Capture one immutable evidence directory, including failures and raw records."""
import argparse
import csv
import datetime
import hashlib
import json
import os
import pathlib
import platform
import shutil
import subprocess
import sys
import uuid
from summarize import summarize

def capture_command(cmd):
    try:
        p = subprocess.run(cmd, capture_output=True, text=True, errors="replace")
        return {"argv": list(map(str,cmd)), "returncode": p.returncode, "stdout": p.stdout, "stderr": p.stderr}
    except OSError as e:
        return {"argv": list(map(str,cmd)), "error": str(e)}

def sha_witness(exe, build, output):
    # The pinned block routine has no software branch and is always reached
    # for the padded final block; a passing KAT plus its actual disassembly
    # witnesses the direct instruction path (not a sampled library dispatch).
    with open(output/"inventory.csv",newline="",encoding="utf-8") as f:
        entry=next((r for r in csv.DictReader(f) if r["algorithm"]=="sha256-sha-ni-direct"),None)
    if not entry or entry["status"]!="available":
        return {"status":"unavailable","reason":entry["reason"] if entry else "not registered"}
    candidates=[]
    if sys.platform.startswith("linux"):
        if shutil.which("objdump"):
            candidates.append(["objdump","-d","--disassemble=sha256_process_x86",str(exe)])
        if shutil.which("llvm-objdump"):
            candidates.append(["llvm-objdump","-d","--disassemble-symbols=sha256_process_x86",str(exe)])
    for obj in build.rglob("*"):
        if obj.is_file() and obj.name.lower() in ("sha256-x86.c.o","sha256-x86.obj","sha256-x86.c.obj"):
            for tool in ("llvm-objdump","objdump"):
                if shutil.which(tool): candidates.append([tool,"-d",str(obj)])
    attempts=[]
    for cmd in candidates:
        result=capture_command(cmd)
        dis=result.get("stdout","")
        ok=result.get("returncode")==0 and all(s in dis.lower() for s in ("sha256rnds2","sha256msg1","sha256msg2"))
        attempts.append({"argv":cmd,"returncode":result.get("returncode"),"found":ok,"stderr":result.get("stderr","")})
        if ok:
            (output/"sha-ni-disassembly.txt").write_text(dis,encoding="utf-8")
            return {"status":"verified-direct-path","witness":"KAT plus pinned direct compression routine and disassembly","attempts":attempts}
    return {"status":"not-disassembled","reason":"no suitable disassembler or instruction witness","attempts":attempts}

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--exe", required=True, type=pathlib.Path)
    p.add_argument("--build-dir", required=True, type=pathlib.Path)
    p.add_argument("--output", required=True, type=pathlib.Path)
    p.add_argument("--profile", choices=("smoke","quick","full"), default="quick")
    a = p.parse_args()
    exe = a.exe.resolve()
    a.output.mkdir(parents=True, exist_ok=False)
    repo = pathlib.Path(__file__).resolve().parent.parent
    commands = {
        "git_head": ["git","-C",str(repo),"rev-parse","HEAD"],
        "git_status": ["git","-C",str(repo),"status","--porcelain"],
        "git_diff": ["git","-C",str(repo),"diff","HEAD","--stat"],
        "reference_blobs": ["git","-C",str(repo),"ls-tree","HEAD","upstream/murmur3/MurmurHash3.cpp","upstream/murmur3/MurmurHash3.h"],
    }
    if sys.platform.startswith("linux"):
        commands.update(cpu=["lscpu","--json"], mem=["cat","/proc/meminfo"],
                        cpuinfo=["cat","/proc/cpuinfo"])
    elif sys.platform=="win32":
        commands.update(cpu=["powershell","-NoProfile","-Command",
                             "Get-CimInstance Win32_Processor | ConvertTo-Json -Depth 3"],
                        mem=["powershell","-NoProfile","-Command",
                             "Get-CimInstance Win32_ComputerSystem | Select-Object TotalPhysicalMemory | ConvertTo-Json"])
    elif sys.platform=="darwin":
        commands.update(cpu=["sysctl","-a"], mem=["sysctl","hw.memsize"])
    # Copy configuration/compile command evidence (no environment secrets).
    for pattern in ("build-info-*.txt","CMakeCache.txt","compile_commands.json","msh_bench.vcxproj","msh_bench_legacy.vcxproj"):
        for src in a.build_dir.glob(pattern):
            if src.is_file(): shutil.copyfile(src,a.output/src.name)
    meta = {
        "schema": "msh-baseline-001-v1",
        "run_id": str(uuid.uuid4()),
        "utc_start": datetime.datetime.now(datetime.timezone.utc).isoformat(),
        "profile": a.profile, "platform": platform.platform(), "machine": platform.machine(),
        "cpu_logical_count": os.cpu_count(), "processor": platform.processor(),
        "affinity": sorted(os.sched_getaffinity(0)) if hasattr(os,"sched_getaffinity") else "unqueried",
        "affinity_policy": "inherited; no pinning by harness",
        "timer": "C++ steady_clock; nanoseconds; no cycle counter",
        "workers": 1, "input_distribution": "splitmix64 LE bytes; fixed seed in every raw row",
        "binary_sha256": hashlib.sha256(exe.read_bytes()).hexdigest(),
        "binary_path": str(exe),
        "commands": {name:capture_command(cmd) for name,cmd in commands.items()},
        "dispatch_environment": {k:os.getenv(k) for k in ("OPENSSL_ia32cap","OPENSSL_armcap","OPENSSL_CONF")},
        "ci": {k:os.getenv(k) for k in ("GITHUB_SHA","GITHUB_RUN_ID","GITHUB_RUN_ATTEMPT","RUNNER_OS","RUNNER_ARCH")},
        "execution": {},
    }
    def save():
        (a.output/"metadata.json").write_text(json.dumps(meta,indent=2),encoding="utf-8")
    save()
    for name,arg in (("inventory","--inventory"),("known_answers","--check"),("raw","--"+a.profile)):
        info=capture_command([str(exe),arg])
        meta["execution"][name]={k:v for k,v in info.items() if k not in ("stdout","stderr")}
        (a.output/(name+(".txt" if name=="known_answers" else ".csv"))).write_text(info.get("stdout",""),encoding="utf-8")
        (a.output/(name+".stderr.txt")).write_text(info.get("stderr",info.get("error","")),encoding="utf-8")
        save()
        if info.get("returncode")!=0:
            print(info.get("stderr",info.get("error","")),file=sys.stderr)
            raise SystemExit(f"{name} failed; evidence retained in {a.output}")
        if name=="known_answers":
            meta["sha_ni_instruction_witness"]=sha_witness(exe,a.build_dir,a.output)
            save()
    summarize(a.output/"raw.csv",a.output/"summary.csv")
    meta["utc_finish"]=datetime.datetime.now(datetime.timezone.utc).isoformat()
    save()
    print(a.output/"summary.csv")
if __name__=="__main__":
    main()

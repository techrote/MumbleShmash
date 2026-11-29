#!/usr/bin/env python3
"""Check complete raw coverage and print a compact, explicitly non-physical report."""
import argparse
import csv
import json
import pathlib
from collections import defaultdict

def rows(path):
    with open(path,newline="",encoding="utf-8") as f: return list(csv.DictReader(f))

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("evidence",type=pathlib.Path)
    a=p.parse_args()
    inv=rows(a.evidence/"inventory.csv")
    raw=rows(a.evidence/"raw.csv")
    summary=rows(a.evidence/"summary.csv")
    if not raw: raise ValueError("no raw rows")
    by_id={r["algorithm"]:r for r in inv}
    if len(by_id)!=len(inv): raise ValueError("duplicate algorithm")
    if {r["algorithm"] for r in raw} != set(by_id): raise ValueError("missing algorithm")
    profile=raw[0]["profile"]
    trials={"smoke":3,"quick":5,"full":7}[profile]
    required={0,1,2,4,8,12,16,24,32,64,128,256,512,4096}
    groups=defaultdict(set)
    cases_by_alg=defaultdict(set)
    orders=defaultdict(set)
    for r in raw:
        alg=by_id[r["algorithm"]]
        c=(r["mode"],int(r["length"]),int(r["offset"]),int(r["working_set_bytes"]))
        case=(r["algorithm"],*c)
        trial=int(r["trial"]); order=int(r["order"])
        if trial in groups[case] or order in orders[trial]: raise ValueError("duplicate trial or order")
        groups[case].add(trial); orders[trial].add(order); cases_by_alg[r["algorithm"]].add(c)
        expected="unavailable" if alg["status"]=="unavailable" else (
            "unsupported_alignment" if c[2]%int(alg["alignment"]) else "ok")
        if r["status"]!=expected: raise ValueError(f"wrong status {case}")
        if r["bits"]!=alg["bits"]: raise ValueError("width mismatch")
        if expected=="ok":
            if int(r["elapsed_ns"])<=0 or not r["witness"] or int(r["warm_calls"])<=0:
                raise ValueError("bad measurement")
        elif r["elapsed_ns"] or r["witness"] or r["warm_calls"]!="0":
            raise ValueError("missing result must not be a numeric estimate")
    for case,ts in groups.items():
        if ts!=set(range(trials)): raise ValueError(f"incomplete trials {case}")
    first=next(iter(cases_by_alg.values()))
    for alg,cs in cases_by_alg.items():
        if cs!=first: raise ValueError(f"incomplete case coverage {alg}")
        for mode in ("dependent","independent"):
            if not required.issubset({n for m,n,o,w in cs if m==mode and o==0}):
                raise ValueError("missing lengths")
        if not {"bulk-small","bulk-large"}.issubset({m for m,n,o,w in cs}):
            raise ValueError("missing bulk case")
    meta=json.loads((a.evidence/"metadata.json").read_text(encoding="utf-8"))
    witness=meta.get("sha_ni_instruction_witness",{})
    print("SHA-NI instruction witness:",witness.get("status","missing"))
    if by_id.get("sha256-sha-ni-direct",{}).get("status")=="available" and meta["platform"].startswith("Linux") and witness.get("status")!="verified-direct-path":
        raise ValueError("Linux SHA-NI direct instruction witness missing")
    print(f"Coverage PASS: {len(raw)} raw rows; {len(first)} cases/ID; {trials} trials; {profile}")
    print("Inventory (unavailable is not failure):")
    for r in inv: print(f"  {r['algorithm']} {r['bits']} bits: {r['status']} | {r['dispatch']} | {r['reason']}")
    print("Illustrative environment-specific samples; hosted results are NOT owner qualification.")
    print("algorithm,bits,mode,length,working_set_bytes,median_ns/hash,MAD_ns/hash,median_GB/s_decimal")
    for r in summary:
        n=int(r["length"])
        if r["status"]!="ok" or r["offset"]!="0": continue
        if not (r["mode"].startswith("bulk") or n in (8,32,512)): continue
        rate=r["median_bytes_per_s"]
        print(",".join([r[k] for k in ("algorithm","bits","mode","length","working_set_bytes")]
                       +[f"{float(r['median_ns_per_hash']):.3f}",f"{float(r['mad_ns_per_hash']):.3f}",
                         f"{float(rate)/1e9:.3f}" if rate else ""]))
if __name__=="__main__":
    main()

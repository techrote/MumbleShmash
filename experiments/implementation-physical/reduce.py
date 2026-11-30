#!/usr/bin/env python3
"""Independent reduction of raw repeated trials; fail closed on incomplete or mismatched matrix."""
import argparse,csv,json,math,random,statistics as st
from pathlib import Path

def require(ok,message):
    if not ok: raise ValueError(message)

def cases(smoke,fixtures):
    if smoke:
        result={"smoke-fixed","smoke-mixed-four","smoke-dependent","smoke-cold"}
        if fixtures: result.add("synthetic-state-cell-dense")
        return result
    result={f"fixed-{n}" for n in list(range(8,41))+[4095,4096,4097]}
    result|={f"offset-{n}-{o}" for n in (8,16,23,32,40,4096) for o in (1,3,7,15,31)}
    result|={f"batch-{n}-{b}" for n in (8,16,23,32,40,4096) for b in (1,2,3,4,5,6,7,8,9,16)}
    result|={f"footprint-{n}-{size}-{mode}" for n in (16,32,4096) for size in (16384,262144,8388608,67108864) for mode in ("warm","cold") if size!=16384 or mode=="cold"}
    result|={f"mixed-{m}-{b}" for m in (1,2) for b in (8,16)}
    result|={f"single-buffer-{n}" for n in (4096,1048576,8388608)}
    result|={f"dependent-{n}" for n in (16,4096)}
    require(fixtures,"full run requires fixtures")
    result|={f"synthetic-{k}-{p}" for k in ("state-cell","content-cell","physical-cell","inertial-cell") for p in ("dense","thermal")}
    return result

def arms(case,bits,xx):
    out={"portable","original-aligned-copy"}
    dep="dependent" in case
    if not dep and not case.startswith("single-buffer"):
        out|={"interleave8","staged8","direct8","masked8"}
        if bits==128: out.add("interleave4")
        if "mixed" in case: out.add("grouped-direct8")
    if xx and not dep: out.add("XXH32" if bits==32 else "XXH3-128")
    return out

def quantile(v,p):
    v=sorted(v);i=(len(v)-1)*p;j=int(i);return v[j]+(v[min(j+1,len(v)-1)]-v[j])*(i-j)

def paired(base,arm):
    v=[b/a for b,a in zip(base,arm)]
    r=random.Random(560037)
    ci=None
    if len(v)>=7:
        boot=[st.median(r.choices(v,k=len(v))) for _ in range(4000)]
        ci=[quantile(boot,.025),quantile(boot,.975)]
    return {"n":len(v),"median_speed_ratio":st.median(v),"min_ratio":min(v),"max_ratio":max(v),"paired_bootstrap_median_95pct_descriptive":ci,"slower_trials":sum(x<1 for x in v)}

def read(p):
    with p.open(newline="",encoding="utf-8-sig") as f:return list(csv.DictReader(f))

def reduce(out,smoke,fixtures):
    n=2 if smoke else 7
    probe=(out/"probe.txt").read_text(encoding="utf-8-sig")
    xx="XXHASH_PIN=" in probe
    groups={}
    for row in read(out/"raw.csv"):
        case=row["case"];bits=int(row["bits"]);t=int(row["trial"]);a=row["arm"]
        require(bits in (32,128) and 0<=t<n and int(row["ns"])>0,"invalid trial")
        g=groups.setdefault((case,bits),{}).setdefault(t,{})
        require(a not in g,"duplicate trial");g[a]=row
    expected={(c,w) for c in cases(smoke,fixtures) for w in (32,128)}
    require(set(groups)==expected,"missing/extra workload/width")
    report=[]
    for (case,bits),g in sorted(groups.items()):
        names=arms(case,bits,xx);require(set(g)==set(range(n)),f"trial count {case}")
        for t,m in g.items():
            require(set(m)==names,f"arm set {case} {bits}")
            require(set(int(x["order"]) for x in m.values())==set(range(len(names))),"order not a permutation")
            ref=m["portable"]
            for a,x in m.items():
                for key in ("records","logical_bytes","input_storage_bytes","length_metadata_bytes","stride","offset","batch","passes","output_bytes","cold_attempt"):
                    require(x[key]==ref[key],f"denominator drift {case}/{key}")
                if not a.startswith("XXH"):require(x["checksum"]==ref["checksum"],f"digest parity {case}/{a}")
        base=[int(g[t]["portable"]["ns"]) for t in range(n)]
        for a in sorted(names):
            rows=[g[t][a] for t in range(n)]
            times=[int(x["ns"]) for x in rows]
            normalized=[int(x["ns"])/(int(x["records"])*int(x["passes"])) for x in rows]
            item={"case":case,"bits":bits,"arm":a,"median_ns_per_record":st.median(normalized),"p10_ns_per_record":quantile(normalized,.1),"p90_ns_per_record":quantile(normalized,.9),"working_set_bytes":int(rows[0]["input_storage_bytes"]),"batch":int(rows[0]["batch"]),"full_groups8":int(rows[0]["full_groups8"]),"scalar_tail_records":int(rows[0]["scalar_tail_records"]),"scratch_lower_bound":max(int(x["scratch_lower_bound"]) for x in rows),"avx2_eligible_groups":int(rows[0]["avx2_eligible_groups"]),"paired_vs_portable":paired(base,times)}
            item["decision"]="HOLD: actual callsite suitability and owner hardware evidence required"
            if a in ("direct8","grouped-direct8") and not item["avx2_eligible_groups"]:item["decision"]="HOLD: no eligible AVX2 groups in this case"
            if a.startswith("XXH"):item["decision"]="unrelated same-width control; not historical digest parity"
            report.append(item)
    sg={}
    for x in read(out/"spatial.csv"):
        key=x["case"];t=int(x["trial"]);a=x["arm"]
        g=sg.setdefault(key,{}).setdefault(t,{})
        require(a not in g and int(x["ns"])>0,"spatial duplicate or timer");g[a]=x
    expected_sp={"canonical-256-1"} if smoke else {f"canonical-{s}-{o}" for s in (256,512) for o in (0,1,2)}
    require(set(sg)==expected_sp,"spatial matrix")
    spatial=[]
    for case,g in sorted(sg.items()):
        require(set(g)==set(range(n)),"spatial trial count")
        for t,m in g.items():
            require(set(m)=={"old-full","packed-full"} and set(int(x["order"]) for x in m.values())=={0,1},"spatial arms/order")
            for k in ("bytes","records","root_lo","root_hi"):require(m["old-full"][k]==m["packed-full"][k],"spatial denominator or parity")
        b=[int(g[t]["old-full"]["ns"]) for t in range(n)]
        a=[int(g[t]["packed-full"]["ns"]) for t in range(n)]
        spatial.append({"case":case,"old_median_ns":st.median(b),"packed_median_ns":st.median(a),"paired":paired(b,a),"decision":"HOLD: full traversal, not isolated encoding or engine performance"})
    comp={}
    for x in read(out/"components.csv"):
        key=(x["case"],int(x["bits"]));t=int(x["trial"]);a=x["arm"]
        g=comp.setdefault(key,{}).setdefault(t,{})
        require(a not in g and int(x["profile_total_ns"])>0,"component duplicate or timer");g[a]=x
    expected_comp={"component-mixed-1-8"} if smoke else {f"component-fixed-{n}" for n in (8,16,32,40)}|{f"component-mixed-{m}-{b}" for m in (1,2) for b in (8,16)}
    require(set(comp)=={(c,w) for c in expected_comp for w in (32,128)},"component matrix")
    component=[]
    fields=("profile_total_ns","grouping_ns","gather_allocation_ns","hash_dispatch_with_tails_ns","scatter_ns","output_fold_ns")
    for (case,bits),g in sorted(comp.items()):
        names={"interleave8","staged8","direct8","masked8"}
        if "mixed" in case:names.add("grouped-direct8")
        require(set(g)==set(range(n)),"component trial count")
        for t,m in g.items():
            require(set(m)==names and len({x["checksum"] for x in m.values()})==1,"component arm/checksum")
            require(set(int(x["order"]) for x in m.values())==set(range(len(names))),"component order")
            for k in ("records","logical_bytes","batch"):require(len({x[k] for x in m.values()})==1,"component denominator")
        for a in sorted(names):
            component.append({"case":case,"bits":bits,"arm":a,"medians_ns":{f:st.median(int(g[t][a][f]) for t in range(n)) for f in fields},"interpretation":"instrumented component observation; includes timer overhead; do not subtract from E2E medians"})
    result={"status":"PASS reduction completeness and same-case denominators; no physical admission","profile":"smoke" if smoke else "full","trials":n,"candidate_admission":"HOLD","source_shaped":"synthetic only","working_set_residency":"NOT_VERIFIED","rows":report,"spatial":spatial,"components":component}
    (out/"reduction.json").write_text(json.dumps(result,indent=2)+"\n",encoding="utf-8")
    print("PASS",len(report),"hash arm/case strata,",len(spatial),"canonical strata")
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("out",type=Path);p.add_argument("--smoke",action="store_true");p.add_argument("--fixtures",action="store_true");a=p.parse_args();reduce(a.out,a.smoke,a.fixtures)

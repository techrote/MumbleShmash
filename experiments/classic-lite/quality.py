#!/usr/bin/env python3
"""Bounded preregistered screen. Execution success is NOT quality admission."""
import argparse,collections,hashlib,json,math,pathlib,platform,random,subprocess
from reference import IDS,WIDTHS,reference
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def batch(exe,out,name,records,oracle=False):
    request=out/(name+".inputs.txt");response=out/(name+".digests.csv")
    with request.open("w",encoding="ascii",newline="\n") as f:
        for seed,off,key in records:f.write(f"{seed} {off} {key.hex() or '-'}\n")
    with request.open("rb") as inp,response.open("wb") as dest,(out/(name+".stderr.txt")).open("wb") as err:
        rc=subprocess.run([str(exe),"--batch"],stdin=inp,stdout=dest,stderr=err).returncode
    if rc:raise RuntimeError(f"{name} driver failed {rc}; evidence retained")
    rows=[line.split(",") for line in response.read_text(encoding="ascii").splitlines()]
    if len(rows)!=len(records):raise ValueError("row count mismatch")
    for row,(seed,off,key) in zip(rows,records):
        if len(row)!=4 or any(len(h)!=w//4 for h,w in zip(row,WIDTHS)):
            raise ValueError("digest width mismatch")
        if oracle and row!=reference(key,seed):raise ValueError(f"oracle mismatch {seed} {off} {key.hex()}")
    return rows
def pair_collision(values):
    counts=collections.Counter(values)
    return sum(c*(c-1)//2 for c in counts.values()),max(counts.values(),default=0)
def safety(exe,out):
    rng=random.Random(0x4b41545341464501)
    rec=[]
    for seed in (0,1,0xffffffff,0x80000000):
        for n in list(range(66))+[127,128,129,255,256,257,511,512,513,4095,4096,4097]:
            key=bytes((i*197+73)&255 for i in range(n))
            for off in range(16):rec.append((seed,off,key))
        for _ in range(128):
            n=rng.randrange(1025);key=rng.randbytes(n)
            rec.append((seed,rng.randrange(16),key))
        rec.extend((seed,0,k) for k in (b"",b"hello",b"\xff",bytes(range(32))))
    batch(exe,out,"safety",rec,oracle=True)
    p=subprocess.run([str(exe),"--filter-test"],capture_output=True,text=True)
    (out/"filter.txt").write_text(p.stdout+p.stderr)
    if p.returncode:raise RuntimeError("filter regression")
    return {"oracle_cases":len(rec),"offsets":"0..15; exact allocation end; null empty","status":"PASS","filter":"forced and real collisions rejected by canonical equality"}
def avalanche(exe,out,phase):
    seed0,prefix=(0x434c415353494301,0x43) if phase=="training" else (0x484f4c444f555401,0x48)
    rng=random.Random(seed0);records=[];strata=[];n=4096
    for length in (16,32,64):
        # A distinct pair base set per seed/length; prefix separates phases.
        for seed in (0,1,0xffffffff):
            start=len(records)
            for i in range(n):
                k=bytearray(rng.randbytes(length));k[0]=prefix;k[1]&=254;k[2:6]=i.to_bytes(4,"little")
                records.append((seed,0,bytes(k)));k[1]^=1;records.append((seed,0,bytes(k)))
            strata.append((length,seed,start))
    rows=batch(exe,out,phase,records)
    m=sum(WIDTHS)*9;limit=math.sqrt(math.log(2*m/.01)/(2*n));results=[]
    for length,seed,start in strata:
        for j,(ident,width) in enumerate(zip(IDS,WIDTHS)):
            counts=[0]*width;hist=[0]*(width+1);joint=[0]*(width-1)
            for i in range(start,start+2*n,2):
                d=int.from_bytes(bytes.fromhex(rows[i][j]),"little")^int.from_bytes(bytes.fromhex(rows[i+1][j]),"little")
                hist[d.bit_count()]+=1
                z=d
                while z:
                    bit=(z&-z).bit_length()-1;counts[bit]+=1;z&=z-1
                z=d&(d>>1)
                while z:
                    bit=(z&-z).bit_length()-1;joint[bit]+=1;z&=z-1
            deviations=[abs(c/n-.5) for c in counts]
            flags=[i for i,d in enumerate(deviations) if d>limit]
            results.append({"id":ident,"length":length,"seed":seed,"pairs":n,"flip_counts":counts,
                "hamming_histogram":hist,"adjacent_joint_counts":joint,"max_deviation":max(deviations),
                "flagged_output_bits":flags,"status":"WARN" if flags else "NO_EXCURSION_AT_BOUNDED_POWER"})
    return {"phase":phase,"recipe_seed":hex(seed0),"prefix":prefix,"m":m,"alpha":.01,"half_width":limit,
        "caveat":"ideal random-function null; deterministic corpus; descriptive joint counts, not full BIC","strata":results}
def structured(exe,out):
    groups=[]
    for length in (8,16,32,64):
        seq=[i.to_bytes(4,"little")+bytes(length-4) for i in range(1024)]
        sparse=[(1<<i).to_bytes(length,"little") for i in range(length*8)]
        repeated=[bytes([i])*length for i in range(256)]
        perm=[]
        if length>=16:
            for i in range(1,257):
                a=i.to_bytes(8,"little");b=(i+1024).to_bytes(8,"little");z=bytes(length-16)
                perm.extend((a+b+z,b+a+z))
        for label,keys in (("sequential",seq),("sparse",sparse),("repeated",repeated),("word-permutation",perm)):
            if keys:groups.append((length,label,sorted(set(keys))))
    rec=[];strata=[]
    for length,label,keys in groups:
        for seed in (0,1,0xffffffff):
            start=len(rec);rec.extend((seed,0,k) for k in keys);strata.append((length,label,seed,start,len(keys)))
    rows=batch(exe,out,"structured",rec)
    reports=[]
    for length,label,seed,start,n in strata:
        for j,(ident,w) in enumerate(zip(IDS,WIDTHS)):
            values=rows[start:start+n]
            hashes=[row[j] for row in values]
            pairs,maxmult=pair_collision(hashes);expected=n*(n-1)/(2*2**w)
            buckets=[0]*256
            for h in hashes:buckets[int(h[:2],16)]+=1
            reports.append({"id":ident,"length":length,"family":label,"seed":seed,"distinct_inputs":n,
                "colliding_pairs":pairs,"max_multiplicity":maxmult,"expected_uniform_pairs":expected,
                "markov_upper_if_observed":min(1,expected/pairs) if pairs else None,
                "low8_buckets":buckets,"status":"FAIL" if pairs and w>=64 else "DESCRIPTIVE"})
    # Same messages at distinct seeds; preserve Hamming differences.
    seed_diffs=[]
    for idx in range(0,len(strata),3):
        l,label,s,start,n=strata[idx];_,_,_,start1,_=strata[idx+1];_,_,_,start2,_=strata[idx+2]
        for j,(ident,w) in enumerate(zip(IDS,WIDTHS)):
            for other,seed in ((start1,1),(start2,0xffffffff)):
                hist=[0]*(w+1)
                for i in range(n):hist[(int(rows[start+i][j],16)^int(rows[other+i][j],16)).bit_count()]+=1
                seed_diffs.append({"id":ident,"length":l,"family":label,"seed_pair":[0,seed],"hist":hist})
    return {"collision_strata":reports,"seed_differences":seed_diffs}
def main():
    p=argparse.ArgumentParser();p.add_argument("--exe",type=pathlib.Path,required=True)
    p.add_argument("--out",type=pathlib.Path,required=True);p.add_argument("--safety-only",action="store_true")
    a=p.parse_args();exe=a.exe.resolve();a.out.mkdir(parents=True,exist_ok=False)
    root=pathlib.Path(__file__).resolve().parents[2]
    def git(arg):return subprocess.check_output(["git","-C",str(root),"rev-parse",arg],text=True).strip()
    report={"schema":"msh-classic-bounded-v1","source":git("HEAD"),"tree":git("HEAD^{tree}"),
            "binary_sha256":sha(exe),"platform":platform.platform(),"disposition":"HOLD"}
    def save():
        report["evidence"]={f.name:sha(f) for f in sorted(a.out.iterdir()) if f.is_file() and f.name!="report.json"}
        (a.out/"report.json").write_text(json.dumps(report,indent=2)+"\n")
    try:
        report["safety"]=safety(exe,a.out);save()
        if not a.safety_only:
            report["training"]=avalanche(exe,a.out,"training");save()
            report["structured"]=structured(exe,a.out);save()
            report["holdout"]=avalanche(exe,a.out,"holdout");save()
            for ident in IDS:
                flags=sum(len(s["flagged_output_bits"]) for phase in ("training","holdout") for s in report[phase]["strata"] if s["id"]==ident)
                collisions=sum(s["colliding_pairs"] for s in report["structured"]["collision_strata"] if s["id"]==ident)
                failures=sum(s["status"]=="FAIL" for s in report["structured"]["collision_strata"] if s["id"]==ident)
                print(f"{ident}: flagged bits={flags}; structured pairs={collisions}; material strata={failures}; HOLD")
            print("NO WINNER / no promotion: bounded screen only; full external candidate campaigns and owner timing not run")
    except Exception as e:
        report["execution_error"]=repr(e);save();raise
    save()
if __name__=="__main__":main()

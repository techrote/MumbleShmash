#!/usr/bin/env python3
import argparse,collections,csv,hashlib,itertools,json,math,pathlib,random,subprocess
from reference import IDS,reference
HERE=pathlib.Path(__file__).resolve().parent
SEEDS=(0,1,0xffffffff)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def git(*a):return subprocess.check_output(["git","-C",str(HERE),*a],text=True).strip()
def execute(exe,records):
    p=subprocess.run([str(exe),"--digest"],input="".join(f"{s} {k.hex() or '-'}\n" for s,k in records),text=True,capture_output=True,check=True)
    rows=[line.split() for line in p.stdout.splitlines()]
    if len(rows)!=len(records) or any(len(r)!=4 or any(len(x)!=32 for x in r) for r in rows):raise ValueError("digest stream framing")
    return rows
def raw(out,name,records,rows):
    with (out/(name+".csv")).open("w",newline="") as f:
        w=csv.writer(f,lineterminator="\n");w.writerow(["seed","key","x86-128","x64-128",*IDS])
        w.writerows((s,k.hex(),*r) for (s,k),r in zip(records,rows))
def main():
    p=argparse.ArgumentParser();p.add_argument("--exe",type=pathlib.Path,required=True);p.add_argument("--out",type=pathlib.Path,required=True);p.add_argument("--safety-only",action="store_true");a=p.parse_args();exe=a.exe.resolve();out=a.out
    out.mkdir(parents=True,exist_ok=False);rng=random.Random(0x128002)
    meta={"source":git("rev-parse","HEAD"),"tree":git("rev-parse","HEAD^{tree}"),"binary_sha256":sha(exe),"disposition":"HOLD","family":9216,"alpha":.01,"n":4096,"training_seed":"0x128002","holdout_seed":"0x928002","external":"separate campaign","results":[]}
    def save():(out/"quality.json").write_text(json.dumps(meta,indent=2)+"\n")
    save()
    def training_key(n):
        k=bytearray(rng.randbytes(n))
        if n>=2:k[1]=0x27
        return bytes(k)
    records=[(s,training_key(n)) for s in (*SEEDS,0x80000000) for n in (*range(258),512,1024,4096)]
    records += [(s,k) for s in SEEDS for n in range(66) for k in (bytes(n),bytes([255])*n)]
    rows=execute(exe,records);raw(out,"safety",records,rows)
    for (s,k),r in zip(records,rows):
        if reference(k,s)!=r[2:]:raise ValueError("novel oracle mismatch")
    meta["safety"]={"status":"PASS","cases":len(records),"sha256":sha(out/"safety.csv")};save()
    if a.safety_only:return
    rng=random.Random(0x928002);n=4096;m=9216;bound=math.sqrt(math.log(2*m/.01)/(2*n))
    for size,seed,which in itertools.product((8,16,23,32,38,40),SEEDS,(0,1)):
        rec=[];seen=set();pos=0 if which==0 else size-1;bit=1 if which==0 else 128
        while len(rec)<2*n:
            k=bytearray(rng.randbytes(size));k[1]=0xd7;k[pos]&=255^bit
            first=bytes(k);k[pos]^=bit;second=bytes(k)
            if first in seen or second in seen:continue
            seen.update((first,second));rec.extend(((seed,first),(seed,second)))
        name=f"holdout-{size}-{seed}-{which}";r=execute(exe,rec);raw(out,name,rec,r)
        for i,id in enumerate(IDS,2):
            diffs=[int(x[i],16)^int(y[i],16) for x,y in zip(r[::2],r[1::2])]
            cols=[int.from_bytes(bytes((v>>b)&1 for v in diffs),"little") for b in range(128)]
            counts=[c.bit_count() for c in cols];hist=collections.Counter(v.bit_count() for v in diffs)
            maximum=(0.0,0,1)
            for x in range(128):
                for y in range(x+1,128):
                    cov=abs((cols[x]&cols[y]).bit_count()/n-counts[x]*counts[y]/(n*n))
                    if cov>maximum[0]:maximum=(cov,x,y)
            low=collections.Counter(int.from_bytes(bytes.fromhex(x[i])[:1],"little") for x in r)
            flags=[b for b,c in enumerate(counts) if abs(c/n-.5)>bound]
            meta["results"].append({"id":id,"stratum":name,"count":n,"halfwidth":bound,"flips":counts,"flagged_bits":flags,"bic_max_abs_covariance":maximum,"hamming":dict(hist),"low8":dict(low),"zero_differences":hist.get(0,0),"raw_sha256":sha(out/(name+".csv")),"status":"HOLD" if flags or hist.get(0,0) else "PASS"})
        save()
    # Structured, non-IID; count only distinct keys, retain both words and raw evidence.
    for seed in SEEDS:
        cases={}
        cases["zeros"]=[bytes(n) for n in range(4096)]
        cases["repeated"]=[bytes([v])*n for v in range(256) for n in (8,16,23,32,38,40,64)]
        cases["periodic"]=[i.to_bytes(4,"little")*k for i in range(1024) for k in (2,4,8)]
        cases["sparse"]=[(1<<b).to_bytes(40,"little") for b in range(320)]
        cases["permutation"]=[b"".join(i.to_bytes(4,"little") for i in perm) for perm in itertools.permutations(range(6))]
        for w in range(4):
            cases[f"fixed-other64-lane-{w}"]=[bytes(w*8)+i.to_bytes(8,"little")+bytes((3-w)*8) for i in range(4096)]
        for w in range(8):
            cases[f"fixed-other32-lane-{w}"]=[bytes(w*4)+i.to_bytes(4,"little")+bytes((7-w)*4) for i in range(1024)]
        for label,keys in cases.items():
            rec=[(seed,k) for k in sorted(set(keys))];name=f"structured-{seed}-{label}";r=execute(exe,rec);raw(out,name,rec,r)
            for i,id in enumerate(IDS,2):
                counts=collections.Counter(x[i] for x in r);pairs=sum(c*(c-1)//2 for c in counts.values())
                meta["results"].append({"id":id,"stratum":name,"distinct":len(rec),"pairs":pairs,"raw_sha256":sha(out/(name+".csv")),"status":"FAIL" if pairs else "PASS"})
            save()
    # Separate seed population, not IID. Detect exact seed-insensitive collisions.
    for k in (b"",bytes(16),bytes(range(32)),bytes([255])*40):
        rec=[(i,k) for i in range(4096)]+[(1<<b,k) for b in range(12,32)]
        name="seed-"+str(len(k));r=execute(exe,rec);raw(out,name,rec,r)
        for i,id in enumerate(IDS,2):
            c=collections.Counter(row[i] for row in r);pairs=sum(v*(v-1)//2 for v in c.values())
            meta["results"].append({"id":id,"stratum":name,"pairs":pairs,"status":"FAIL" if pairs else "PASS","raw_sha256":sha(out/(name+".csv"))})
        save()
    print("quality completion, not admission:",dict(collections.Counter(x["status"] for x in meta["results"])))
if __name__=="__main__":main()

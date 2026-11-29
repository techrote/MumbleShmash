"""Baseline-only structured evidence, not candidate admission or SMHasher3."""
import argparse
from collections import Counter, defaultdict
import hashlib
import json
import math
import platform
from pathlib import Path
import subprocess
import corpus

IDS={"murmur3-x86-32":32,"murmur3-x86-128":128,"murmur3-x64-128":128,"fnv1a64-unseeded":64}
# Fixed confirmatory family: 3 seeded Murmur variants at 3 seeds, unseeded FNV once.
M=3*(32+128+128)+64
ALPHA=0.01
def dump(path,obj):
    Path(path).write_bytes((json.dumps(obj,sort_keys=True,indent=2,allow_nan=False)+"\n").encode("utf-8"))
def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def query(exe,alg,requests):
    payload="".join(f"{s} {o} {k.hex() or '-'}\n" for s,o,k in requests).encode("ascii")
    result=subprocess.run([str(Path(exe).resolve()),alg],input=payload,capture_output=True,timeout=180)
    if result.returncode!=0:
        raise RuntimeError(f"{alg} driver rc={result.returncode}: {result.stderr.decode(errors='replace')}")
    if result.stderr:
        raise RuntimeError(f"{alg} unexpected stderr: {result.stderr.decode(errors='replace')}")
    lines=result.stdout.decode("ascii").splitlines()
    if len(lines)!=len(requests) or any(len(x)!=IDS[alg]//4 or any(c not in "0123456789abcdef" for c in x) for x in lines):
        raise ValueError("bad driver response")
    return [bytes.fromhex(x) for x in lines]

def kat_and_fuzz(exe,original,alg):
    # Immutable KATs for independently published reference smoke plus standard FNV.
    known={
        "murmur3-x86-32":[(b"", "00000000"),(b"hello","47fa8b24")],
        "murmur3-x64-128":[(b"","00"*16),(b"hello","029bbd41b3a7d8cb191dae486a901e5b")],
        "murmur3-x86-128":[(b"","00"*16)],
        "fnv1a64-unseeded":[(b"","25232284e49cf2cb"),(b"hello","0bbdaa8046d830a4")],
    }[alg]
    # FNV hello bytes are little-endian of a430d84680aabd0b.
    for k,expected in known:
        actual=query(exe,alg,[(0,0,k)])[0].hex()
        if actual!=expected:raise AssertionError((alg,k,expected,actual))
    verification=None
    if not alg.startswith("fnv"):
        # Independent SMHasher3 registration verification constants (little endian).
        expected_v={"murmur3-x86-32":0xB0F57EE3,"murmur3-x86-128":0xB3ECE62A,
                    "murmur3-x64-128":0x6384BA69}[alg]
        hashes=query(exe,alg,[(256-i,0,bytes(range(i))) for i in range(256)])
        verification=int.from_bytes(query(exe,alg,[(0,0,b"".join(hashes))])[0][:4],"little")
        if verification!=expected_v:raise AssertionError((alg,verification,expected_v))
    seeds=[0] if alg.startswith("fnv") else corpus.SEEDS
    lengths=list(range(257))+[511,512,513,1023,1024,1025,4096]
    requests=[(s,0,corpus.random_bytes("fuzz",n,n)) for s in seeds for n in lengths]
    expected=query(exe,alg,requests)
    if original and not alg.startswith("fnv"):
        if query(original,alg,requests)!=expected:raise AssertionError("native/portable differential mismatch")
    # Every offset 0..15, including all tails. Exact sized portable allocations.
    offsets=[(s,o,k) for s,_,k in requests for o in range(16)]
    if query(exe,alg,offsets)!=[d for d in expected for _ in range(16)]:
        raise AssertionError("alignment/determinism mismatch")
    return dict(kat=len(known),smhasher3_verification_le=verification,fuzz_inputs=len(requests),offset_checks=len(offsets),
                native_parity_inputs=len(requests) if original and not alg.startswith("fnv") else 0,
                streaming="UNSUPPORTED",accelerated="UNAVAILABLE")

def collision_stats(items,width):
    # Count distinct messages; duplicates with identical digest are not collisions.
    unique={}
    for key,h in items:
        if key in unique and unique[key]!=h:raise AssertionError("non-determinism")
        unique[key]=h
    c=Counter(unique.values());n=len(unique)
    pairs=sum(v*(v-1)//2 for v in c.values())
    expectation=n*(n-1)/(2*2**width)
    buckets=[0]*256
    for h in unique.values():buckets[h[0]]+=1
    return dict(samples=len(items),distinct_inputs=n,duplicate_inputs=len(items)-n,
                collision_pairs=pairs,colliding_digest_groups=sum(v>1 for v in c.values()),
                max_digest_multiplicity=max(c.values(),default=0),expected_random_pairs=expectation,
                excess_pairs_markov_bound=min(1.,expectation/pairs) if pairs else 1.,
                low8_bucket_counts=buckets,low8_max=max(buckets),
                interpretation="descriptive; Markov upper bound under ideal uniform function, not calibrated family p-value")

def avalanche(pairs,width):
    n=len(pairs)
    if n!=4096 or len({k for pair in pairs for k,_ in pair})!=2*n:
        raise ValueError("inference requires 4096 disjoint pairs")
    flips=[];zero=0
    for (a,ha),(b,hb) in pairs:
        if int.from_bytes(a,"little")^int.from_bytes(b,"little")!=1:raise ValueError("not bit0 pair")
        d=int.from_bytes(ha,"little")^int.from_bytes(hb,"little")
        flips.append(d);zero+=not d
    bitplanes=[int.from_bytes(bytes((d>>i)&1 for d in flips),"little") for i in range(width)]
    counts=[p.bit_count() for p in bitplanes]
    effects=[abs(k/n-.5) for k in counts]
    bound=[min(1.,2*math.exp(-2*n*e*e)) for e in effects]
    threshold=math.sqrt(math.log(2*M/ALPHA)/(2*n))
    # Pairwise joint probabilities are descriptive, not independent tests.
    max_cov=0.; worst=None
    for i in range(width):
        for j in range(i):
            cv=abs((bitplanes[i]&bitplanes[j]).bit_count()/n-counts[i]*counts[j]/n**2)
            if cv>max_cov:max_cov=cv;worst=[j,i]
    return dict(n=n,input_bit=0,flip_counts=counts,absolute_bias=effects,
                simultaneous_hoeffding_half_width=threshold,bonferroni_m=M,
                alpha=ALPHA,adjusted_upper_bounds=[min(1.,p*M) for p in bound],
                flagged_bits=[i for i,p in enumerate(bound) if p*M<ALPHA],
                zero_differences=zero,max_pairwise_flip_covariance=max_cov,worst_covariance_bits=worst,
                disposition="EXCURSION_REQUIRES_CONFIRMATION" if any(p*M<ALPHA for p in bound) else "NO_EXCURSION_DETECTED",
                caveat="one input bit/length; ideal random-function null on disjoint deterministic pseudorandom keys; no proof of general avalanche")

def main():
    p=argparse.ArgumentParser();p.add_argument("--portable",required=True);p.add_argument("--original")
    p.add_argument("--corpus",required=True);p.add_argument("--out",required=True)
    p.add_argument("--source",required=True);a=p.parse_args()
    out=Path(a.out);out.mkdir(parents=True,exist_ok=True)
    m,keys=corpus.read(a.corpus)
    report=dict(schema="msh-quality-evidence-v1",campaign="structured-baseline",source=a.source,
                platform=platform.platform(),python=platform.python_version(),corpus=m["schema"],
                corpus_sha256=m["keys_sha256"],manifest_sha256=digest(Path(a.corpus)/"manifest.json"),
                portable_sha256=digest(a.portable),native_sha256=digest(a.original) if a.original else None,
                native_status="EXECUTED" if a.original else "UNAVAILABLE",algorithms={},
                disposition="HOLD",scope="portable adaptation; native differential if supplied; not full qualification")
    with (out/"digests.jsonl").open("w",encoding="utf-8",newline="\n") as raw:
        for alg,width in IDS.items():
            correctness=kat_and_fuzz(a.portable,a.original,alg)
            per_seed={}; seed_zero=None; seed_differentials={}
            for s in ([0] if alg.startswith("fnv") else corpus.SEEDS):
                requests=[(s,0,k) for k in keys]; hashes=query(a.portable,alg,requests)
                if s==0:seed_zero=hashes
                elif seed_zero is not None:
                    distances=[(int.from_bytes(x,"little")^int.from_bytes(y,"little")).bit_count()
                               for x,y in zip(seed_zero,hashes)]
                    seed_differentials[f"0/{s}"]=dict(n=len(distances),zero=distances.count(0),
                        hamming_histogram=dict(Counter(distances)),mean=sum(distances)/len(distances),
                        interpretation="descriptive; duplicate keys retained")
                native_count=0
                if a.original and not alg.startswith("fnv"):
                    native=query(a.original,alg,requests)
                    if native!=hashes:raise AssertionError(f"{alg} seed {s}: native parity mismatch")
                    native_count=len(native)
                families=defaultdict(list);av=defaultdict(dict);structured=defaultdict(dict)
                for r,k,h in zip(m["records"],keys,hashes):
                    raw.write(json.dumps(dict(algorithm=alg,seed=s,id=r["id"],digest_le=h.hex()),sort_keys=True)+"\n")
                    families[r["family"]].append((k,h))
                    if r["family"]=="avalanche-bit0":av[r["relation"]][r["role"]]=(k,h)
                    elif r["relation"]:structured[(r["family"],r["relation"])][r["role"]]=(k,h)
                diffs=defaultdict(list)
                for (fam,_),roles in structured.items():
                    if "base" not in roles:continue
                    k,h=roles["base"]
                    for role,(other,dh) in roles.items():
                        if role=="base" or other==k:continue
                        diffs[f"{fam}/{role}"].append((int.from_bytes(h,"little")^int.from_bytes(dh,"little")).bit_count())
                per_seed[str(s)]=dict(native_parity_inputs=native_count,
                    all_keys=collision_stats(list(zip(keys,hashes)),width),
                    families={f:collision_stats(items,width) for f,items in sorted(families.items())},
                    avalanche=avalanche([(v["base"],v["one-bit"]) for v in av.values()],width),
                    structured_differentials={f:dict(n=len(d),hamming_histogram=dict(Counter(d)),mean=sum(d)/len(d),zero=sum(x==0 for x in d)) for f,d in sorted(diffs.items())})
            report["algorithms"][alg]=dict(width=width,correctness=correctness,seeds=per_seed,seed_differentials=seed_differentials)
    report["digests_sha256"]=digest(out/"digests.jsonl")
    dump(out/"report.json",report)
    print("Structured baseline correctness checks completed; statistical disposition remains HOLD.")
if __name__=="__main__":main()

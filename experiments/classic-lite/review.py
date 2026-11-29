#!/usr/bin/env python3
"""Post-screen adversarial diagnostics, not tuning or a new confirmatory holdout."""
import argparse,hashlib,json,pathlib,subprocess
from reference import IDS,WIDTHS,reference,rol,m1,m32,M64,M32,C1,C2
from quality import batch
def invert_mix(x,a,b,r,w):
    modulus=1<<w
    return (rol((x*pow(b,-1,modulus))%(modulus),w-r,w)*pow(a,-1,modulus))%modulus
def construct(seed,w):
    if w==64:
        mask=M64;mix=m1;rotate=27;affine=0x52dce729;a=C1;b=C2;r=31
    else:
        mask=M32;mix=m32;rotate=13;affine=0xe6546b64;a=0xcc9e2d51;b=0x1b873593;r=15
    step=lambda h,k:(5*rol(h^mix(k),rotate,w)+affine)&mask
    # Choose different first word; solve second word to force the same next state.
    k=invert_mix(step(seed,0)^step(seed,1),a,b,r,w)
    assert step(step(seed,0),0)==step(step(seed,1),k)
    return k
def main():
    p=argparse.ArgumentParser();p.add_argument("--exe",type=pathlib.Path,required=True);p.add_argument("--out",type=pathlib.Path,required=True)
    a=p.parse_args();a.out.mkdir(parents=True,exist_ok=False)
    records=[];cases=[]
    def add(seed,idx,k1,k2,why):
        if k1==k2:raise ValueError("not distinct")
        start=len(records);records.extend(((seed,0,k1),(seed,0,k2)))
        cases.append((idx,start,why))
    for seed in (0,1,0xffffffff):
        k=construct(seed,64).to_bytes(8,"little")
        add(seed,0,bytes(32),b"\x01"+bytes(15)+k+bytes(8),"vary only lane 0 across two blocks; lane 1 fixed")
        add(seed,2,bytes(16),b"\x01"+bytes(7)+k,"invertible single-state recurrence; 64-bit diagnostic")
        k32=construct(seed,32).to_bytes(4,"little")
        add(seed,1,bytes(16),b"\x01"+bytes(7)+k32+bytes(4),"vary only stripe 0; 32-bit diagnostic")
        add(seed,3,bytes(16),b"\x01"+bytes(7)+b"\x01"+bytes(7),"even repetition cancels xor mixer")
    rows=batch(a.exe.resolve(),a.out,"constructed",records,oracle=True)
    witnesses=[]
    for i,start,why in cases:
        seed,_,ka=records[start];_,_,kb=records[start+1]
        da,db=rows[start][i],rows[start+1][i]
        if da!=db:raise ValueError("analytic collision not witnessed")
        witnesses.append({"id":IDS[i],"seed":seed,"first":ka.hex(),"second":kb.hex(),"digest":da,
                         "status":"EXACT_CONSTRUCTED_COLLISION","reason":why})
    # Immutable candidate KATs from the independent model. Not inferred from measured C++.
    kats=[]
    for seed in (0,1,0xffffffff):
        for key in (b"",b"hello",b"\xff",bytes(range(16)),bytes(range(32)),bytes(range(65))):
            kats.append({"seed":seed,"input":key.hex(),"digests":dict(zip(IDS,reference(key,seed)))})
    (a.out/"review.json").write_text(json.dumps({"classification":"post-screen adversarial review, not IID statistical evidence",
        "source":subprocess.check_output(["git","rev-parse","HEAD"],text=True).strip(),
        "binary_sha256":hashlib.sha256(a.exe.read_bytes()).hexdigest(),"witnesses":witnesses,
        "kat_vectors":kats,"independent128_bound":"fixed lane, fixed length and seed: at most 2^64 outputs, since 128-bit final map is a bijection on a 64-bit varying state plus constant lane",
        "interpretation":"All hashes non-cryptographic. Constructed preimages alone are not universal statistical failure; independent128 lane isolation is specifically a loss of conditional effective width for structured domains. Lite repetition/permutation pathology was also found without inverse construction. Do not promote."},indent=2)+"\n")
    for w in witnesses:print(w["id"],w["seed"],w["digest"],w["status"])
if __name__=="__main__":main()

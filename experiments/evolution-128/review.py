"""Adversarial second pass, separate from holdout; no algorithm tuning."""
import argparse,hashlib,json,pathlib,sys
from reference import IDS,rol,mix1,mix2,M64,M32,C1,C2,reference
from quality import execute,git,sha
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/"classic-lite"))
# Load predecessor oracle under distinct module name; historical code is unchanged.
import importlib.util
spec=importlib.util.spec_from_file_location("classic_reference",pathlib.Path(__file__).resolve().parents[1]/"classic-lite/reference.py")
old=importlib.util.module_from_spec(spec);spec.loader.exec_module(old)
def inverse_mix(x,a,b,r,w):
    m=1<<w
    return (rol(x*pow(b,-1,m)%m,w-r,w)*pow(a,-1,m))%m
def classic_pair(seed,w):
    if w==64:
        mix=old.m1;a,b,r=C1,C2,31;rot,const=27,0x52dce729
    else:
        mix=old.m32;a,b,r=0xcc9e2d51,0x1b873593,15;rot,const=13,0xe6546b64
    m=1<<w
    step=lambda h,k:(5*rol(h^mix(k),rot,w)+const)%m
    return inverse_mix(step(seed,0)^step(seed,1),a,b,r,w).to_bytes(w//8,"little")
def main():
    p=argparse.ArgumentParser();p.add_argument("--exe",type=pathlib.Path,required=True);p.add_argument("--out",type=pathlib.Path,required=True);a=p.parse_args()
    a.out.mkdir(parents=True,exist_ok=False);rows=[]
    for seed in (0,1,0xffffffff):
        k=classic_pair(seed,64);k32=classic_pair(seed,32)
        pairs=[(0,bytes(32),b"\x01"+bytes(15)+k+bytes(8)),(1,bytes(16),b"\x01"+bytes(7)+k32+bytes(4)),(3,bytes(16),b"\x01"+bytes(7)+b"\x01"+bytes(7))]
        for i,x,y in pairs:
            ox,oy=old.reference(x,seed)[i],old.reference(y,seed)[i]
            if ox!=oy:raise ValueError("historical collision no longer reproduced by frozen oracle")
            actual=execute(a.exe.resolve(),[(seed,x),(seed,y)])
            if any(reference(k,seed)!=r[2:] for k,r in zip((x,y),actual)):raise ValueError("new oracle disagreement")
            rows.append({"predecessor":old.IDS[i],"seed":seed,"keys":[x.hex(),y.hex()],"old_digest":ox,"novel_outputs":dict(zip(IDS,zip(actual[0][2:],actual[1][2:]))),"novel_collision":[id for id,j in zip(IDS,(2,3)) if actual[0][j]==actual[1][j]]})
    report={"source":git("rev-parse","HEAD"),"tree":git("rev-parse","HEAD^{tree}"),"binary_sha256":sha(a.exe),"old_witnesses":rows,
      "cross64_conditional_analysis":"For exactly two complete blocks, fixing the second word in both and varying the first words: invert finalization, recover q2 from b2 and a2, invert rotation and fixed key mix to recover b1; first q1 was fixed, so recover a1, then both variable words. Conversely with first words fixed, recover p2 from a2 and q2, then a1, first q1, then b1 and both variable second words. Each step uses invertible modular operations and odd multipliers. Thus the two-word restricted maps are injective in these two specific 128-bit domains, unlike Independent128. Not a general width or statistical proof for arbitrary message length; seed and length fixed.",
      "ring32_conditional_analysis":"Coupling is invertible per fixed key pair: reverse operations p3,p2,p1,p0 in order. Finalization is a composition of invertible ring and fmix maps. This alone proves neither adequate diffusion nor full conditional width for a multi-block fixed-lane restriction. Short inputs, seed variation and zero/periodic families remain empirical gates.",
      "limitations":"Generic chosen collisions for inputs longer than 128 bits are expected in noncryptographic hashes. No cryptographic resistance claim. Same-session adversarial pass, not independent review. No candidate promotion."}
    (a.out/"review.json").write_text(json.dumps(report,indent=2)+"\n")
    print("historical collisions replayed:",len(rows),"new collisions:",sum(len(r["novel_collision"]) for r in rows))
if __name__=="__main__":main()

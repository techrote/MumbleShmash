import json
from pathlib import Path
import sys

def load(p):
    return json.loads(Path(p).read_bytes())
def show(p):
    r=load(p)
    print("source",r["source"],"corpus",r["corpus_sha256"],"manifest",r["manifest_sha256"],"raw",r["digests_sha256"])
    for name,alg in r["algorithms"].items():
        print(name,alg["correctness"])
        for s,row in alg["seeds"].items():
            c=row["all_keys"];a=row["avalanche"]
            print("seed",s,"distinct",c["distinct_inputs"],"pairs",c["collision_pairs"],
                  "expected",c["expected_random_pairs"],"max multiplicity",c["max_digest_multiplicity"],
                  "max bias",max(a["absolute_bias"]),"flags",len(a["flagged_bits"]),
                  "native parity",row["native_parity_inputs"])
def compare(paths):
    assert len(paths)>=2
    reports=[load(p) for p in paths]
    for k in ("source","corpus_sha256","manifest_sha256","digests_sha256"):
        if len({r[k] for r in reports})!=1:raise SystemExit("cross-build mismatch: "+k)
    print("Cross-build canonical corpus/manifest/raw digest parity:",reports[0]["digests_sha256"])
if __name__=="__main__":
    if len(sys.argv)==2:show(sys.argv[1])
    else:compare(sys.argv[1:])

"""Replay immutable constructed witnesses through both native and independent Python oracles."""
import json, pathlib, sys
HERE=pathlib.Path(__file__).resolve().parents[1]/"evolution-128"
sys.path.insert(0,str(HERE))
from reference import reference
from quality import execute
exe=pathlib.Path(sys.argv[1]).resolve()
out=pathlib.Path(sys.argv[2])
rows=[]
for line in (HERE/"HANDOVER.md").read_text().splitlines():
    if not line.startswith(("|Cross64-v1|","|Ring32-v1|")): continue
    fields=line.strip("|").split("|")
    # The handover also has a performance table with these candidate IDs.
    # Only the immutable decimal-seed collision table is a witness source.
    if not fields[1].isdigit(): continue
    if len(fields)!=5: raise ValueError("malformed witness row")
    ident,seed,a,b,digest=fields
    seed=int(seed);a=bytes.fromhex(a);b=bytes.fromhex(b)
    j=0 if ident=="Cross64-v1" else 1
    if a==b or len(a)!=32 or len(b)!=32: raise ValueError("invalid witness")
    aa,bb=execute(exe,[(seed,a),(seed,b)])
    if reference(a,seed)!=aa[2:] or reference(b,seed)!=bb[2:] or aa[2+j]!=digest or bb[2+j]!=digest:
        raise ValueError("structural negative witness no longer matches")
    rows.append(dict(id=ident,seed=seed,a=a.hex(),b=b.hex(),digest=digest))
if len(rows)!=6 or len({(r["id"],r["seed"]) for r in rows})!=6: raise ValueError("missing witnesses")
out.write_text(json.dumps(rows,indent=2)+"\n")
print("PASS retained rejection witnesses (NOT algorithm admission)")

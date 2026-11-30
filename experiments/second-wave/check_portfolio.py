import json, pathlib, subprocess, sys
ROOT=pathlib.Path(__file__).resolve().parents[2]
def git(*a): return subprocess.check_output(["git",*a],cwd=ROOT,text=True).strip()
def load(p): return json.loads((ROOT/p).read_text())
p=load("experiments/second-wave/portfolio.json")
subprocess.check_call([sys.executable,str(ROOT/"experiments/check_candidate_portfolio.py")],cwd=ROOT)
for path,sha in p["source_subtrees"].items():
    if git("rev-parse","HEAD:"+path)!=sha: raise ValueError("subtree drift: "+path)
for sha in ("a45920a5723ff002e6fc1977e14f3a4f71752d8e","11e41ea1920a27c420523a0501d18ac2663aa7ea","76c9479cfb1bce22a57cc8c12934b5fe959a2d71"):
    subprocess.check_call(["git","merge-base","--is-ancestor",sha,"HEAD"],cwd=ROOT)
ids=[r["id"] for r in p["entries"]]
if len(set(ids))!=len(ids): raise ValueError("duplicate IDs")
required=set().union(*(set(l["ids"]) for l in p["base"]["lanes"]))
e=load("experiments/evolution-128/registry.json")
required.update(r["id"] for r in e["novel"]+e["implementations"])
for n in ("TRACE-CONTRACT.json","TRACE-CONTRACT-v2.json"):
    required.add(load("experiments/spatial-002/"+n)["implementation"])
if not required<=set(ids): raise ValueError("lost IDs")
for row in p["entries"]:
    if row["status"] not in {"rejected","exploratory","retained_control","research_candidate","physical_qualification_candidate"}: raise ValueError("invalid admission")
    if row["id"].startswith(("msh-fixed64","msh-evo-")) and row["status"]!="rejected": raise ValueError("negative result revived")
print("PASS portfolio, ancestry, source subtrees, historical registry coverage",len(ids))

import argparse,csv,hashlib,json,pathlib,platform,statistics,subprocess,sys
HERE=pathlib.Path(__file__).resolve().parent
ROOT=HERE.parents[1]
sys.path.insert(0,str(ROOT/"integrations/cybersand"))
from fixture_bridge import verify_manifest
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def git(*a):return subprocess.check_output(["git","-C",str(ROOT),*a],text=True).strip()
def main():
    p=argparse.ArgumentParser()
    for x in ("exe","out","build"):p.add_argument("--"+x,type=pathlib.Path,required=True)
    p.add_argument("--manifest",type=pathlib.Path);p.add_argument("--fixture-root",type=pathlib.Path)
    a=p.parse_args();out=a.out;out.mkdir(parents=True,exist_ok=False);exe=a.exe.resolve()
    meta={"source":git("rev-parse","HEAD"),"tree":git("rev-parse","HEAD^{tree}"),"binary_sha256":sha(exe),"platform":platform.platform(),"processor":platform.processor(),"source_label":"synthetic-source-shaped when fixture","real_stream_capture":False,"residency":"NOT_VERIFIED","sha_context":"sha256-picosha2 contextual control when pinned dependency is available; not a candidate-selection baseline","samples":[]}
    def run(name,args):
        raw=out/(name+".csv");err=out/(name+".stderr")
        with raw.open("w") as f,err.open("w") as e:rc=subprocess.run([str(exe),*args],stdout=f,stderr=e).returncode
        meta["samples"].append({"name":name,"args":args,"rc":rc,"raw_sha256":sha(raw),"stderr_sha256":sha(err)})
        (out/"metadata.json").write_text(json.dumps(meta,indent=2)+"\n")
        if rc:raise RuntimeError(name)
        groups={}
        with raw.open(newline="") as f:
            for r in csv.DictReader(f):groups.setdefault((r["case"],r["algorithm"],r["bits"]),[]).append(r)
        with (out/(name+".summary.csv")).open("w",newline="") as f:
            w=csv.writer(f);w.writerow(["case","algorithm","bits","trials","median_ns","mad_ns","median_GB_s"])
            for k,v in groups.items():
                if len(v)!=5:raise ValueError("incomplete trials")
                ns=[float(r["ns_per_record"]) for r in v];med=statistics.median(ns)
                w.writerow([*k,len(v),med,statistics.median(abs(x-med) for x in ns),statistics.median(float(r["gb_per_s"]) for r in v)])
    run("timing",["--bench"])
    if a.manifest:
        m=verify_manifest(a.manifest,a.fixture_root);meta["fixture_manifest_sha256"]=sha(a.manifest)
        for i,c in enumerate(m["cases"]):run("fixture-"+str(i),["--fixture",str((a.fixture_root/c["file"]).resolve()),str(c["record_bytes"]),str(c["records"])])
    else:meta["fixtures"]="NOT_RUN"
    (out/"metadata.json").write_text(json.dumps(meta,indent=2)+"\n")
if __name__=="__main__":main()

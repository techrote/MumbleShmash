#!/usr/bin/env python3
"""Independent package byte validation on an extracted consumer runner."""
import hashlib,json,pathlib,sys,zipfile
P=pathlib.Path
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
bundle=P(sys.argv[1]);out=P(sys.argv[2]);expected=sys.argv[3]
assert not out.exists()
name_hash=(bundle/"SHA256SUMS.txt").read_text().strip().split(maxsplit=1)
h,name=name_hash;assert P(name).name==name
z=bundle/name;assert sha(z)==h
with zipfile.ZipFile(z) as f:
    assert len(set(f.namelist()))==len(f.namelist())
    for path in f.namelist():assert not P(path).is_absolute() and ".." not in P(path).parts
    assert f.testzip() is None
    f.extractall(out)
m=json.loads((out/"manifest.json").read_text())
assert m["source"]==expected
files={x["path"]:x for x in m["files"]}
assert len(files)==len(m["files"])
assert {x.relative_to(out).as_posix() for x in out.rglob("*") if x.is_file()}==set(files)|{"manifest.json"}
for path,f in files.items():assert sha(out/path)==f["sha256"] and (out/path).stat().st_size==f["bytes"]
assert sha(out/"msh_physical.exe")==m["exe_sha256"]
with zipfile.ZipFile(out/"source.zip") as f:assert f.testzip() is None and f.comment.decode()==m["source"]
receipt={"source":m["source"],"tree":m["tree"],"package_sha256":h,"binary_sha256":m["exe_sha256"],"manifest_sha256":sha(out/"manifest.json"),"files":len(files),"result":"PASS extracted bytes; execution separate"}
(out.parent/"extraction-receipt.json").write_text(json.dumps(receipt,indent=2)+"\n")
print(json.dumps(receipt))

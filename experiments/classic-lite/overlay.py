#!/usr/bin/env python3
"""Generate a disposable overlay from exact frozen source; never edit shared files."""
import argparse,hashlib,json,pathlib,subprocess,shutil
from reference import IDS,WIDTHS,reference
HERE=pathlib.Path(__file__).resolve().parent
ROOT=HERE.parents[1]
BASE="d5d585e963daf32229b9daff4a6e30fe18b9f994"
TREE="b5ff5f8747e88758963c7848255c30d734047d10"
def git(*args):
    return subprocess.check_output(["git","-C",str(ROOT),*args])
def replace(s,a,b):
    if s.count(a)!=1:raise ValueError("frozen overlay anchor drift: "+a)
    return s.replace(a,b)
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--out",required=True,type=pathlib.Path)
    a=p.parse_args()
    out=a.out.resolve()
    if git("rev-parse",BASE+"^{tree}").decode().strip()!=TREE:
        raise ValueError("frozen tree mismatch")
    out.mkdir(parents=True,exist_ok=False)
    paths=git("ls-tree","-r","--name-only",BASE,"benchmarks","upstream/murmur3").decode().splitlines()
    original={}
    for name in paths:
        data=git("show",BASE+":"+name)
        dst=out/name;dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(data)
        original[name]=hashlib.sha256(data).hexdigest()
    bench=out/"benchmarks"
    shutil.copyfile(HERE/"candidate.hpp",bench/"candidate.hpp")
    path=bench/"adapters.cpp"
    s=path.read_text(encoding="utf-8")
    s=replace(s,'#include "adapters.hpp"','#include "adapters.hpp"\n#include "candidate.hpp"')
    fn=("independent128","stripe32","single64","lite64")
    wrappers="\n".join(f"Digest cl{i}(const Byte* p,std::size_t n) {{return msh_classic::{name}(p,n,0);}}" for i,name in enumerate(fn))
    s=replace(s,"Digest control(const Byte* p,std::size_t n) {",wrappers+"\nDigest control(const Byte* p,std::size_t n) {")
    items="\n".join('        {"%s",%d,"classic-lite-v1","u32=0","scalar lane overlay","",1,cl%d},'%(id,w,i) for i,(id,w) in enumerate(zip(IDS,WIDTHS)))
    s=replace(s,"    std::vector<Algorithm> a{","    std::vector<Algorithm> a{\n"+items)
    kats=[]
    for k in (b"",b"hello"):
        for id,d in zip(IDS,reference(k,0)):
            kats.append('        {"%s","%s","%s"},'%(id,k.decode(),d))
    s=replace(s,"    constexpr Kat k[]={","    constexpr Kat k[]={\n"+"\n".join(kats))
    path.write_text(s,encoding="utf-8",newline="\n")
    path=bench/"main.cpp"
    s=replace(path.read_text(encoding="utf-8"),"17,24,31,32,33,63","17,23,24,31,32,33,38,40,63")
    s=replace(s,'#include <iostream>','#include <iostream>\n#include <fstream>')
    s=replace(s,'}\nint main(int argc,char** argv) {',(HERE/"fixture.inc").read_text(encoding="utf-8")+'\n}\nint main(int argc,char** argv) {')
    s=replace(s,'        std::string_view arg=argc==2?argv[1]:"--help";','        if(argc==5 && std::string_view(argv[1])=="--fixture") {\n            const auto cpu=cpu_features(); const auto a=registry(cpu); check_known_answers(a);\n            run_fixture(argv[2],std::stoull(argv[3]),std::stoull(argv[4]),a); return 0;\n        }\n        std::string_view arg=argc==2?argv[1]:"--help";')
    path.write_text(s,encoding="utf-8",newline="\n")
    generated={str(p.relative_to(out)).replace("\\","/"):hashlib.sha256(p.read_bytes()).hexdigest()
               for p in sorted(out.rglob("*")) if p.is_file()}
    (out/"overlay-manifest.json").write_text(json.dumps({"base":BASE,"tree":TREE,"source":git("rev-parse","HEAD").decode().strip(),
        "source_tree":git("rev-parse","HEAD^{tree}").decode().strip(),"original":original,"generated":generated,
        "delta":"add four wrappers, registry rows and oracle KATs; augment lengths 23/38/40 only; shared paths untouched"},indent=2)+"\n")
if __name__=="__main__": main()

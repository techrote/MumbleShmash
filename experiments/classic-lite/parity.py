import hashlib,pathlib,sys
a,b=map(pathlib.Path,sys.argv[1:])
for name in ("safety","training","structured","holdout"):
    for suffix in ("inputs.txt","digests.csv"):
        file=name+"."+suffix
        canonical=lambda p:hashlib.sha256(p.read_bytes().replace(b"\r\n",b"\n")).hexdigest()
        x,y=canonical(a/file),canonical(b/file)
        if x!=y:raise SystemExit("canonical parity FAIL: "+file)
        print(file,x,"PASS")

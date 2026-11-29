"""Synthetic corpus v1. Standard-library only, no engine schema claims."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

VERSION = "msh-synthetic-v1"
SEEDS = [0, 1, 4294967295]
RECIPE_SEED = "MumbleShmash/qualification/corpus/v1"
def random_bytes(label, i, n):
    return b"".join(hashlib.sha256(f"{RECIPE_SEED}/{label}/{i}/{j}".encode("ascii")).digest()
                    for j in range((n+31)//32))[:n]

def generate():
    rows, data = [], bytearray()
    def add(family, key, relation=None, role=None):
        rows.append(dict(id=len(rows), family=family, offset=len(data), length=len(key),
                         relation=relation, role=role))
        data.extend(key)
    # Explicit domain bytes for coordinate/record/array families. Random/tails are raw bytes.
    for x in range(-32,32):
        for y in range(-32,32):
            add("coordinate-grid", b"C"+struct.pack("<ii",x,y))
    for i in range(256):
        x=i-128;y=127-i
        add("coordinate-adjacent",b"C"+struct.pack("<ii",x,y),f"adj/{i}","base")
        add("coordinate-adjacent",b"C"+struct.pack("<ii",x+1,y),f"adj/{i}","adjacent-x")
    for width in [8,16,32]:
        for bit in range(width*8):
            key=bytearray(width);key[bit//8]=1<<(bit%8)
            add("sparse-bits",key)
    for x in [-2**31,-2**31+1,-1,0,1,2**31-2,2**31-1]:
        for y in [-2**31,-1,0,1,2**31-1]:
            pair=f"coord/{x}/{y}"
            add("coordinate-boundary",b"C"+struct.pack("<ii",x,y),pair,"base")
            add("coordinate-boundary",b"C"+struct.pack("<ii",y,x),pair,"swapped")
    for n in list(range(0,65))+[127,128,129,255,256,257,511,512,513,4096]:
        add("zero-lengths",bytes(n))
        add("cyclic", (b"\x00\xff\x55\xaa"*((n+3)//4))[:n])
        add("shared-prefix",random_bytes("prefix",0,n))
        add("random-lengths",random_bytes("length",n,n))
    # R + u16 material, i16 temperature, u32 state + optional fixed zero padding.
    for width in [8,16,32]:
        for i in range(256):
            record=struct.pack("<HhI",i%17,i-128,i*i)
            key=b"R"+bytes([width])+record+bytes(width-8)
            changed=bytearray(key);changed[2+i%width]^=1<<(i%8)
            add("cell-record",key,f"record/{width}/{i}","base")
            add("cell-record",changed,f"record/{width}/{i}","one-bit")
        for value in [0,255]:
            add("cell-record",b"R"+bytes([width])+bytes([value])*width)
    # A + u16 width,height, then row-major 8x8 records (u16,i16,u32).
    def array_key(cells):
        return b"A"+struct.pack("<HH",8,8)+b"".join(struct.pack("<HhI",*c) for c in cells)
    for i in range(64):
        base=[(i%5,(x+y)*7-100,(x+8*y+i)%16) for y in range(8) for x in range(8)]
        solid=[(i%5,0,0)]*64
        blank=[(0,0,0)]*64
        sparse=base.copy(); sparse[i]=(99,0,1)
        cluster=[(99,50,1) if x<2 and y<2 else base[x+8*y] for y in range(8) for x in range(8)]
        dense=[(c[0],c[1]+1,c[2]^1) for c in base]
        variants={"base":base,"blank":blank,"solid":solid,"sparse":sparse,"cluster":cluster,
                  "dense":dense,"mirror":[base[7-x+8*y] for y in range(8) for x in range(8)],
                  "transpose":[base[y+8*x] for y in range(8) for x in range(8)],
                  "shift":[base[(x-1)%8+8*y] for y in range(8) for x in range(8)],
                  "reordered":list(reversed(base))}
        for role,cells in variants.items():
            add("snapshot",array_key(cells),f"array/{i}",role)
    for i in range(128):
        add("repeated",b"repeat-key",None,None)
    # Non-overlapping pairs, bit 0 of byte 0 flipped. Verify disjointness before inference.
    for i in range(4096):
        key=bytearray(random_bytes("avalanche",i,16));key[0]&=254
        add("avalanche-bit0",key,f"av/{i}","base")
        key[0]|=1
        add("avalanche-bit0",key,f"av/{i}","one-bit")
    return rows,bytes(data)

def write(out):
    out=Path(out);out.mkdir(parents=True,exist_ok=True)
    rows,data=generate()
    (out/"keys.bin").write_bytes(data)
    manifest=dict(format="msh-keyset-bin-json-v1",schema=VERSION,synthetic=True,recipe_seed=RECIPE_SEED,
                  hash_seeds=SEEDS,encoding="raw bytes, explicit little-endian fields",
                  bytes=len(data),key_count=len(rows),keys_sha256=hashlib.sha256(data).hexdigest(),
                  records=rows)
    (out/"manifest.json").write_bytes((json.dumps(manifest,sort_keys=True,separators=(",",":"))+"\n").encode("ascii"))
    return manifest

def read(out):
    out=Path(out);m=json.loads((out/"manifest.json").read_bytes());data=(out/"keys.bin").read_bytes()
    if m["format"]!="msh-keyset-bin-json-v1" or m["schema"]!=VERSION or m["synthetic"] is not True or m["hash_seeds"]!=SEEDS:
        raise ValueError("unsupported corpus version/seed contract")
    if m["bytes"]!=len(data) or m["keys_sha256"]!=hashlib.sha256(data).hexdigest():
        raise ValueError("corpus digest/size mismatch")
    rows=m["records"];keys=[];offset=0
    for i,r in enumerate(rows):
        if r["id"]!=i or r["offset"]!=offset or not isinstance(r["length"],int) or r["length"]<0:
            raise ValueError("invalid record index")
        offset+=r["length"]
        if offset>len(data):raise ValueError("record beyond file")
        keys.append(data[r["offset"]:offset])
    if offset!=len(data) or len(rows)!=m["key_count"]:raise ValueError("trailing bytes/count mismatch")
    return m,keys

if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("out");a=p.parse_args()
    m=write(a.out);print(m["key_count"],m["bytes"],m["keys_sha256"])

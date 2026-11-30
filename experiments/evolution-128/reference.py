"""Independent integer-arithmetic oracle for novel 128-bit candidates."""
IDS=("msh-evo-cross64-v1","msh-evo-ring32-v1")
WIDTHS=(128,128)
M32=(1<<32)-1
M64=(1<<64)-1
C1=0x87c37b91114253d5
C2=0x4cf5ad432745937f
def rol(x,r,w):
    x%=1<<w
    return ((x<<r)|(x>>(w-r)))% (1<<w)
def final(x,w):
    if w==64:
        x&=M64
        x=((x^(x>>33))*0xff51afd7ed558ccd)&M64
        x=((x^(x>>33))*0xc4ceb9fe1a85ec53)&M64
        return x^(x>>33)
    x&=M32
    x=((x^(x>>16))*0x85ebca6b)&M32
    x=((x^(x>>13))*0xc2b2ae35)&M32
    return x^(x>>16)
def mix1(x):return (rol(x*C1,31,64)*C2)&M64
def mix2(x):return (rol(x*C2,33,64)*C1)&M64
def split(data,width):
    return [int.from_bytes(data[i:i+width],"little") for i in range(0,16,width)]
def coupled64(key,seed):
    a,b=(final(seed^c,64) for c in (0x243f6a8885a308d3,0x13198a2e03707344))
    for off in range(0,len(key),16):
        k,l=split(key[off:off+16],8)
        p,q=rol(a^mix1(k),27,64),rol(b^mix2(l),31,64)
        a=(p+rol(q,17,64)+0x52dce729)&M64
        b=((q^rol(a,23,64))+0x38495ab5)&M64
    a^=len(key);b^=rol(len(key),29,64)
    a=final(a+rol(b,19,64),64)
    b=final(b^rol(a,37,64),64)
    a=final(a^rol(b,43,64),64)
    return a.to_bytes(8,"little")+b.to_bytes(8,"little")
def ring(x):
    a,b,c,d=x
    a=(a+rol(d,7,32))&M32
    b^=rol(a,11,32)
    c=(c+rol(b,13,32))&M32
    d^=rol(c,17,32)
    return (a,b,c,d)
def coupled32(key,seed):
    constants=(0x239b961b,0xab0e9789,0x38b34ae5,0xa1e38b93)
    h=[final(seed^c,32) for c in (0x243f6a88,0x85a308d3,0x13198a2e,0x03707344)]
    for off in range(0,len(key),16):
        words=split(key[off:off+16],4)
        mixed=[(rol(k*constants[i],15+i,32)*constants[(i+1)%4])&M32 for i,k in enumerate(words)]
        p=ring([rol(x^y,19-2*i,32) for i,(x,y) in enumerate(zip(h,mixed))])
        h=[(x+y)&M32 for x,y in zip(p,(0x52dce729,0x38495ab5,0x7b7d159c,0x6bce6396))]
    lo,hi=len(key)&M32,len(key)>>32
    h=[x^y for x,y in zip(h,(lo,hi,rol(lo,13,32),rol(hi,17,32)))]
    for _ in range(2):h=[final(x,32) for x in ring(h)]
    return b"".join(x.to_bytes(4,"little") for x in h)
def reference(key,seed):return [coupled64(key,seed).hex(),coupled32(key,seed).hex()]

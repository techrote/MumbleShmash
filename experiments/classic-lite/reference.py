"""Independent arbitrary-precision arithmetic model; canonical LE hex."""
IDS=("msh-classic-independent128-v1","msh-classic-stripe32-v1","msh-classic-single64-v1","msh-lite-xor64-v1")
WIDTHS=(128,32,64,64)
M32=(1<<32)-1
M64=(1<<64)-1
C1=0x87c37b91114253d5
C2=0x4cf5ad432745937f
def rol(x,r,w):
    m=(1<<w)-1
    x &= m
    return ((x<<r)|(x>>(w-r)))&m
def word(b): return int.from_bytes(b,"little")
def mix(x,c,d,r,w): return (rol(x*c,r,w)*d)&((1<<w)-1)
def m1(x): return mix(x,C1,C2,31,64)
def m2(x): return mix(x,C2,C1,33,64)
def m32(x): return mix(x,0xcc9e2d51,0x1b873593,15,32)
def fm(x,w):
    if w==64: shifts=(33,33,33);constants=(0xff51afd7ed558ccd,0xc4ceb9fe1a85ec53)
    else: shifts=(16,13,16);constants=(0x85ebca6b,0xc2b2ae35)
    mask=(1<<w)-1
    x &= mask
    for shift,c in zip(shifts,constants):
        x=((x^(x>>shift))*c)&mask
    return x^(x>>shifts[-1])
def reference(k,seed):
    n=len(k)
    # Express 128-bit states by lane-wise reductions, rather than paired updates.
    blocks=n//16
    ab=[]
    for lane,mixer,r,add in ((0,m1,27,0x52dce729),(1,m2,31,0x38495ab5)):
        s=seed
        for i in range(lane*8,blocks*16,16):
            s=(5*rol(s^mixer(word(k[i:i+8])),r,64)+add)&M64
        rem=k[blocks*16+lane*8:blocks*16+lane*8+8]
        if rem:s^=mixer(word(rem))
        ab.append((s^n)&M64)
    a=(ab[0]+ab[1])&M64
    b=(ab[1]+a)&M64
    a=(fm(a,64)+fm(b,64))&M64
    b=(fm(b,64)+a)&M64
    d128=a.to_bytes(8,"little")+b.to_bytes(8,"little")
    # Alternating 32-bit word states.
    lanes=[seed,seed]
    for index,start in enumerate(range(0,n,4)):
        x=k[start:start+4]
        j=index%2
        lanes[j]^=m32(word(x))
        if len(x)==4:lanes[j]=(5*rol(lanes[j],13,32)+0xe6546b64)&M32
    d32=fm(lanes[0]^rol(lanes[1],13,32)^n,32)
    d=[]
    for lite in (False,True):
        h=seed
        for start in range(0,n,8):
            x=k[start:start+8]
            h^=m1(word(x))
            if len(x)==8 and not lite:h=(5*rol(h,27,64)+0x52dce729)&M64
        d.append(fm(h^n,64).to_bytes(8,"little").hex())
    return [d128.hex(),d32.to_bytes(4,"little").hex(),*d]

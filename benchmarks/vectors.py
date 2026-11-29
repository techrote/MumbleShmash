"""Independent small-input arithmetic witnesses for two less common KATs."""
import struct

def murmur_x86_128_hello():
    mask=(1<<32)-1
    def rot(x,n): return ((x<<n)|(x>>(32-n)))&mask
    def fm(h):
        h^=h>>16;h=h*0x85ebca6b&mask
        h^=h>>13;h=h*0xc2b2ae35&mask
        return h^(h>>16)
    k1=int.from_bytes(b"hell","little")
    k2=ord("o")
    h=[rot(k1*0x239b961b&mask,15)*0xab0e9789&mask,
       rot(k2*0xab0e9789&mask,16)*0x38b34ae5&mask,0,0]
    h=[x^5 for x in h]
    h[0]=sum(h)&mask
    h=[h[0]]+[(x+h[0])&mask for x in h[1:]]
    h=list(map(fm,h))
    h[0]=sum(h)&mask
    h=[h[0]]+[(x+h[0])&mask for x in h[1:]]
    return struct.pack("<IIII",*h).hex()

def rapid_short(b):
    assert len(b) in (0,5)
    s1=0x8bb84b93962eacc9
    s2=0x4b33a62ed433d4a3
    s7=0xaaaaaaaaaaaaaaaa
    mask=(1<<64)-1
    def mix(x,y):
        p=x*y
        return (p&mask)^(p>>64)
    seed=mix(s2,s1)
    a=c=0
    if b:
        seed^=len(b)
        a=int.from_bytes(b[:4],"little")
        c=int.from_bytes(b[-4:],"little")
    p=(a^s1)*(c^seed)
    return struct.pack("<Q",mix((p&mask)^s7,(p>>64)^s1^len(b))).hex()

if __name__=="__main__":
    print("murmur3-x86-128 hello",murmur_x86_128_hello())
    # Independent xxHash 0.8.3 library reported these integer words; encode mechanically.
    print("xxh3-128 hello",struct.pack("<QQ",0xc779cfaa5e523818,0xb5e9c1ad071b3e7f).hex())
    for b in (b"",b"hello"): print("rapidhash",repr(b),rapid_short(b))
    for b in (b"",b"hello",bytes.fromhex("78563412ff0000")):
        h=1469598103934665603
        for x in b: h=((h^x)*1099511628211)&((1<<64)-1)
        print("cybersand-fnv-style",repr(b),struct.pack("<Q",h).hex())

#pragma once
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace msh_classic {
using Byte=unsigned char;
using U32=std::uint32_t;
using U64=std::uint64_t;
using Digest=std::array<Byte,32>;
inline constexpr std::array<std::string_view,4> ids{
    "msh-classic-independent128-v1","msh-classic-stripe32-v1",
    "msh-classic-single64-v1","msh-lite-xor64-v1"};
inline constexpr std::array<unsigned,4> widths{128,32,64,64};
template<class T> inline T tail(const Byte* p,std::size_t n) noexcept {
    T x=0;
    for(std::size_t i=0;i<n;++i) x|=T(p[i])<<(8*i);
    return x;
}
template<class T> inline T load(const Byte* p) noexcept {
    if constexpr(std::endian::native==std::endian::little) {
        T x; std::memcpy(&x,p,sizeof x); return x;
    } else return tail<T>(p,sizeof(T));
}
template<class T> inline void put(Digest& d,std::size_t off,T x) noexcept {
    for(std::size_t i=0;i<sizeof(T);++i) d[off+i]=Byte(x>>(8*i));
}
inline constexpr U64 c1=0x87c37b91114253d5ULL,c2=0x4cf5ad432745937fULL;
inline U64 mix1(U64 k) noexcept {return std::rotl(k*c1,31)*c2;}
inline U64 mix2(U64 k) noexcept {return std::rotl(k*c2,33)*c1;}
inline U64 fm64(U64 x) noexcept {
    x^=x>>33; x*=0xff51afd7ed558ccdULL;
    x^=x>>33; x*=0xc4ceb9fe1a85ec53ULL; return x^(x>>33);
}
inline U32 mix32(U32 k) noexcept {return std::rotl(k*0xcc9e2d51u,15)*0x1b873593u;}
inline U32 fm32(U32 x) noexcept {
    x^=x>>16; x*=0x85ebca6bu; x^=x>>13; x*=0xc2b2ae35u; return x^(x>>16);
}
inline Digest independent128(const Byte* p,std::size_t n,U32 seed=0) noexcept {
    U64 a=seed,b=seed; std::size_t left=n;
    while(left>=16) {
        a=std::rotl(a^mix1(load<U64>(p)),27)*5+0x52dce729u;
        b=std::rotl(b^mix2(load<U64>(p+8)),31)*5+0x38495ab5u;
        p+=16; left-=16;
    }
    if(left>8) b^=mix2(tail<U64>(p+8,left-8));
    if(left) a^=mix1(tail<U64>(p,left<8?left:8));
    a^=U64(n); b^=U64(n); a+=b; b+=a;
    a=fm64(a); b=fm64(b); a+=b; b+=a;
    Digest d{}; put(d,0,a); put(d,8,b); return d;
}
inline U32 step32(U32 h,U32 k) noexcept {
    return std::rotl(h^mix32(k),13)*5+0xe6546b64u;
}
inline Digest stripe32(const Byte* p,std::size_t n,U32 seed=0) noexcept {
    U32 a=seed,b=seed; std::size_t left=n;
    while(left>=8) {
        a=step32(a,load<U32>(p)); b=step32(b,load<U32>(p+4));
        p+=8; left-=8;
    }
    if(left>=4) {
        a=step32(a,load<U32>(p)); p+=4; left-=4;
        if(left) b^=mix32(tail<U32>(p,left));
    } else if(left) a^=mix32(tail<U32>(p,left));
    Digest d{}; put(d,0,fm32(a^std::rotl(b,13)^U32(n))); return d;
}
template<bool Lite> inline Digest one64(const Byte* p,std::size_t n,U32 seed=0) noexcept {
    U64 a=seed; std::size_t left=n;
    while(left>=8) {
        a^=mix1(load<U64>(p));
        if constexpr(!Lite) a=std::rotl(a,27)*5+0x52dce729u;
        p+=8; left-=8;
    }
    if(left) a^=mix1(tail<U64>(p,left));
    Digest d{}; put(d,0,fm64(a^U64(n))); return d;
}
inline Digest single64(const Byte* p,std::size_t n,U32 seed=0) noexcept {return one64<false>(p,n,seed);}
inline Digest lite64(const Byte* p,std::size_t n,U32 seed=0) noexcept {return one64<true>(p,n,seed);}
using Hash=Digest(*)(const Byte*,std::size_t,U32) noexcept;
inline constexpr std::array<Hash,4> hashes{independent128,stripe32,single64,lite64};
// This is a deliberately narrow filter primitive, not a cache or authority.
// Both canonical inputs must include all domain/encoding fields; equality is independent.
inline bool verified_lite_hit(const Byte* a,std::size_t an,const Byte* b,std::size_t bn,U32 seed) noexcept {
    if(an!=bn || lite64(a,an,seed)!=lite64(b,bn,seed)) return false;
    return an==0 || std::memcmp(a,b,an)==0;
}
inline bool verify_precomputed_hit(const Digest& a,const Digest& b,const Byte* ap,std::size_t an,
                                   const Byte* bp,std::size_t bn) noexcept {
    return a==b && an==bn && (an==0 || std::memcmp(ap,bp,an)==0);
}
}

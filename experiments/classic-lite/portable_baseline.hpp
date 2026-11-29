#pragma once
// Allocation-free lane-local timing adaptation of frozen qualification/driver.cpp.
// Parent digest contract, not a new candidate. Same LE load helpers as candidates.
#include "candidate.hpp"
namespace msh_classic {
inline Digest portable_parent32(const Byte* p,std::size_t n,U32 seed=0) noexcept {
    U32 h=seed;auto left=n;
    while(left>=4){h=step32(h,load<U32>(p));p+=4;left-=4;}
    if(left)h^=mix32(tail<U32>(p,left));
    Digest d{};put(d,0,fm32(h^U32(n)));return d;
}
inline Digest portable_parent128(const Byte* p,std::size_t n,U32 seed=0) noexcept {
    U64 a=seed,b=seed;auto left=n;
    while(left>=16){
        a=(std::rotl(a^mix1(load<U64>(p)),27)+b)*5+0x52dce729u;
        b=(std::rotl(b^mix2(load<U64>(p+8)),31)+a)*5+0x38495ab5u;
        p+=16;left-=16;
    }
    if(left>8)b^=mix2(tail<U64>(p+8,left-8));
    if(left)a^=mix1(tail<U64>(p,left<8?left:8));
    a^=U64(n);b^=U64(n);a+=b;b+=a;a=fm64(a);b=fm64(b);a+=b;b+=a;
    Digest d{};put(d,0,a);put(d,8,b);return d;
}
}

#pragma once
// Research only. MurmurHash3-derived word mixing/finalizer; pinned ancestry
// Austin Appleby 07bb4de10a63e8cc2e1724865454eba635742383. No new license decision.
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <span>
#include <stdexcept>
#include <vector>
#include <string_view>
#ifdef MSH_COMPETITIVE
#define XXH_INLINE_ALL
#include "xxhash.h"
#include "rapidhash.h"
#endif
namespace mshfs {
using U64=std::uint64_t;
using B=std::uint8_t;
using Bytes=std::vector<B>;
using View=std::span<const B>;
using D128=std::array<U64,2>;
constexpr U64 c1=0x87c37b91114253d5ULL,c2=0x4cf5ad432745937fULL;
inline void require(bool v,const char* why){if(!v)throw std::runtime_error(why);}
inline U64 load(const B* p,std::size_t n){
    U64 x=0; for(std::size_t j=0;j<n;++j)x|=U64(p[j])<<(8*j); return x;
}
template<std::size_t N> inline U64 word(const B* p){
    static_assert(N<=8);
    if constexpr(N==8 && std::endian::native==std::endian::little){
        U64 x; std::memcpy(&x,p,8); return x;
    }else return load(p,N);
}
inline void put(Bytes& out,U64 v,std::size_t n){
    for(std::size_t j=0;j<n;++j)out.push_back(B(v>>(8*j)));
}
inline U64 fm(U64 h){
    h^=h>>33;h*=0xff51afd7ed558ccdULL;h^=h>>33;
    h*=0xc4ceb9fe1a85ec53ULL;return h^(h>>33);
}
inline U64 mix(U64 k,U64 a,int r,U64 b){return std::rotl(k*a,r)*b;}
// Distinct domain IDs; length is part of the contract, seed fixed at zero.
enum class Kind:U64{state=1,coord=2,content=3,physical=4,inertial=5,proposal=6};
inline std::size_t width(Kind k){
    switch(k){case Kind::state:return 8;case Kind::coord:return 16;
    case Kind::content:return 23;case Kind::physical:return 32;
    case Kind::inertial:return 38;case Kind::proposal:return 40;}
    throw std::invalid_argument("unsupported record domain");
}
inline Kind kind(std::string_view s){
    if(s=="state-cell")return Kind::state;
    if(s=="coord")return Kind::coord;
    if(s=="content-cell")return Kind::content;
    if(s=="physical-cell")return Kind::physical;
    if(s=="inertial-cell")return Kind::inertial;
    if(s=="proposal40")return Kind::proposal;
    throw std::invalid_argument("unsupported record kind");
}
inline U64 tag(Kind k,std::size_t n){
    return 0x4d53484649580100ULL^(U64(k)<<16)^U64(n);
}
inline U64 combine(U64 h,U64 k,std::size_t i){
    if(i%2==0)return std::rotl(h^mix(k,c1,31,c2),27)*5+0x52dce729u;
    return std::rotl(h^mix(k,c2,33,c1),31)*5+0x38495ab5u;
}
template<std::size_t N,std::size_t I=0> inline void words(const B* p,U64& a,U64& b){
    if constexpr(I<N){
        constexpr auto n=std::min<std::size_t>(8,N-I);
        if constexpr((I/8)%2==0)a=combine(a,word<n>(p+I),I/8);
        else b=combine(b,word<n>(p+I),I/8);
        words<N,I+8>(p,a,b);
    }
}
template<Kind K,std::size_t N> inline U64 fixed_unchecked(const B* p){
    // Private benchmark fast path: caller has validated domain and exact extent.
    U64 a=tag(K,N),b=~a;
    words<N>(p,a,b);
    return fm(a+std::rotl(b,23));
}
inline U64 fixed_reference(Kind k,View p){
    require(p.size()==width(k),"wrong fixed extent");
    U64 a=tag(k,p.size()),b=~a;
    for(std::size_t i=0;i<p.size();i+=8){
        U64 v=load(p.data()+i,std::min<std::size_t>(8,p.size()-i));
        if((i/8)%2==0)a=combine(a,v,i/8);else b=combine(b,v,i/8);
    }
    return fm(a+std::rotl(b,23));
}
#if defined(_MSC_VER)
#define MSH_NOINLINE __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#define MSH_NOINLINE __attribute__((noinline))
#else
#define MSH_NOINLINE
#endif
MSH_NOINLINE inline U64 fixed_checked(Kind k,View p){
    require(p.size()==width(k),"wrong fixed extent");
    switch(k){
    case Kind::state:return fixed_unchecked<Kind::state,8>(p.data());
    case Kind::coord:return fixed_unchecked<Kind::coord,16>(p.data());
    case Kind::content:return fixed_unchecked<Kind::content,23>(p.data());
    case Kind::physical:return fixed_unchecked<Kind::physical,32>(p.data());
    case Kind::inertial:return fixed_unchecked<Kind::inertial,38>(p.data());
    case Kind::proposal:return fixed_unchecked<Kind::proposal,40>(p.data());
    }
    throw std::invalid_argument("unsupported");
}
inline U64 fnv(View p,U64 seed=1469598103934665603ULL){
    for(B x:p)seed=(seed^x)*1099511628211ULL;return seed;
}
// Portable rendition of the historical x64_128 algorithm, zero seed,
// separate from the pinned original native implementation and new candidate.
inline D128 murmur(View p){
    U64 a=0,b=0;std::size_t i=0;
    for(;p.size()-i>=16;i+=16){
        a^=mix(word<8>(p.data()+i),c1,31,c2);
        a=(std::rotl(a,27)+b)*5+0x52dce729u;
        b^=mix(word<8>(p.data()+i+8),c2,33,c1);
        b=(std::rotl(b,31)+a)*5+0x38495ab5u;
    }
    auto n=p.size()-i;
    if(n>8)b^=mix(load(p.data()+i+8,n-8),c2,33,c1);
    if(n)a^=mix(load(p.data()+i,std::min<std::size_t>(8,n)),c1,31,c2);
    a^=p.size();b^=p.size();a+=b;b+=a;a=fm(a);b=fm(b);a+=b;b+=a;
    return {a,b};
}
enum class Mixer:B{murmur128=1,xxh128=2};
inline D128 digest(Mixer m,View p){
    if(m==Mixer::murmur128)return murmur(p);
#ifdef MSH_COMPETITIVE
    if(m==Mixer::xxh128){auto h=XXH3_128bits(p.data(),p.size());return {h.low64,h.high64};}
#endif
    throw std::invalid_argument("unavailable spatial mixer");
}
inline bool exact_filter(U64 a,U64 b,View left,View right){
    return a==b && std::ranges::equal(left,right);
}
// Canonical little-endian field widths from MSH-CS-WORKLOAD-V1;
// proposal40 is a separate synthetic shape, NOT a bridge-record kind.
inline std::vector<std::size_t> fields(Kind k){
    switch(k){
    case Kind::state:return {2,2,1,1,2};
    case Kind::coord:return {8,8};
    case Kind::content:return {8,8,2,2,1,2};
    case Kind::physical:return {8,8,2,2,1,1,2,2,2,4};
    case Kind::inertial:return {8,8,2,2,1,1,2,2,2,4,2,2,1,1};
    case Kind::proposal:return {8,8,8,8,8};
    }
    throw std::invalid_argument("unsupported");
}
}

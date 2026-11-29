// Qualification-only portable adaptations of Austin Appleby's pinned MurmurHash3
// (07bb4de10a63e8cc2e1724865454eba635742383); original public-domain source untouched.
// Not new MSH algorithms, not production APIs. No new project license selected.
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef MSH_NATIVE_REFERENCE
#include "MurmurHash3.h"
#endif
using U32 = std::uint32_t;
using U64 = std::uint64_t;
using Byte = std::uint8_t;
using Bytes = std::vector<Byte>;
template<class T> static T load(const Byte* p, std::size_t n) {
    T v=0;
    for (std::size_t i=0;i<n;++i) v |= T(p[i]) << (8*i);
    return v;
}
template<class T> static void emit(Bytes& out,T v) {
    for (std::size_t i=0;i<sizeof(T);++i) out.push_back(Byte(v>>(8*i)));
}
static U32 fm32(U32 h) {
    h^=h>>16; h*=0x85ebca6bu; h^=h>>13; h*=0xc2b2ae35u; return h^(h>>16);
}
static U64 fm64(U64 h) {
    h^=h>>33; h*=UINT64_C(0xff51afd7ed558ccd);
    h^=h>>33; h*=UINT64_C(0xc4ceb9fe1a85ec53); return h^(h>>33);
}
template<class T> static T mix(T k,T a,int r,T b) { return std::rotl(T(k*a),r)*b; }
static Bytes portable(const std::string& id,const Byte* p,std::size_t n,U32 seed) {
    Bytes out;
    if (id=="fnv1a64-unseeded") {
        if(seed) throw std::runtime_error("FNV seed unsupported");
        U64 h=UINT64_C(14695981039346656037);
        for(std::size_t i=0;i<n;++i) h=(h^p[i])*UINT64_C(1099511628211);
        emit(out,h);
    } else if(id=="murmur3-x86-32") {
        U32 h=seed; constexpr U32 a=0xcc9e2d51u,b=0x1b873593u;
        std::size_t i=0;
        for(;n-i>=4;i+=4) {
            h^=mix(load<U32>(p+i,4),a,15,b);
            h=std::rotl(h,13)*5u+0xe6546b64u;
        }
        if(n!=i) h^=mix(load<U32>(p+i,n-i),a,15,b);
        emit(out,fm32(h^U32(n)));
    } else if(id=="murmur3-x86-128") {
        std::array<U32,4> h{seed,seed,seed,seed};
        constexpr std::array<U32,4> c{0x239b961bu,0xab0e9789u,0x38b34ae5u,0xa1e38b93u};
        constexpr std::array<int,4> kr{15,16,17,18},hr{19,17,15,13};
        constexpr std::array<U32,4> d{0x561ccd1bu,0x0bcaa747u,0x96cd1c35u,0x32ac3b17u};
        std::size_t i=0;
        for(;n-i>=16;i+=16) for(std::size_t j=0;j<4;++j) {
            h[j]^=mix(load<U32>(p+i+4*j,4),c[j],kr[j],c[(j+1)%4]);
            h[j]=(std::rotl(h[j],hr[j])+h[(j+1)%4])*5u+d[j];
        }
        for(std::size_t j=0;j<4 && 4*j<n-i;++j)
            h[j]^=mix(load<U32>(p+i+4*j,std::min<std::size_t>(4,n-i-4*j)),c[j],kr[j],c[(j+1)%4]);
        for(auto& v:h) v^=U32(n);
        auto sum=[&](){h[0]+=h[1]+h[2]+h[3]; for(std::size_t j=1;j<4;++j)h[j]+=h[0];};
        sum(); for(auto& v:h)v=fm32(v); sum(); for(auto v:h)emit(out,v);
    } else if(id=="murmur3-x64-128") {
        U64 h1=seed,h2=seed;
        constexpr U64 a=UINT64_C(0x87c37b91114253d5),b=UINT64_C(0x4cf5ad432745937f);
        std::size_t i=0;
        for(;n-i>=16;i+=16) {
            h1^=mix(load<U64>(p+i,8),a,31,b); h1=(std::rotl(h1,27)+h2)*5+0x52dce729u;
            h2^=mix(load<U64>(p+i+8,8),b,33,a); h2=(std::rotl(h2,31)+h1)*5+0x38495ab5u;
        }
        if(n-i>8) h2^=mix(load<U64>(p+i+8,n-i-8),b,33,a);
        if(n!=i) h1^=mix(load<U64>(p+i,std::min<std::size_t>(8,n-i)),a,31,b);
        h1^=n;h2^=n;h1+=h2;h2+=h1;h1=fm64(h1);h2=fm64(h2);h1+=h2;h2+=h1;
        emit(out,h1);emit(out,h2);
    } else throw std::runtime_error("unknown algorithm");
    return out;
}
#ifdef MSH_NATIVE_REFERENCE
// Only little endian, aligned typed storage. No native sanitizer claim.
template<class T> static Bytes native_call(const Byte* p,std::size_t n,U32 seed,
    void(*fn)(const void*,int,U32,void*),std::size_t words) {
    std::vector<T> storage(std::max<std::size_t>(1,(n+sizeof(T)-1)/sizeof(T)),0);
    if(n) std::memcpy(storage.data(),p,n);
    std::array<T,4> h{}; fn(storage.data(),int(n),seed,h.data());
    Bytes out;for(std::size_t i=0;i<words;++i)emit(out,h[i]);return out;
}
static Bytes original(const std::string& id,const Byte* p,std::size_t n,U32 seed) {
    if(id=="murmur3-x86-32")return native_call<U32>(p,n,seed,MurmurHash3_x86_32,1);
    if(id=="murmur3-x86-128")return native_call<U32>(p,n,seed,MurmurHash3_x86_128,4);
    if(id=="murmur3-x64-128")return native_call<U64>(p,n,seed,MurmurHash3_x64_128,2);
    throw std::runtime_error("unsupported native algorithm");
}
#endif
static unsigned nibble(char c) {
    if(c>='0'&&c<='9')return unsigned(c-'0');
    if(c>='a'&&c<='f')return unsigned(c-'a'+10);
    throw std::runtime_error("invalid hex");
}
int main(int argc,char** argv) {
    if(argc!=2) {std::cerr<<"usage: driver algorithm; stdin: uint32_seed offset lowercase_hex_or_dash\n";return 2;}
#ifdef MSH_NATIVE_REFERENCE
    if constexpr(std::endian::native!=std::endian::little) {std::cerr<<"native reference requires little endian\n";return 77;}
#endif
    try {
        std::string line; const std::string id=argv[1];
        while(std::getline(std::cin,line)) {
            std::istringstream s(line); U64 seed=0,offset=0; std::string hex,extra;
            if(!(s>>seed>>offset>>hex)||s>>extra||seed>UINT32_MAX||offset>63)
                throw std::runtime_error("invalid seed/offset/input");
            if(hex=="-")hex.clear();
            if(hex.size()%2 || hex.size()>2*1024*1024)throw std::runtime_error("invalid length");
            const std::size_t n=hex.size()/2;
            Bytes buf(std::max<std::size_t>(1,std::size_t(offset)+n));
            for(std::size_t i=0;i<n;++i)buf[std::size_t(offset)+i]=Byte(16*nibble(hex[2*i])+nibble(hex[2*i+1]));
#ifdef MSH_NATIVE_REFERENCE
            if(offset)throw std::runtime_error("native offset unsupported");
            const Bytes result=original(id,buf.data(),n,U32(seed));
#else
            const Bytes result=portable(id,buf.data()+offset,n,U32(seed));
#endif
            constexpr char alphabet[]="0123456789abcdef";
            for(Byte b:result)std::cout<<alphabet[b>>4]<<alphabet[b&15];
            std::cout<<'\n';
        }
        return std::cin.bad()?2:0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 2;}
}

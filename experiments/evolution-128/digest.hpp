#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace evo {
using B=unsigned char;using U=std::uint32_t;using Q=std::uint64_t;using D=std::array<B,16>;
static_assert(sizeof(std::size_t)<=8);
inline constexpr U C[4]={0x239b961b,0xab0e9789,0x38b34ae5,0xa1e38b93};
inline constexpr U A[4]={0x52dce729,0x38495ab5,0x7b7d159c,0x6bce6396};
template<class T> inline T load(const B* p,std::size_t n=sizeof(T)) noexcept {
 if(n==sizeof(T)){if constexpr(std::endian::native==std::endian::little){T v;std::memcpy(&v,p,n);return v;}}
 T v=0;for(std::size_t i=0;i<n;++i)v|=T(p[i])<<(i*8);return v;
}
template<class T> inline void put(D& d,std::size_t off,T v) noexcept {for(unsigned i=0;i<sizeof(T);++i)d[off+i]=B(v>>(8*i));}
template<int N,class T> inline T rot(T v) noexcept {return std::rotl(v,N);}
template<int N,class T> inline T shr(T v) noexcept {return v>>N;}
template<class T> inline T fm32(T x) noexcept {x=(x^shr<16>(x))*T(0x85ebca6b);x=(x^shr<13>(x))*T(0xc2b2ae35);return x^shr<16>(x);}
inline Q fm64(Q x) noexcept {x=(x^(x>>33))*0xff51afd7ed558ccdULL;x=(x^(x>>33))*0xc4ceb9fe1a85ec53ULL;return x^(x>>33);}
inline Q m1(Q x) noexcept{return std::rotl(x*Q(0x87c37b91114253d5ULL),31)*0x4cf5ad432745937fULL;}
inline Q m2(Q x) noexcept{return std::rotl(x*Q(0x4cf5ad432745937fULL),33)*0x87c37b91114253d5ULL;}
template<class T> using S=std::array<T,4>;
template<class T> inline S<T> mix(S<T> k) noexcept {
 return {rot<15>(k[0]*T(C[0]))*T(C[1]),rot<16>(k[1]*T(C[1]))*T(C[2]),rot<17>(k[2]*T(C[2]))*T(C[3]),rot<18>(k[3]*T(C[3]))*T(C[0])};
}
template<class T> inline void historical_round(S<T>& h,S<T> k) noexcept {
 k=mix(k);
 h[0]=(rot<19>(h[0]^k[0])+h[1])*T(5)+T(0x561ccd1b);
 h[1]=(rot<17>(h[1]^k[1])+h[2])*T(5)+T(0x0bcaa747);
 h[2]=(rot<15>(h[2]^k[2])+h[3])*T(5)+T(0x96cd1c35);
 h[3]=(rot<13>(h[3]^k[3])+h[0])*T(5)+T(0x32ac3b17);
}
template<class T> inline void sum(S<T>& h) noexcept {h[0]=h[0]+h[1]+h[2]+h[3];for(unsigned i=1;i<4;++i)h[i]=h[i]+h[0];}
template<class T> inline void historical_finish(S<T>& h,S<T> k,U n) noexcept {
 k=mix(k);for(unsigned i=0;i<4;++i)h[i]=h[i]^k[i]^T(n);
 sum(h);for(auto& x:h)x=fm32(x);sum(h);
}
inline S<U> words(const B* p,std::size_t n) noexcept {
 S<U> k{};for(unsigned j=0;j<4&&n>4*j;++j)k[j]=load<U>(p+4*j,std::min<std::size_t>(4,n-4*j));return k;
}
inline D encode(S<U> h) noexcept {D d{};for(unsigned i=0;i<4;++i)put(d,i*4,h[i]);return d;}
inline D x86(const B* p,std::size_t n,U seed) noexcept {
 S<U> h{seed,seed,seed,seed};std::size_t i=0;
 for(;n-i>=16;i+=16)historical_round(h,words(p+i,16));
 historical_finish(h,i<n?words(p+i,n-i):S<U>{},U(n));return encode(h);
}
inline D x64(const B* p,std::size_t n,U seed) noexcept {
 Q a=seed,b=seed;std::size_t i=0;
 for(;n-i>=16;i+=16){a=(std::rotl(a^m1(load<Q>(p+i)),27)+b)*5+0x52dce729;b=(std::rotl(b^m2(load<Q>(p+i+8)),31)+a)*5+0x38495ab5;}
 if(i<n){a^=m1(load<Q>(p+i,std::min<std::size_t>(8,n-i)));if(n-i>8)b^=m2(load<Q>(p+i+8,n-i-8));}
 a^=Q(n);b^=Q(n);a+=b;b+=a;a=fm64(a);b=fm64(b);a+=b;b+=a;D d{};put(d,0,a);put(d,8,b);return d;
}
inline D cross64(const B* p,std::size_t n,U seed) noexcept {
 Q a=fm64(Q(seed)^0x243f6a8885a308d3ULL),b=fm64(Q(seed)^0x13198a2e03707344ULL);
 for(std::size_t i=0;i<n;){auto k=std::min<std::size_t>(16,n-i);
 Q x=std::rotl(a^m1(load<Q>(p+i,std::min<std::size_t>(8,k))),27),y=std::rotl(b^m2(k>8?load<Q>(p+i+8,k-8):0),31);
 a=x+std::rotl(y,17)+0x52dce729;b=(y^std::rotl(a,23))+0x38495ab5;i+=k;}
 a^=Q(n);b^=std::rotl(Q(n),29);a=fm64(a+std::rotl(b,19));b=fm64(b^std::rotl(a,37));a=fm64(a^std::rotl(b,43));D d{};put(d,0,a);put(d,8,b);return d;
}
inline void ring(S<U>& p) noexcept {p[0]+=std::rotl(p[3],7);p[1]^=std::rotl(p[0],11);p[2]+=std::rotl(p[1],13);p[3]^=std::rotl(p[2],17);}
inline D ring32(const B* p,std::size_t n,U seed) noexcept {
 S<U> h{fm32(seed^0x243f6a88u),fm32(seed^0x85a308d3u),fm32(seed^0x13198a2eu),fm32(seed^0x03707344u)};
 for(std::size_t i=0;i<n;){auto k=std::min<std::size_t>(16,n-i);auto m=mix(words(p+i,k));
 h={rot<19>(h[0]^m[0]),rot<17>(h[1]^m[1]),rot<15>(h[2]^m[2]),rot<13>(h[3]^m[3])};ring(h);for(unsigned j=0;j<4;++j)h[j]+=A[j];i+=k;}
 U lo=U(n),hi=U(Q(n)>>32);h[0]^=lo;h[1]^=hi;h[2]^=rot<13>(lo);h[3]^=rot<17>(hi);
 for(int j=0;j<2;++j){ring(h);for(auto& x:h)x=fm32(x);}return encode(h);
}
enum class Path {serial,inter4,inter8,staged,direct,masked};
bool avx2() noexcept;
const char* path_name(Path) noexcept;
// Preconditions: valid object containing records at stride>=n, n<=INT_MAX,
// nonnull sentinel for n=0, count*stride representable, distinct nonoverlapping outputs.
void batch(const B*,std::size_t n,std::size_t stride,std::size_t count,U seed,D*,Path) noexcept;
#ifdef EVO_X86
void avx8(const B*,std::size_t,std::size_t,U,D*,bool) noexcept;
#endif
using Hash=D(*)(const B*,std::size_t,U) noexcept;
inline constexpr std::array<Hash,4> portable{x86,x64,cross64,ring32};
}

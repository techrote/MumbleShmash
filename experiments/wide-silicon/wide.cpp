#include "wide.hpp"
#include <bit>
#include <cstring>
#if defined(WIDE_X86) && defined(_MSC_VER)
#include <intrin.h>
#elif defined(WIDE_X86)
#include <cpuid.h>
#endif
namespace wide {
static uint32_t load(const byte* p){
 if constexpr(std::endian::native==std::endian::little){uint32_t v;std::memcpy(&v,p,4);return v;}
 return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;
}
static uint32_t key(uint32_t k){return std::rotl(k*0xcc9e2d51u,15)*0x1b873593u;}
static uint32_t step(uint32_t h,uint32_t k){return std::rotl(h^key(k),13)*5u+0xe6546b64u;}
static uint32_t finish(uint32_t h,const byte* p,size_t tail,size_t n){
 uint32_t k=0;for(size_t j=0;j<tail;++j)k|=uint32_t(p[j])<<(8*j);
 h^=key(k);h^=uint32_t(n);h^=h>>16;h*=0x85ebca6bu;h^=h>>13;h*=0xc2b2ae35u;return h^(h>>16);
}
uint32_t scalar(const byte* p,size_t n,uint32_t seed){
 uint32_t h=seed;size_t i=0;for(;n-i>=4;i+=4)h=step(h,load(p+i));return finish(h,p+i,n-i,n);
}
static void inter8(const byte* p,size_t n,size_t stride,uint32_t seed,uint32_t* out){
 uint32_t h[8]={seed,seed,seed,seed,seed,seed,seed,seed};size_t i=0;
 for(;n-i>=4;i+=4)for(size_t j=0;j<8;++j)h[j]=step(h[j],load(p+j*stride+i));
 for(size_t j=0;j<8;++j)out[j]=finish(h[j],p+j*stride+i,n-i,n);
}
Features features(){
 static const Features result=[]{
 Features f;
#ifdef WIDE_X86
 unsigned b=0,c=0,max=0;
#if defined(_MSC_VER)
 int r[4];__cpuid(r,0);max=unsigned(r[0]);if(max<1)return f;__cpuid(r,1);c=unsigned(r[2]);
#else
 unsigned a=0,d=0;max=__get_cpuid_max(0,nullptr);if(max<1)return f;__cpuid(1,a,b,c,d);
#endif
 f.aes=(c&(1u<<25))!=0;f.pclmul=(c&(1u<<1))!=0;
 if(max<7||(c&((1u<<26)|(1u<<27)|(1u<<28)))!=((1u<<26)|(1u<<27)|(1u<<28)))return f;
#if defined(_MSC_VER)
 if((_xgetbv(0)&6)!=6)return f;__cpuidex(r,7,0);b=unsigned(r[1]);
#else
 unsigned lo,hi;__asm__ volatile("xgetbv":"=a"(lo),"=d"(hi):"c"(0));if((lo&6)!=6)return f;__cpuid_count(7,0,a,b,c,d);
#endif
 f.avx2=(b&(1u<<5))!=0;
#endif
 return f;}();return result;
}
const char* selected(Path p){if(p==Path::serial)return "scalar-serial";if(p==Path::automatic&&features().avx2)return "avx2-eight";if(p==Path::direct&&features().avx2)return "avx2-direct-eight";if(p==Path::direct)return "scalar-interleaved-direct-fallback";return p==Path::masked?"scalar-interleaved-masked":"scalar-interleaved";}
void batch(const byte* p,size_t n,size_t stride,size_t count,uint32_t seed,uint32_t* out,Path path){
 size_t j=0; if(path!=Path::serial)for(;count-j>=8;j+=8){
#ifdef WIDE_X86
 if(path==Path::direct&&features().avx2)avx8_direct(p+j*stride,n,stride,seed,out+j);else if(path==Path::automatic&&features().avx2)avx8(p+j*stride,n,stride,seed,out+j);else
#endif
 inter8(p+j*stride,n,stride,seed,out+j);
 }for(;j<count;++j)out[j]=scalar(p+j*stride,n,seed);
}
}

#include "digest.hpp"
#if defined(EVO_X86) && defined(_MSC_VER)
#include <intrin.h>
#elif defined(EVO_X86)
#include <cpuid.h>
#endif
namespace evo {
bool avx2() noexcept {
 static const bool supported=[]{
#ifdef EVO_X86
 unsigned b=0,c=0,max=0;
#if defined(_MSC_VER)
 int r[4];__cpuid(r,0);max=unsigned(r[0]);if(max<7)return false;__cpuid(r,1);c=unsigned(r[2]);
#else
 unsigned a=0,d=0;max=__get_cpuid_max(0,nullptr);if(max<7)return false;__cpuid(1,a,b,c,d);
#endif
 if((c&((1u<<26)|(1u<<27)|(1u<<28)))!=((1u<<26)|(1u<<27)|(1u<<28)))return false;
#if defined(_MSC_VER)
 if((_xgetbv(0)&6)!=6)return false;__cpuidex(r,7,0);b=unsigned(r[1]);
#else
 unsigned lo,hi;__asm__ volatile("xgetbv":"=a"(lo),"=d"(hi):"c"(0));if((lo&6)!=6)return false;__cpuid_count(7,0,a,b,c,d);
#endif
 return (b&(1u<<5))!=0;
#else
 return false;
#endif
 }();return supported;
}
const char* path_name(Path p) noexcept {
 switch(p){case Path::serial:return "serial";case Path::inter4:return "interleave4";case Path::inter8:return "interleave8";case Path::staged:return avx2()?"avx2-staged8":"SKIP-avx2-staged/fallback8";case Path::direct:return avx2()?"avx2-direct8":"SKIP-avx2-direct/fallback8";case Path::masked:return "masked-interleave8";}return "invalid";
}
template<unsigned W>static void inter(const B* p,std::size_t n,std::size_t stride,U seed,D* out) noexcept {
 S<U> h[W];for(auto& x:h)x={seed,seed,seed,seed};std::size_t i=0;
 for(;n-i>=16;i+=16)for(unsigned j=0;j<W;++j)historical_round(h[j],words(p+j*stride+i,16));
 for(unsigned j=0;j<W;++j){historical_finish(h[j],words(p+j*stride+i,n-i),U(n));out[j]=encode(h[j]);}
}
void batch(const B* p,std::size_t n,std::size_t stride,std::size_t count,U seed,D* out,Path path) noexcept {
 std::size_t j=0;
 if(path==Path::inter4)for(;count-j>=4;j+=4)inter<4>(p+j*stride,n,stride,seed,out+j);
 else if(path!=Path::serial)for(;count-j>=8;j+=8){
#ifdef EVO_X86
 if((path==Path::direct||path==Path::staged)&&avx2())avx8(p+j*stride,n,stride,seed,out+j,path==Path::direct);else
#endif
 inter<8>(p+j*stride,n,stride,seed,out+j);
 }
 for(;j<count;++j)out[j]=x86(p+j*stride,n,seed);
}
}

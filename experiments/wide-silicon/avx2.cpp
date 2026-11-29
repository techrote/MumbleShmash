#include "wide.hpp"
#include <immintrin.h>
#include <bit>
#include <cstring>
namespace wide {
static uint32_t load(const byte* p){return uint32_t(p[0])|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
static __m256i splat(uint32_t n){return _mm256_set1_epi32(std::bit_cast<int32_t>(n));}
static __m256i packed(const uint32_t* v){return _mm256_loadu_si256(reinterpret_cast<const __m256i*>(v));}
template<int N>static __m256i rot(__m256i x){return _mm256_or_si256(_mm256_slli_epi32(x,N),_mm256_srli_epi32(x,32-N));}
static __m256i key(__m256i k){return _mm256_mullo_epi32(rot<15>(_mm256_mullo_epi32(k,splat(0xcc9e2d51u))),splat(0x1b873593u));}
static int32_t load_word(const byte* p){int32_t v;std::memcpy(&v,p,4);return v;}
static __m256i direct_words(const byte* p,size_t stride){
 return _mm256_setr_epi32(load_word(p),load_word(p+stride),load_word(p+2*stride),load_word(p+3*stride),
    load_word(p+4*stride),load_word(p+5*stride),load_word(p+6*stride),load_word(p+7*stride));
}
template<bool Direct> static void implementation(const byte* p,size_t n,size_t stride,uint32_t seed,uint32_t* out){
 __m256i h=splat(seed);size_t i=0;uint32_t words[8];
 for(;n-i>=4;i+=4){
 __m256i v;
 if constexpr(Direct)v=direct_words(p+i,stride);
 else {for(size_t j=0;j<8;++j)words[j]=load(p+j*stride+i);v=packed(words);}
 h=_mm256_add_epi32(_mm256_mullo_epi32(rot<13>(_mm256_xor_si256(h,key(v))),splat(5)),splat(0xe6546b64u));
 }
 for(size_t j=0;j<8;++j){words[j]=0;for(size_t k=0;k<n-i;++k)words[j]|=uint32_t(p[j*stride+i+k])<<(8*k);}
 h=_mm256_xor_si256(_mm256_xor_si256(h,key(packed(words))),splat(uint32_t(n)));
 h=_mm256_xor_si256(h,_mm256_srli_epi32(h,16));h=_mm256_mullo_epi32(h,splat(0x85ebca6bu));
 h=_mm256_xor_si256(h,_mm256_srli_epi32(h,13));h=_mm256_mullo_epi32(h,splat(0xc2b2ae35u));
 h=_mm256_xor_si256(h,_mm256_srli_epi32(h,16));_mm256_storeu_si256(reinterpret_cast<__m256i*>(out),h);
}
void avx8(const byte* p,size_t n,size_t s,uint32_t seed,uint32_t* out){implementation<false>(p,n,s,seed,out);}
void avx8_direct(const byte* p,size_t n,size_t s,uint32_t seed,uint32_t* out){implementation<true>(p,n,s,seed,out);}
void mul64x4(const uint64_t* a,const uint64_t* b,uint64_t* out){
 auto x=_mm256_loadu_si256(reinterpret_cast<const __m256i*>(a)),y=_mm256_loadu_si256(reinterpret_cast<const __m256i*>(b));
 auto lo=_mm256_mul_epu32(x,y);
 auto cross=_mm256_add_epi64(_mm256_mul_epu32(_mm256_srli_epi64(x,32),y),_mm256_mul_epu32(x,_mm256_srli_epi64(y,32)));
 _mm256_storeu_si256(reinterpret_cast<__m256i*>(out),_mm256_add_epi64(lo,_mm256_slli_epi64(cross,32)));
}
}

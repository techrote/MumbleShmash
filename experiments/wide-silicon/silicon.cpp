#include "wide.hpp"
#include <immintrin.h>
namespace wide {
// Raw operation controls only; neither is a hash or a MAC.
void aes_round(const uint64_t* a,const uint64_t* b,uint64_t* out){
 auto x=_mm_loadu_si128(reinterpret_cast<const __m128i*>(a)),y=_mm_loadu_si128(reinterpret_cast<const __m128i*>(b));
 _mm_storeu_si128(reinterpret_cast<__m128i*>(out),_mm_aesenc_si128(x,y));
}
void clmul_low(const uint64_t* a,const uint64_t* b,uint64_t* out){
 auto x=_mm_loadu_si128(reinterpret_cast<const __m128i*>(a)),y=_mm_loadu_si128(reinterpret_cast<const __m128i*>(b));
 _mm_storeu_si128(reinterpret_cast<__m128i*>(out),_mm_clmulepi64_si128(x,y,0));
}
}

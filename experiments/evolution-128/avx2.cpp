#include "digest.hpp"
#include <immintrin.h>
namespace evo {
struct V {
 __m256i v;
 V() noexcept:v(_mm256_setzero_si256()){}
 explicit V(U a) noexcept:v(_mm256_set1_epi32(std::bit_cast<std::int32_t>(a))){}
 explicit V(__m256i a) noexcept:v(a){}
 friend V operator+(V a,V b) noexcept{return V(_mm256_add_epi32(a.v,b.v));}
 friend V operator^(V a,V b) noexcept{return V(_mm256_xor_si256(a.v,b.v));}
 friend V operator*(V a,V b) noexcept{return V(_mm256_mullo_epi32(a.v,b.v));}
 template<int N>friend V rot(V a) noexcept{return V(_mm256_or_si256(_mm256_slli_epi32(a.v,N),_mm256_srli_epi32(a.v,32-N)));}
 template<int N>friend V shr(V a) noexcept{return V(_mm256_srli_epi32(a.v,N));}
};
static std::int32_t word(const B* p) noexcept {std::int32_t v;std::memcpy(&v,p,4);return v;}
static V direct(const B* p,std::size_t s) noexcept {return V(_mm256_setr_epi32(word(p),word(p+s),word(p+2*s),word(p+3*s),word(p+4*s),word(p+5*s),word(p+6*s),word(p+7*s)));}
static S<V> pack(const B* p,std::size_t n,std::size_t stride,bool fast) noexcept {
 S<V> k{};
 if(fast&&n==16){for(unsigned w=0;w<4;++w)k[w]=direct(p+w*4,stride);return k;}
 alignas(32) U soa[4][8]{};
 for(unsigned j=0;j<8;++j){auto s=words(p+j*stride,n);for(unsigned w=0;w<4;++w)soa[w][j]=s[w];}
 for(unsigned w=0;w<4;++w)k[w]=V(_mm256_loadu_si256(reinterpret_cast<const __m256i*>(soa[w])));return k;
}
void avx8(const B* p,std::size_t n,std::size_t stride,U seed,D* out,bool fast) noexcept {
 S<V> h{V(seed),V(seed),V(seed),V(seed)};std::size_t i=0;
 for(;n-i>=16;i+=16)historical_round(h,pack(p+i,16,stride,fast));
 historical_finish(h,pack(p+i,n-i,stride,false),U(n));
 alignas(32) U soa[4][8];for(unsigned w=0;w<4;++w)_mm256_storeu_si256(reinterpret_cast<__m256i*>(soa[w]),h[w].v);
 for(unsigned j=0;j<8;++j)out[j]=encode({soa[0][j],soa[1][j],soa[2][j],soa[3][j]});
}
}

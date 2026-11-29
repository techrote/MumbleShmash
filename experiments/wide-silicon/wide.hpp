#pragma once
#include <cstddef>
#include <cstdint>
namespace wide {
using byte=unsigned char;
enum class Path {serial,interleaved,automatic,masked,direct};
struct Features {bool avx2=false,aes=false,pclmul=false;};
Features features();
const char* selected(Path);
uint32_t scalar(const byte*,size_t,uint32_t);
// Caller guarantees readable records, valid stride/count arithmetic, nonoverlapping
// outputs, len <= INT_MAX. Empty record requires valid sentinel. Order preserved.
void batch(const byte*,size_t,size_t,size_t,uint32_t,uint32_t*,Path);
#ifdef WIDE_X86
void avx8(const byte*,size_t,size_t,uint32_t,uint32_t*);
void avx8_direct(const byte*,size_t,size_t,uint32_t,uint32_t*);
void mul64x4(const uint64_t*,const uint64_t*,uint64_t*);
void aes_round(const uint64_t*,const uint64_t*,uint64_t*);
void clmul_low(const uint64_t*,const uint64_t*,uint64_t*);
#endif
}

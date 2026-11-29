#include "wide.hpp"
#include "MurmurHash3.h"
#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace wide;
static void req(bool x){if(!x)throw std::runtime_error("equivalence/KAT failure");}
static uint64_t state=0x104729d3baf7e015ull;
static uint64_t rnd(){uint64_t z=(state+=0x9e3779b97f4a7c15ull);z=(z^(z>>30))*0xbf58476d1ce4e5b9ull;z=(z^(z>>27))*0x94d049bb133111ebull;return z^(z>>31);}
static uint32_t original(const byte* p,size_t n,uint32_t seed){
 std::vector<uint32_t> a(std::max(size_t(1),(n+3)/4));if(n)std::memcpy(a.data(),p,n);uint32_t h;MurmurHash3_x86_32(a.data(),int(n),seed,&h);return h;
}
int main(){
 const byte hello[]={'h','e','l','l','o'};
 req(scalar(hello,5,0)==0x248bfa47u);req(scalar(hello,0,0)==0);req(scalar(hello,0,1)==0x514e28b7u);
 std::array<byte,256> keys{};std::array<byte,1024> digests{};
 for(unsigned i=0;i<256;++i){keys[i]=byte(i);uint32_t h=scalar(keys.data(),i,256-i);for(unsigned j=0;j<4;++j)digests[i*4+j]=byte(h>>(8*j));}
 req(scalar(digests.data(),digests.size(),0)==0xb0f57ee3u);
 uint64_t comparisons=0,canonical=0;
 for(size_t n=0;n<=256;++n)for(size_t off=0;off<32;++off){
 const size_t count=17,stride=n+1;
 std::vector<byte> buf(off+(count-1)*stride+std::max(size_t(1),n));for(auto& b:buf)b=byte(rnd());
 const byte* p=buf.data()+off;
 for(uint32_t seed:{0u,1u,0xffffffffu,0x89abcdefu}){
 uint32_t ref[17],got[18];
 for(size_t j=0;j<count;++j){ref[j]=scalar(p+j*stride,n,seed);canonical=canonical*0x9e3779b185ebca87ull+ref[j];if constexpr(std::endian::native==std::endian::little)req(ref[j]==original(p+j*stride,n,seed));}
 for(size_t c:{0u,1u,2u,4u,7u,8u,9u,15u,16u,17u})for(Path path:{Path::serial,Path::interleaved,Path::automatic,Path::masked,Path::direct}){
 std::fill_n(got,18,0xdeadbeefu);batch(p,n,stride,c,seed,got,path);
 for(size_t j=0;j<c;++j){req(got[j]==ref[j]);++comparisons;}req(got[c]==0xdeadbeefu);}
 }}
 for(size_t n:{4095u,4096u,4097u,65537u,1048576u}){
 std::vector<byte> p(8*n+1);for(auto& b:p)b=byte(rnd());uint32_t got[8];for(Path path:{Path::automatic,Path::direct}){batch(p.data()+1,n,n,8,7,got,path);
 for(size_t j=0;j<8;++j)req(got[j]==scalar(p.data()+1+j*n,n,7));}}
 auto f=features();
#ifdef WIDE_X86
 if(f.avx2)for(int i=0;i<10000;++i){uint64_t a[4],b[4],c[4];for(auto& x:a)x=rnd();for(auto& x:b)x=rnd();mul64x4(a,b,c);for(int j=0;j<4;++j)req(c[j]==a[j]*b[j]);}
 if(f.pclmul)for(int i=0;i<1000;++i){uint64_t a[2]={rnd(),rnd()},b[2]={rnd(),rnd()},c[2],lo=0,hi=0;for(unsigned j=0;j<64;++j)if((b[0]>>j)&1){lo^=a[0]<<j;if(j)hi^=a[0]>>(64-j);}clmul_low(a,b,c);req(c[0]==lo&&c[1]==hi);}
 if(f.aes){uint64_t a[2]={0,0},b[2]={0,0},c[2];aes_round(a,b,c);req(c[0]==0x6363636363636363ull&&c[1]==c[0]);}
#endif
 std::cout<<"KAT PASS B0F57EE3; batch comparisons "<<comparisons<<"; canonical "<<canonical<<"; native "<<(std::endian::native==std::endian::little?"PASS":"SKIP")<<"; AVX2 "<<(f.avx2?"PASS":"SKIP")<<"; AES "<<(f.aes?"PASS zero KAT":"SKIP")<<"; PCLMUL "<<(f.pclmul?"PASS":"SKIP")<<"\n";
}

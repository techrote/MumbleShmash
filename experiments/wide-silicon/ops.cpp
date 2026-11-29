#include "wide.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <random>
#include <vector>
using namespace wide;
using Clock=std::chrono::steady_clock;
using Op=void(*)(const uint64_t*,const uint64_t*,uint64_t*);
static volatile uint64_t sink=0;
static void scalar_mul(const uint64_t* a,const uint64_t* b,uint64_t* out){for(int i=0;i<4;++i)out[i]=a[i]*b[i];}
static void scalar_clmul(const uint64_t* a,const uint64_t* b,uint64_t* out){
 uint64_t lo=0,hi=0;for(unsigned j=0;j<64;++j)if((b[0]>>j)&1){lo^=a[0]<<j;if(j)hi^=a[0]>>(64-j);}out[0]=lo;out[1]=hi;
}
struct Item{const char* id;Op op;int words;int operations;};
int main(){
 auto f=features();std::vector<Item> ops={{"scalar-low64x4",scalar_mul,4,4},{"portable-polynomial-product",scalar_clmul,2,1}};
#ifdef WIDE_X86
 if(f.avx2)ops.push_back({"avx2-emulated-low64x4",mul64x4,4,4});else std::cerr<<"avx2 SKIP\n";
 if(f.pclmul)ops.push_back({"pclmul-low64-product",clmul_low,2,1});else std::cerr<<"pclmul SKIP\n";
 if(f.aes)ops.push_back({"aesenc-one-round",aes_round,2,1});else std::cerr<<"aes SKIP\n";
#endif
 std::mt19937_64 rng(48191);std::array<std::array<uint64_t,4>,1024> a,b;
 for(auto& q:a)for(auto& x:q)x=rng();for(auto& q:b)for(auto& x:q)x=rng();
 std::cout<<"operation\ttrial\tcalls\tprimitive_operations\telapsed_ns\twitness\n";
 for(int t=0;t<7;++t){std::shuffle(ops.begin(),ops.end(),rng);for(const auto& op:ops){
 auto run=[&](int passes){uint64_t w=0;for(int r=0;r<passes;++r)for(size_t i=0;i<a.size();++i){uint64_t out[4];op.op(a[i].data(),b[i].data(),out);for(int j=0;j<op.words;++j)w=(w*0x9e3779b185ebca87ull)^out[j];}return w;};
 sink=run(1);auto start=Clock::now();auto w=run(32);auto stop=Clock::now();sink=w;
 std::cout<<op.id<<'\t'<<t<<'\t'<<32*a.size()<<'\t'<<32*a.size()*op.operations<<'\t'<<std::chrono::duration_cast<std::chrono::nanoseconds>(stop-start).count()<<'\t'<<w<<'\n';
 }}
}

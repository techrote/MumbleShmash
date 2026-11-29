#include "wide.hpp"
#include "adapters.hpp"
#include "MurmurHash3.h"
#include <algorithm>
#include <bit>
#include <chrono>
#include <fstream>
#include <iostream>
#include <numeric>
#include <random>
#include <vector>
using namespace wide;
using Clock=std::chrono::steady_clock;
static volatile uint64_t sink=0;
static uint64_t fold(uint64_t w,uint32_t h){return (w*0x9e3779b185ebca87ull)^h;}
struct Method{std::string id,path;unsigned bits;Path mode;const mshbench::Algorithm* baseline=nullptr;bool original=false;};
static void measure(const byte* p,size_t n,size_t stride,size_t count,size_t b,const std::string& workload,unsigned trials,size_t target,const std::vector<Method>& methods){
 if(count<b||b>16)return;
 size_t groups=count/b,passes=std::clamp(target/std::max(size_t(1),groups*b*std::max(size_t(1),n)),size_t(1),size_t(512));
 std::vector<size_t> order(methods.size());std::iota(order.begin(),order.end(),0);std::mt19937 rng(uint32_t(n^count^b));
 for(unsigned trial=0;trial<trials;++trial){std::shuffle(order.begin(),order.end(),rng);for(auto idx:order){
 const auto& m=methods[idx];if(m.baseline&&(!m.baseline->hash||(m.baseline->alignment>1&&(reinterpret_cast<uintptr_t>(p)%m.baseline->alignment||stride%m.baseline->alignment))))continue;
 if(m.original&&(reinterpret_cast<uintptr_t>(p)%16||stride%16||std::endian::native!=std::endian::little))continue;
 auto work=[&](size_t rounds){uint64_t w=0;uint32_t out[16];
 if(workload=="dependent-latency"){
  // Same starting slot and digest-derived next index: one hash in flight.
  // Fold all digest words; index uses first LE32 word for any width.
  size_t slot=0;
  for(size_t r=0;r<rounds;++r)for(size_t g=0;g<count;++g){
   const byte* q=p+slot*stride;uint32_t h=0;
   if(m.original){MurmurHash3_x86_32(q,int(n),0,&h);w=fold(w,h);}
   else if(m.baseline){auto d=m.baseline->hash(q,n);
    for(unsigned k=0;k<m.bits/8;k+=4){uint32_t x=0;
     for(unsigned l=0;l<4&&k+l<m.bits/8;++l)x|=uint32_t(d[k+l])<<(8*l);
     if(k==0)h=x;w=fold(w,x);}}
   else {batch(q,n,stride,1,0,&h,m.mode);w=fold(w,h);}
   slot=size_t(h)%count;
  }
  return w;
 }
 for(size_t r=0;r<rounds;++r)for(size_t g=0;g<groups;++g){const byte* q=p+g*b*stride;
 if(m.original){for(size_t j=0;j<b;++j)MurmurHash3_x86_32(q+j*stride,int(n),0,out+j);}
 else if(m.baseline){for(size_t j=0;j<b;++j){auto d=m.baseline->hash(q+j*stride,n);for(unsigned k=0;k<m.bits/8;k+=4){uint32_t h=0;for(unsigned l=0;l<4&&k+l<m.bits/8;++l)h|=uint32_t(d[k+l])<<(8*l);w=fold(w,h);}}continue;}
 else batch(q,n,stride,b,0,out,m.mode);
 for(size_t j=0;j<b;++j)w=fold(w,out[j]);}return w;};
 sink=work(1);auto start=Clock::now();auto witness=work(passes);auto stop=Clock::now();sink=witness;
 auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(stop-start).count();size_t calls=passes*groups*b;
 auto path=m.path;if(!m.original&&!m.baseline&&b<8&&m.mode!=Path::serial)path+="/remainder";
 std::cout<<workload<<','<<m.id<<','<<path<<','<<m.bits<<','<<n<<','<<stride<<','<<count*stride<<','<<b<<','<<trial<<','<<calls<<','<<calls*n<<','<<ns<<','<<witness<<"\n";
 }}
}
int main(int argc,char** argv){
 bool full=argc>1&&std::string(argv[1])=="full",fixture=argc>1&&std::string(argv[1])=="fixture";
 if(argc>1&&!full&&!fixture&&std::string(argv[1])!="quick")return 2;
 auto cpu=mshbench::cpu_features();auto f=features();auto reg=mshbench::registry(cpu);mshbench::check_known_answers(reg);
 std::cerr<<"CPU "<<cpu.brand<<" avx2_os="<<f.avx2<<" aes="<<f.aes<<" pclmul="<<f.pclmul<<" seed=0\n";
 std::vector<Method> methods={{"murmur3-x86-32","original-direct",32,Path::serial,nullptr,true},{"murmur3-x86-32","scalar-serial",32,Path::serial},{"murmur3-x86-32","scalar-interleaved",32,Path::interleaved},{"murmur3-x86-32",std::string("auto:")+selected(Path::automatic),32,Path::automatic},{"murmur3-x86-32",selected(Path::masked),32,Path::masked},{"murmur3-x86-32",selected(Path::direct),32,Path::direct}};
 for(auto& a:reg){std::string id=a.id;if(id=="murmur3-x86-32"||id=="murmur3-x64-128"||id=="murmur3-x86-128"||id=="xxh3-64"||id=="xxh3-128"||id=="rapidhash-64-fast"||id=="crc32c-sse42"||id=="sha256-sha-ni-direct"){
 std::cerr<<"registry "<<id<<" "<<(a.hash?a.dispatch:a.missing)<<"\n";if(a.hash)methods.push_back({id,std::string("registry:")+a.dispatch,a.bits,Path::serial,&a});}}
 std::cout<<"workload,algorithm,implementation,bits,length,stride,working_set_label,batch,trial,calls,bytes,elapsed_ns,witness\n";
 unsigned trials=full?7:3;size_t target=full?16u<<20:256u<<10;
 auto aligned=[](std::vector<uint64_t>& s){return reinterpret_cast<byte*>((reinterpret_cast<uintptr_t>(s.data())+15)&~uintptr_t(15));};
 if(fixture){if(argc!=5)return 2;size_t n=std::stoull(argv[3]),count=std::stoull(argv[4]);if(!n||!count||n>1048576||count>(128u<<20)/n)return 2;
 size_t stride=(n+15)&~size_t(15);std::vector<uint64_t> storage((stride*count+31)/8);auto p=aligned(storage);std::ifstream in(argv[2],std::ios::binary);
 for(size_t i=0;i<count;++i)if(!in.read(reinterpret_cast<char*>(p+i*stride),n))return 2;
 if(in.peek()!=std::char_traits<char>::eof())return 2;
 for(size_t b:{1u,2u,4u,8u,16u})measure(p,n,stride,count,b,"synthetic-source-shaped",trials,target,methods);return 0;}
 std::mt19937_64 rng(20261129);
 for(size_t n:{0u,1u,2u,3u,4u,7u,8u,12u,15u,16u,24u,32u,64u,128u,256u,512u,4096u}){
 size_t stride=std::max(size_t(16),(n+15)&~size_t(15)),count=std::max(size_t(16),16384/stride);std::vector<uint64_t> storage((stride*count+31)/8);auto p=aligned(storage);
 for(size_t i=0;i<count*stride;++i)p[i]=byte(rng());for(size_t b:{1u,2u,4u,8u,16u})measure(p,n,stride,count,b,"fixed",trials,target,methods);
 measure(p,n,stride,count,1,"dependent-latency",trials,target,methods);}
 // Offset 1: lane safe paths and unaligned-capable registry only.
 for(size_t n:{3u,7u,15u,16u,31u,64u,4096u}){
 size_t stride=std::max(size_t(16),(n+15)&~size_t(15)),count=std::max(size_t(16),16384/stride);
 std::vector<uint64_t> storage((stride*count+39)/8);auto p=aligned(storage)+1;
 for(size_t i=0;i<count*stride;++i)p[i]=byte(rng());
 for(size_t b:{1u,8u,16u})measure(p,n,stride,count,b,"fixed-offset1",trials,target,methods);}
 // Single large key: no claim that independent-record AVX2 accelerates this.
 for(size_t n:{size_t(4096),size_t(65536),size_t(1)<<20,size_t(8)<<20,full?(size_t(128)<<20):(size_t(8)<<20)}){
 std::vector<uint64_t> storage((n+31)/8);auto p=aligned(storage);
 for(size_t i=0;i<n;++i)p[i]=byte(rng());measure(p,n,n,1,1,"whole-buffer",trials,target,methods);
 if(!full&&n==(size_t(8)<<20))break;}
 for(size_t extent:{size_t(16)<<10,size_t(8)<<20,full?(size_t(128)<<20):(size_t(8)<<20)}){
 size_t n=4096,count=extent/n;std::vector<uint64_t> storage((extent+31)/8);auto p=aligned(storage);for(size_t i=0;i<extent;++i)p[i]=byte(rng());for(size_t b:{1u,8u,16u})measure(p,n,n,count,b,"bulk-working-set",trials,target,methods);if(!full&&extent==(size_t(8)<<20))break;}
}

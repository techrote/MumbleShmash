// Isolated harness. No modifications to historical implementations.
#include "../wide-silicon/wide.hpp"
#include "../evolution-128/digest.hpp"
#include "../spatial-002/model.hpp"
#include "MurmurHash3.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <type_traits>
#include <map>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef PHYSICAL_XX
#define XXH_INLINE_ALL
#include "xxhash.h"
#endif
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
#include <intrin.h>
#elif defined(__x86_64__) || defined(__i386__)
#include <cpuid.h>
#endif
using B=unsigned char;
using U=std::uint32_t;
using Q=std::uint64_t;
using D=evo::D;
using Clock=std::chrono::steady_clock;
namespace fs=std::filesystem;
static constexpr Q seed0=560037;
static constexpr U hashseed=7;
static volatile Q sink=0;
static void req(bool v,const char* m){if(!v)throw std::runtime_error(m);}
static Q rng(Q& s){Q z=(s+=0x9e3779b97f4a7c15ULL);z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;z=(z^(z>>27))*0x94d049bb133111ebULL;return z^(z>>31);}
struct CPU {bool xsave=false,osxsave=false,avx=false,avx2=false;Q xcr0=0;bool enabled()const{return xsave&&osxsave&&avx&&avx2&&(xcr0&6)==6;}};
static CPU cpu(){
 CPU f;
#if defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
 int a[4];__cpuid(a,0);int max=a[0];if(max<1)return f;__cpuid(a,1);U c=U(a[2]);f.xsave=c&(1u<<26);f.osxsave=c&(1u<<27);f.avx=c&(1u<<28);
 if(f.xsave&&f.osxsave)f.xcr0=_xgetbv(0);
 if(max>=7){__cpuidex(a,7,0);f.avx2=U(a[1])&(1u<<5);}
#elif defined(__x86_64__) || defined(__i386__)
 unsigned a,b,c,d;auto max=__get_cpuid_max(0,nullptr);if(max<1)return f;__cpuid(1,a,b,c,d);f.xsave=c&(1u<<26);f.osxsave=c&(1u<<27);f.avx=c&(1u<<28);
 if(f.xsave&&f.osxsave){unsigned lo,hi;__asm__ volatile("xgetbv":"=a"(lo),"=d"(hi):"c"(0));f.xcr0=(Q(hi)<<32)|lo;}
 if(max>=7){__cpuid_count(7,0,a,b,c,d);f.avx2=b&(1u<<5);}
#endif
 return f;
}
static bool isa(){return wide::features().avx2&&evo::avx2();}
template<class T> static T portable(const B* p,size_t n,U s){
 if constexpr(std::is_same_v<T,U>)return wide::scalar(p,n,s);
 else return evo::x86(p,n,s);
}
template<class T> static T original(const B* p,size_t n,U s,std::vector<U>& a){
 // Historical aligned input copy is explicit and charged for this arm.
 a.resize(std::max(size_t(1),(n+3)/4));if(n)std::memcpy(a.data(),p,n);
 if constexpr(std::is_same_v<T,U>){U h=0;MurmurHash3_x86_32(a.data(),int(n),s,&h);return h;}
 else{U h[4]{};MurmurHash3_x86_128(a.data(),int(n),s,h);return evo::encode({h[0],h[1],h[2],h[3]});}
}
#ifdef PHYSICAL_XX
template<class T> static T other(const B* p,size_t n,U s){
 if constexpr(std::is_same_v<T,U>)return XXH32(p,n,s);
 else{auto h=XXH3_128bits_withSeed(p,n,s);D d{};evo::put(d,0,h.low64);evo::put(d,8,h.high64);return d;}
}
#endif
enum A{serial,legacy,inter4,inter8,staged,direct,masked,grouped,xx};
static const char* name(A a,int bits){
 switch(a){case serial:return "portable";case legacy:return "original-aligned-copy";case inter4:return "interleave4";case inter8:return "interleave8";case staged:return "staged8";case direct:return "direct8";case masked:return "masked8";case grouped:return "grouped-direct8";case xx:return bits==32?"XXH32":"XXH3-128";}return "invalid";
}
template<class T> static void batch(const B* p,size_t n,size_t stride,size_t count,U s,T* dst,A a){
 if constexpr(std::is_same_v<T,U>){
  wide::Path w=wide::Path::serial;
  if(a==inter8)w=wide::Path::interleaved;
  if(a==staged)w=wide::Path::automatic;
  if(a==direct||a==grouped)w=wide::Path::direct;
  if(a==masked)w=wide::Path::masked;
  wide::batch(p,n,stride,count,s,dst,w);
 }else{
  evo::Path e=evo::Path::serial;
  if(a==inter4)e=evo::Path::inter4;
  if(a==inter8)e=evo::Path::inter8;
  if(a==staged)e=evo::Path::staged;
  if(a==direct||a==grouped)e=evo::Path::direct;
  if(a==masked)e=evo::Path::masked;
  evo::batch(p,n,stride,count,s,dst,e);
 }
}
template<class T> static Q fold(const std::vector<T>& v){Q h=0;for(auto& x:v){if constexpr(std::is_same_v<T,U>)h=(h^x)*0x9e3779b185ebca87ULL+1;else for(B q:x)h=(h^q)*0x9e3779b185ebca87ULL+1;}return h;}
template<class T> static void check_records(const B* p,size_t n,size_t stride,size_t count,U s){
 std::vector<T> ref(count),got(count+1);std::vector<U> tmp;
 T canary{};std::memset(&canary,0xd7,sizeof(canary));
 for(size_t j=0;j<count;++j){ref[j]=portable<T>(p+j*stride,n,s);req(ref[j]==original<T>(p+j*stride,n,s,tmp),"historical oracle");}
 for(A a:{serial,inter4,inter8,staged,direct,masked}){
  if(a==inter4&&sizeof(T)==4)continue;
  std::fill(got.begin(),got.end(),canary);batch(p,n,stride,count,s,got.data(),a);
  req(std::equal(ref.begin(),ref.end(),got.begin())&&got[count]==canary,"batch parity or output canary");
 }
}
struct Guard {
 B* p=nullptr;size_t page=0,usable=0;
 explicit Guard(size_t n){
#ifdef _WIN32
  SYSTEM_INFO si;GetSystemInfo(&si);page=si.dwPageSize;
#else
  page=size_t(sysconf(_SC_PAGESIZE));
#endif
  usable=((n+page-1)/page)*page;
#ifdef _WIN32
  p=(B*)VirtualAlloc(nullptr,usable+2*page,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);req(p,"VirtualAlloc");
  DWORD old;req(VirtualProtect(p,page,PAGE_NOACCESS,&old)&&VirtualProtect(p+page+usable,page,PAGE_NOACCESS,&old),"VirtualProtect");
#else
  void* v=mmap(nullptr,usable+2*page,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);req(v!=MAP_FAILED,"mmap");p=(B*)v;
  req(mprotect(p,page,PROT_NONE)==0&&mprotect(p+page+usable,page,PROT_NONE)==0,"mprotect");
#endif
 }
 ~Guard(){
#ifdef _WIN32
  if(p)VirtualFree(p,0,MEM_RELEASE);
#else
  if(p)munmap(p,usable+2*page);
#endif
 }
 B* end(size_t n){return p+page+usable-n;}
 B* begin(){return p+page;}
};
static void probe(){
 auto f=cpu();std::cout<<"CPUID_XSAVE="<<f.xsave<<"\nCPUID_OSXSAVE="<<f.osxsave<<"\nCPUID_AVX="<<f.avx<<"\nCPUID_AVX2="<<f.avx2<<"\nXCR0="<<f.xcr0<<"\nOS_ENABLED_AVX2="<<f.enabled()<<"\nWIDE_DISPATCH="<<wide::features().avx2<<"\nEVO_DISPATCH="<<evo::avx2()<<"\n";
#if defined(WIDE_X86) && defined(EVO_X86)
 req(f.enabled()==isa()&&wide::features().avx2==evo::avx2(),"independent ISA gate disagreement");
 if(isa()){
  std::array<B,8*40> p{};Q s=seed0;for(auto& x:p)x=B(rng(s));U a[8];D b[8];
  // Actual guarded invocation of the frozen symbols, not only a CPUID claim.
  wide::avx8_direct(p.data(),40,40,hashseed,a);evo::avx8(p.data(),40,40,hashseed,b,true);
  for(int i=0;i<8;++i){req(a[i]==portable<U>(p.data()+40*i,40,hashseed),"wide ISA witness");req(b[i]==portable<D>(p.data()+40*i,40,hashseed),"evo ISA witness");}
  std::cout<<"GUARDED_DIRECT_SYMBOL_INVOCATION=PASS\n";
 }else std::cout<<"GUARDED_DIRECT_SYMBOL_INVOCATION=UNSUPPORTED\n";
#else
 req(!wide::features().avx2&&!evo::avx2(),"portable object unexpectedly enabled ISA");
 std::cout<<"GUARDED_DIRECT_SYMBOL_INVOCATION=NOT_RUN_NO_ISA_OBJECT\n";
#endif
 std::cout<<"FORCED_MASKED_AVAILABLE=1\n";
#ifdef PHYSICAL_XX
 std::cout<<"XXHASH_PIN=e626a72bc2321cd320e953a0ccf1584cad60f363\n";
#else
 std::cout<<"XXHASH=NOT_RUN\n";
#endif
}
static void test(){
 probe();Q s=seed0;size_t cases=0;
 req(wide::scalar((const B*)"hello",5,0)==0x248bfa47u,"Murmur32 KAT");
 for(size_t n=0;n<=65;++n)for(size_t off=0;off<32;++off)for(size_t c=0;c<=17;++c){
  size_t stride=std::max(size_t(1),n);std::vector<B> p(off+(c?c*stride:1));for(auto& x:p)x=B(rng(s));
  for(U hs:{0u,7u,0xffffffffu}){check_records<U>(p.data()+off,n,stride,c,hs);check_records<D>(p.data()+off,n,stride,c,hs);++cases;}
 }
 for(size_t n:{size_t(4095),size_t(4096),size_t(4097)})for(size_t off=0;off<32;++off)for(size_t c=0;c<=17;++c){
  std::vector<B> p(off+std::max(size_t(1),c*n));for(auto& x:p)x=B(rng(s));
  for(U hs:{0u,7u,0xffffffffu}){check_records<U>(p.data()+off,n,n,c,hs);check_records<D>(p.data()+off,n,n,c,hs);++cases;}
 }
 for(size_t n:{size_t(0),size_t(1),size_t(3),size_t(4),size_t(7),size_t(8),size_t(15),size_t(16),size_t(17),size_t(31),size_t(32),size_t(33),size_t(40),size_t(4095),size_t(4096),size_t(4097)})for(size_t c=1;c<=17;++c){
  size_t stride=std::max(size_t(1),n),bytes=c*stride;Guard g(bytes);
  for(B* p:{g.begin(),g.end(bytes)}){for(size_t i=0;i<bytes;++i)p[i]=B(rng(s));check_records<U>(p,n,stride,c,7);check_records<D>(p,n,stride,c,7);}
 }
 for(int occ=0;occ<=2;++occ){s2::Model m(256);m.initialize(occ,seed0);s2::Metrics q;auto ref=m.reference(true,q);req(ref==m.predecessor(),"canonical predecessor");req(m.run({},s2::Path::old,0).hash==ref&&m.run({},s2::Path::full,0).hash==ref,"canonical full parity");}
 std::cout<<"PASS exact-size, offsets, all partial counts, guard pages, masked, canonical byte and independent digest parity; cases="<<cases<<"\n";
}
struct Data{
 std::vector<B> storage;std::vector<size_t> lengths;size_t stride=0,offset=0,logical=0;
 size_t base()const{return (32-(reinterpret_cast<std::uintptr_t>(storage.data())&31))&31;}
 const B* p(size_t i)const{return storage.data()+base()+offset+i*stride;}
 B* p(size_t i){return storage.data()+base()+offset+i*stride;}
};
static Data data(size_t n,size_t target,size_t off,int mixed,const fs::path& fixture={}){
 Data d;size_t maxn=mixed?40:n;d.offset=off;d.stride=((maxn+off+31)/32)*32;
 size_t count=std::max(size_t(1),target/d.stride);
 std::vector<B> f;
 if(!fixture.empty()){std::ifstream in(fixture,std::ios::binary);req(bool(in),"fixture missing");f.assign(std::istreambuf_iterator<char>(in),{});req(!f.empty()&&f.size()%n==0,"fixture length");count=f.size()/n;}
 d.lengths.resize(count);d.storage.resize(count*d.stride+32);Q s=seed0;
 constexpr size_t lens[]={8,16,23,32,40};
 for(size_t i=0;i<count;++i){size_t len=mixed?lens[(i/(mixed==1?4:1))%5]:n;d.lengths[i]=len;d.logical+=len;
  if(fixture.empty()){for(size_t j=0;j<len;++j)d.p(i)[j]=B(rng(s));}else std::memcpy(d.p(i),f.data()+i*n,n);
 }
 return d;
}
struct Cost{size_t scratch=0,full8=0,tail=0;Q grouping_ns=0,gather_ns=0,hash_dispatch_ns=0,scatter_ns=0;};
static Q delta(Clock::time_point t){return Q(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-t).count());}
template<class T> static Cost execute(const Data& d,A a,size_t width,bool dependent,std::vector<T>& out,bool profile=false){
 size_t count=d.lengths.size();Cost c;std::vector<U> legacybuf;
 auto one=[&](size_t i){
  if(a==legacy)return original<T>(d.p(i),d.lengths[i],hashseed,legacybuf);
#ifdef PHYSICAL_XX
  if(a==xx)return other<T>(d.p(i),d.lengths[i],hashseed);
#endif
  return portable<T>(d.p(i),d.lengths[i],hashseed);
 };
 if(a==serial||a==legacy||a==xx){
  size_t i=0;for(size_t j=0;j<count;++j){if(!dependent)i=j;out[j]=one(i);if(dependent){U h=0;std::memcpy(&h,&out[j],4);i=(size_t(h)+i+1)%count;}}
  c.scratch=legacybuf.capacity()*sizeof(U);c.tail=count;return c;
 }
 auto run=[&](const B* p,size_t n,size_t stride,size_t k,T* dst){auto t=profile?Clock::now():Clock::time_point{};batch<T>(p,n,stride,k,hashseed,dst,a);if(profile)c.hash_dispatch_ns+=delta(t);c.full8+=k/8;c.tail+=k%(a==inter4?4:8);};
 if(a==grouped){
  auto gt=profile?Clock::now():Clock::time_point{};
  std::map<size_t,std::vector<size_t>> groups;
  for(size_t i=0;i<count;++i)groups[d.lengths[i]].push_back(i);
  if(profile)c.grouping_ns+=delta(gt);
  std::vector<B> scratch;std::vector<T> results;
  for(auto& [n,indices]:groups){c.scratch+=indices.capacity()*sizeof(size_t)+sizeof(decltype(groups)::value_type);
   for(size_t j=0;j<indices.size();){size_t k=std::min(width,indices.size()-j);auto t=profile?Clock::now():Clock::time_point{};scratch.resize(n*k);results.resize(k);
    for(size_t z=0;z<k;++z)std::memcpy(scratch.data()+z*n,d.p(indices[j+z]),n);
    if(profile)c.gather_ns+=delta(t);
    run(scratch.data(),n,n,k,results.data());
    t=profile?Clock::now():Clock::time_point{};
    for(size_t z=0;z<k;++z)out[indices[j+z]]=results[z];if(profile)c.scatter_ns+=delta(t);j+=k;
   }
  }
  c.scratch+=scratch.capacity()+results.capacity()*sizeof(T);return c;
 }
 for(size_t i=0;i<count;){auto t=profile?Clock::now():Clock::time_point{};size_t k=1;while(k<width&&i+k<count&&d.lengths[i+k]==d.lengths[i])++k;if(profile)c.grouping_ns+=delta(t);run(d.p(i),d.lengths[i],d.stride,k,out.data()+i);i+=k;}
 return c;
}
static void evict(std::vector<B>& v){Q x=0;for(size_t i=0;i<v.size();i+=64){v[i]=B(v[i]+1);x+=v[i];}sink=x;}
template<class T> static void measure(const std::string& id,const Data& d,size_t width,bool cold,bool dependent,bool single,bool mixed,int trials,std::vector<B>& eviction){
 std::vector<A> arms{serial,legacy};if(!dependent&&!single){if(sizeof(T)==16)arms.push_back(inter4);for(A a:{inter8,staged,direct,masked})arms.push_back(a);if(mixed)arms.push_back(grouped);}
#ifdef PHYSICAL_XX
 if(!dependent)arms.push_back(xx);
#endif
 auto count=d.lengths.size();std::vector<T> expected(count),output(count),otherref(count);execute(d,serial,width,dependent,expected);
#ifdef PHYSICAL_XX
 if(!dependent)execute(d,xx,width,false,otherref);
#endif
 size_t passes=cold?1:std::min(size_t(4096),std::max({size_t(1),(32768+count-1)/count,(1048576+d.logical-1)/d.logical}));
 if(single)passes=std::min(passes,std::max(size_t(1),(1048576+d.logical-1)/d.logical));
 for(auto a:arms){execute(d,a,width,dependent,output);req(output==(a==xx?otherref:expected),"pre-timing parity");}
 for(int t=0;t<trials;++t)for(size_t k=0;k<arms.size();++k){
  size_t j=(size_t(t)+(t%2?arms.size()-1-k:k))%arms.size();A a=arms[j];if(cold)evict(eviction);Cost c;Q h=0;
  auto start=Clock::now();for(size_t p=0;p<passes;++p){c=execute(d,a,width,dependent,output);h^=fold(output)+Q(p);sink=h;}auto stop=Clock::now();
  req(output==(a==xx?otherref:expected),"post-timing parity");
  auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(stop-start).count();req(ns>0,"timer");
  bool eligible=(a==direct||a==grouped||a==staged)&&isa()&&c.full8>0;
  std::cout<<id<<","<<sizeof(T)*8<<","<<name(a,int(sizeof(T)*8))<<","<<t<<","<<k<<","<<count<<","<<d.logical<<","<<d.storage.size()<<","<<d.lengths.capacity()*sizeof(size_t)<<","<<d.stride<<","<<d.offset<<","<<width<<","<<passes<<","<<ns<<","<<count*sizeof(T)<<","<<c.scratch<<","<<c.full8<<","<<c.tail<<","<<(eligible?c.full8:0)<<","<<cold<<","<<fold(output)<<"\n";
 }
}
static void bench(bool smoke,const fs::path& fixture){
 std::cout<<"case,bits,arm,trial,order,records,logical_bytes,input_storage_bytes,length_metadata_bytes,stride,offset,batch,passes,ns,output_bytes,scratch_lower_bound,full_groups8,scalar_tail_records,avx2_eligible_groups,cold_attempt,checksum\n";
 std::vector<B> eviction(smoke?1024*1024:64*1024*1024);int trials=smoke?2:7;
 auto run=[&](std::string id,size_t n,size_t target,size_t off,size_t batch,bool cold=false,int mixed=0,bool dep=false,bool single=false,fs::path f={}){
  std::cerr<<"case "<<id<<"\n";auto d=data(n,target,off,mixed,f);measure<U>(id,d,batch,cold,dep,single,mixed!=0,trials,eviction);measure<D>(id,d,batch,cold,dep,single,mixed!=0,trials,eviction);
 };
 const size_t shortset=16384;
 if(smoke){run("smoke-fixed",32,shortset,1,8);run("smoke-mixed-four",40,shortset,0,8,false,1);run("smoke-dependent",16,shortset,0,1,false,0,true);run("smoke-cold",16,shortset,0,8,true);}
 else{
  for(size_t n=8;n<=40;++n)run("fixed-"+std::to_string(n),n,shortset,0,8);
  for(size_t n:{4095u,4096u,4097u})run("fixed-"+std::to_string(n),n,shortset,0,8);
  for(size_t n:{8u,16u,23u,32u,40u,4096u}){
   for(size_t off:{1u,3u,7u,15u,31u})run("offset-"+std::to_string(n)+"-"+std::to_string(off),n,n>=4096?std::max(shortset,16*(n+off+31)):shortset,off,8);
   for(size_t b:{1u,2u,3u,4u,5u,6u,7u,8u,9u,16u})run("batch-"+std::to_string(n)+"-"+std::to_string(b),n,std::max(shortset,16*n),0,b);
  }
  for(size_t n:{16u,32u,4096u})for(size_t size:{16384u,262144u,8388608u,67108864u})for(bool cold:{false,true}){
   if(size==shortset&&!cold)continue;run("footprint-"+std::to_string(n)+"-"+std::to_string(size)+(cold?"-cold":"-warm"),n,size,0,8,cold);
  }
  for(int m:{1,2})for(size_t b:{8u,16u})run("mixed-"+std::to_string(m)+"-"+std::to_string(b),40,262144,0,b,false,m);
  for(size_t n:{4096u,1048576u,8388608u})run("single-buffer-"+std::to_string(n),n,n,0,1,false,0,false,true);
  for(size_t n:{16u,4096u})run("dependent-"+std::to_string(n),n,262144,0,1,false,0,true);
 }
 if(!fixture.empty()){
  for(auto [kind,n]:std::array<std::pair<const char*,size_t>,4>{{{"state-cell",8},{"content-cell",23},{"physical-cell",32},{"inertial-cell",38}}}){
   for(auto pattern:{"dense","thermal"}){std::string id=std::string(kind)+"-"+pattern;run("synthetic-"+id,n,0,0,8,false,0,false,false,fixture/(id+".bin"));if(smoke)break;}
   if(smoke)break;
  }
 }else if(!smoke)throw std::runtime_error("full run requires frozen fixture directory");
}
template<class T> static void component_case(const std::string& id,const Data& d,size_t b,bool mixed,int trials){
 std::vector<T> out(d.lengths.size()),ref(out.size());execute(d,serial,b,false,ref);
 std::vector<A> arms{inter8,staged,direct,masked};if(mixed)arms.push_back(grouped);
 for(int t=0;t<trials;++t)for(size_t k=0;k<arms.size();++k){
  A a=arms[(size_t(t)+(t%2?arms.size()-1-k:k))%arms.size()];
  execute(d,a,b,false,out);req(out==ref,"component warmup parity");
  auto begin=Clock::now();auto c=execute(d,a,b,false,out,true);auto total=delta(begin);
  auto f=Clock::now();auto h=fold(out);auto fold_ns=delta(f);sink=h;req(out==ref,"component parity");
  std::cout<<id<<","<<sizeof(T)*8<<","<<name(a,int(sizeof(T)*8))<<","<<t<<","<<k<<","<<d.lengths.size()<<","<<d.logical<<","<<b<<","<<total<<","<<c.grouping_ns<<","<<c.gather_ns<<","<<c.hash_dispatch_ns<<","<<c.scatter_ns<<","<<fold_ns<<","<<c.scratch<<","<<c.full8<<","<<c.tail<<","<<h<<"\n";
 }
}
static void components(bool smoke){
 std::cout<<"case,bits,arm,trial,order,records,logical_bytes,batch,profile_total_ns,grouping_ns,gather_allocation_ns,hash_dispatch_with_tails_ns,scatter_ns,output_fold_ns,scratch_lower_bound,full_groups8,scalar_tail_records,checksum\n";
 auto run=[&](std::string id,size_t n,size_t b,int mixed){auto d=data(n,262144,0,mixed);std::cerr<<"components "<<id<<"\n";component_case<U>(id,d,b,mixed!=0,smoke?2:7);component_case<D>(id,d,b,mixed!=0,smoke?2:7);};
 if(smoke){run("component-mixed-1-8",40,8,1);return;}
 for(size_t n:{8u,16u,32u,40u})run("component-fixed-"+std::to_string(n),n,8,0);
 for(int m:{1,2})for(size_t b:{8u,16u})run("component-mixed-"+std::to_string(m)+"-"+std::to_string(b),40,b,m);
}
static void spatial(bool smoke){
 std::cout<<"case,arm,trial,order,ns,bytes,records,retained_bytes,scratch_capacity,journal_capacity,root_lo,root_hi,profile_leaf_encode_ns,profile_leaf_mix_ns,profile_parent_ns,profile_root_ns\n";
 for(int side:{256,512})for(int occ:{0,1,2}){
  if(smoke&&(side!=256||occ!=1))continue;
  s2::Model initial(side);initial.initialize(occ,seed0);s2::Metrics m;auto ref=initial.reference(true,m);
  req(initial.predecessor()==ref,"spatial old predecessor");
  std::string id="canonical-"+std::to_string(side)+"-"+std::to_string(occ);std::cerr<<"case "<<id<<"\n";
  for(int t=0;t<(smoke?2:7);++t)for(int k=0;k<2;++k){
   bool packed=(t+k)%2;auto p=packed?s2::Path::full:s2::Path::old;
   auto model=initial;req(model.run({},p,0).hash==ref,"canonical warmup");
   auto start=Clock::now();auto result=model.run({},p,0);auto stop=Clock::now();
   s2::Metrics q;req(result.hash==ref&&model.reference(true,q)==ref&&result.bytes==m.bytes&&result.met.records==m.records,"canonical post-timing byte/digest/shape parity");
   model.account(result);auto prof=model.run({},p,0,true);req(prof.hash==ref,"profile parity");
   auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(stop-start).count();req(ns>0,"spatial timer");
   std::cout<<id<<","<<(packed?"packed-full":"old-full")<<","<<t<<","<<k<<","<<ns<<","<<result.bytes<<","<<result.met.records<<","<<result.retained<<","<<result.scratch<<","<<result.journal<<","<<ref[0]<<","<<ref[1]<<","<<prof.met.leaf_encode<<","<<prof.met.leaf_mix<<","<<prof.met.parents<<","<<prof.met.global<<"\n";
  }
 }
}
int main(int argc,char** argv){
 try{req(argc>=2,"--probe | --test | --bench | --components | --spatial [--smoke] [--fixtures PATH]");std::string mode=argv[1];bool smoke=false;fs::path fixtures;
  for(int i=2;i<argc;++i){std::string x=argv[i];if(x=="--smoke")smoke=true;else if(x=="--fixtures"&&i+1<argc)fixtures=argv[++i];else throw std::runtime_error("unknown option");}
  if(mode=="--probe")probe();else if(mode=="--test")test();else if(mode=="--bench")bench(smoke,fixtures);else if(mode=="--components")components(smoke);else if(mode=="--spatial")spatial(smoke);else throw std::runtime_error("unknown mode");
  return 0;
 }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
}

#include "digest.hpp"
#include "MurmurHash3.h"
#include "adapters.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
using namespace evo;
using Z=std::size_t;
using Clock=std::chrono::steady_clock;
static void require(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
static std::string hex(const D& d){const char* t="0123456789abcdef";std::string s;for(B v:d){s+=t[v>>4];s+=t[v&15];}return s;}
static D original86(const B* p,Z n,U seed) noexcept {alignas(16) U h[4]{};MurmurHash3_x86_128(p,int(n),seed,h);return encode({h[0],h[1],h[2],h[3]});}
static D original64(const B* p,Z n,U seed) noexcept {alignas(16) Q h[2]{};MurmurHash3_x64_128(p,int(n),seed,h);D d{};put(d,0,h[0]);put(d,8,h[1]);return d;}
static constexpr Path paths[]={Path::serial,Path::inter4,Path::inter8,Path::staged,Path::direct,Path::masked};
static void tests(){
 std::mt19937_64 rng(0xe128002);
 for(U seed:{0u,1u,0xffffffffu,0x80000000u})for(Z n=0;n<=257;++n){
  for(Z offset=0;offset<16;++offset){
   std::vector<B> v(n+offset);for(auto& b:v)b=B(rng());const B* p=n?v.data()+offset:nullptr;
   for(auto f:portable)require(f(p,n,seed)==f(p,n,seed),"determinism");
#ifndef EVO_SANITIZE
   if constexpr(std::endian::native==std::endian::little){
    std::vector<Q> aligned(std::max<Z>(1,(n+7)/8));if(n)std::memcpy(aligned.data(),p,n);auto a=reinterpret_cast<const B*>(aligned.data());
    require(x86(p,n,seed)==original86(a,n,seed),"x86 native parity");require(x64(p,n,seed)==original64(a,n,seed),"x64 native parity");
   }
#endif
  }
  for(Z count:{1u,3u,4u,7u,8u,9u,16u,17u}){
   const Z stride=std::max<Z>(1,n+3),offset=(n+count)%16;
   std::vector<B> v(offset+(count-1)*stride+std::max<Z>(n,1));for(auto& b:v)b=B(rng());auto p=v.data()+offset;
   std::vector<D> got(count),want(count);for(Z j=0;j<count;++j)want[j]=x86(p+j*stride,n,seed);
   for(auto path:paths){batch(p,n,stride,count,seed,got.data(),path);require(got==want,"batch parity");}
  }
 }
 std::cout<<"PASS portable determinism, native parity (unless sanitizer), exact-end offsets, batch parity; AVX2="<<avx2()<<"\n";
}
static void digest_stream(){
 U seed;std::string s;
 while(std::cin>>seed>>s){require(s=="-"||s.size()%2==0,"bad hex");Z n=s=="-"?0:s.size()/2;
  std::vector<B> v(n);for(Z i=0;i<n;++i)v[i]=B(std::stoul(s.substr(i*2,2),nullptr,16));
  for(Z j=0;j<portable.size();++j){if(j)std::cout<<' ';std::cout<<hex(portable[j](v.data(),n,seed));}std::cout<<'\n';
 }
}
struct Alg {std::string name;unsigned bits;Hash own=nullptr; mshbench::Hash control=nullptr;Path path=Path::serial;bool batching=false;};
static D scalar(const Alg& a,const B* p,Z n){
 if(a.own)return a.own(p,n,0);
 if(a.control){auto d=a.control(p,n);D r{};std::copy_n(d.begin(),16,r.begin());return r;}
 return x86(p,n,0);
}
static std::vector<Alg> algorithms(){
 std::vector<Alg> a={{"murmur3-x86-128-original",128,original86},{"murmur3-x64-128-original",128,original64},{"murmur3-x86-128-portable",128,x86},{"murmur3-x64-128-portable",128,x64},{"msh-evo-cross64-v1",128,cross64},{"msh-evo-ring32-v1",128,ring32}};
 auto c=mshbench::registry(mshbench::cpu_features());mshbench::check_known_answers(c);
 for(auto& q:c)if(std::string_view(q.id)=="xxh3-128"||std::string_view(q.id)=="cybersand-fnv-style"||std::string_view(q.id)=="xxh3-64"||std::string_view(q.id)=="crc32c-sse42"||std::string_view(q.id)=="sha256-picosha2"){
  if(q.hash)a.push_back({q.id,q.bits,nullptr,q.hash});else std::cerr<<"UNAVAILABLE "<<q.id<<" "<<q.missing<<"\n";}
 for(auto p:paths)a.push_back({std::string("historical-x86-128-")+path_name(p),128,nullptr,nullptr,p,true});
 return a;
}
static void timing(std::string label,std::vector<B> data,std::vector<Z> sizes,Z stride,bool dependent,Z group,bool mixed){
 auto a=algorithms();std::mt19937 rng(128002);std::vector<Z> order(a.size());std::iota(order.begin(),order.end(),0);
 Z count=sizes.size(),rounds=std::max<Z>(1,std::min<Z>(64,1048576/(count*stride))),records=count*rounds;
 std::vector<D> out(records);Q bytes=std::accumulate(sizes.begin(),sizes.end(),Q(0))*rounds;
 for(unsigned trial=0;trial<5;++trial){std::shuffle(order.begin(),order.end(),rng);
  for(Z id:order){auto& alg=a[id];if(dependent&&alg.batching)continue;
   if(alg.batching&&(alg.path==Path::staged||alg.path==Path::direct)&&!avx2())continue;
   Z at=0,idx=0;const auto start=Clock::now();
   for(Z r=0;r<rounds;++r){
    if(dependent){for(Z i=0;i<count;++i){out[at]=scalar(alg,data.data()+idx*stride,sizes[idx]);idx=Z(load<Q>(out[at].data())%count);++at;}}
    else if(alg.batching){
     for(Z j=0;j<count;){Z k=1;if(!mixed)k=std::min(group,count-j);else while(k<group&&j+k<count&&sizes[j+k]==sizes[j])++k;
      batch(data.data()+j*stride,sizes[j],stride,k,0,out.data()+at,alg.path);j+=k;at+=k;}
    }else for(Z j=0;j<count;++j)out[at++]=scalar(alg,data.data()+j*stride,sizes[j]);
   }
   const auto ns=std::chrono::duration<double,std::nano>(Clock::now()-start).count();
   Q guard=0;for(auto& d:out)for(B b:d)guard=guard*131+b;
   std::cout<<label<<','<<alg.name<<','<<alg.bits<<','<<trial<<','<<records<<','<<bytes<<','<<stride<<','<<group<<','<<ns/records<<','<<double(bytes)/ns<<','<<guard<<"\n";
  }
 }
}
static void header(){std::cout<<"case,algorithm,bits,trial,records,bytes,stride,group,ns_per_record,gb_per_s,guard\n";auto c=mshbench::cpu_features();std::cerr<<"CPU "<<c.brand<<" AVX2 "<<avx2()<<"\n";}
template<Z N,class F>
static void inline_one(const char* name,const B* data,Z stride,Z count,Z rounds,unsigned trial,F fn){
 const Z records=count*rounds;std::vector<D> out(records);Z at=0;
 const auto start=Clock::now();
 for(Z r=0;r<rounds;++r)for(Z i=0;i<count;++i)out[at++]=fn(data+i*stride);
 const auto ns=std::chrono::duration<double,std::nano>(Clock::now()-start).count();
 Q guard=0;for(auto& d:out)for(B b:d)guard=guard*131+b;
 // guard is emitted below, consuming every materialized digest outside the measured interval
 std::cout<<"inline-specialized-"<<N<<','<<name<<",128,"<<trial<<','<<records<<','<<Q(N)*records<<','<<stride<<",1,"<<ns/records<<','<<double(Q(N)*records)/ns<<','<<guard<<"\n";
}
template<Z N>
static void inline_set(std::mt19937_64& data_rng){
 const Z stride=(N+15)&~Z(15),count=4096,rounds=std::max<Z>(1,std::min<Z>(64,1048576/(count*stride)));
 std::vector<B> d(count*stride);for(auto& b:d)b=B(data_rng());
 std::array<unsigned,4> order={0,1,2,3};std::mt19937 order_rng(0x128002u+unsigned(N));
 for(unsigned trial=0;trial<5;++trial){std::shuffle(order.begin(),order.end(),order_rng);for(unsigned id:order)switch(id){
  case 0:inline_one<N>("murmur3-x64-128-portable-inline",d.data(),stride,count,rounds,trial,[](const B* p){return x64(p,N,0);});break;
  case 1:inline_one<N>("msh-evo-cross64-v1-inline",d.data(),stride,count,rounds,trial,[](const B* p){return cross64(p,N,0);});break;
  case 2:inline_one<N>("murmur3-x86-128-portable-inline",d.data(),stride,count,rounds,trial,[](const B* p){return x86(p,N,0);});break;
  default:inline_one<N>("msh-evo-ring32-v1-inline",d.data(),stride,count,rounds,trial,[](const B* p){return ring32(p,N,0);});break;
 }}
}
static void bench(){
 header();std::mt19937_64 rng(128002);
 auto go=[&](Z n,Z count,Z group,bool dep,bool mixed,const char* suffix){Z stride=(n+15)&~Z(15);std::vector<Z> sizes(count,n);
  if(mixed)for(Z i=0;i<count;++i)sizes[i]=std::array<Z,6>{8,16,23,32,38,40}[(i/4)%6];
  std::vector<B> d(count*stride);for(auto& b:d)b=B(rng());
  timing(std::to_string(n)+"-"+std::to_string(group)+"-"+suffix,std::move(d),std::move(sizes),stride,dep,group,mixed);};
 for(Z n:{8u,16u,23u,32u,38u,40u,4096u}){go(n,n==4096?2048:4096,4,false,false,"batch");go(n,n==4096?2048:4096,8,false,false,"batch");if(n!=4096)go(n,1024,1,true,false,"dependent");}
 go(40,4096,8,false,true,"mixed-contiguous-grouping");
 inline_set<8>(rng);inline_set<16>(rng);inline_set<23>(rng);inline_set<32>(rng);inline_set<38>(rng);inline_set<40>(rng);
 for(Z n:{65536u,1048576u,8388608u})go(n,1,1,false,false,"single");
}
static void fixture(const char* file,Z n,Z count){
 require(n>0&&count>0&&n<=1024&&count<=1048576,"fixture dimensions");std::ifstream f(file,std::ios::binary);require(bool(f),"fixture open");Z stride=(n+15)&~Z(15);
 std::vector<B> d(stride*count);for(Z i=0;i<count;++i)require(bool(f.read(reinterpret_cast<char*>(d.data()+i*stride),n)),"fixture short");require(f.peek()==EOF,"fixture trailing");
 header();timing("synthetic-fixture",std::move(d),std::vector<Z>(count,n),stride,false,8,false);
}
int main(int argc,char** argv){try{std::string cmd=argc>1?argv[1]:"";
 if(cmd=="--test")tests();else if(cmd=="--digest")digest_stream();else if(cmd=="--bench")bench();else if(cmd=="--fixture"&&argc==5)fixture(argv[2],std::stoull(argv[3]),std::stoull(argv[4]));else throw std::runtime_error("use --test/--digest/--bench/--fixture");
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}return 0;}

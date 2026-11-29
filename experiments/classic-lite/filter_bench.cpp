#include "candidate.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>
#include <vector>
using namespace msh_classic;
extern "C" bool cl_filter(const Digest&,const Digest&,const Byte*,const Byte*,std::size_t);
extern "C" bool cl_equal(const Digest&,const Digest&,const Byte*,const Byte*,std::size_t);
using Fn=bool(*)(const Digest&,const Digest&,const Byte*,const Byte*,std::size_t);
struct Slot{std::vector<Byte>a,b;Digest x,y;};
struct Case{std::size_t n;unsigned mode;std::vector<Slot> slots;};
int main(){
    const char* labels[]={"equal","forced-collision-first-byte","forced-collision-last-byte","digest-miss"};
    std::mt19937 gen(20261129);
    std::vector<Case> cases;
    for(std::size_t n:{16u,32u,128u,512u,4096u})for(unsigned mode=0;mode<4;++mode){
        Case c{n,mode,{}};
        for(unsigned i=0;i<256;++i){
            Slot s; s.a.resize(n);for(auto& v:s.a)v=Byte(gen());s.b=s.a;
            if(mode==1||mode==3)s.b[0]^=1;
            if(mode==2)s.b[n-1]^=1;
            s.x=lite64(s.a.data(),n);s.y=mode==3?lite64(s.b.data(),n):s.x;
            if(mode==3&&s.x==s.y)throw std::runtime_error("unexpected miss collision");
            const bool expected=mode==0;
            if(cl_filter(s.x,s.y,s.a.data(),s.b.data(),n)!=expected ||
               cl_equal(s.x,s.y,s.a.data(),s.b.data(),n)!=expected)throw std::runtime_error("filter verification");
            c.slots.push_back(std::move(s));
        }
        cases.push_back(std::move(c));
    }
    std::vector<std::pair<unsigned,unsigned>> jobs;
    for(unsigned i=0;i<cases.size();++i)for(unsigned j=0;j<2;++j)jobs.emplace_back(i,j);
    const Fn fns[]={cl_equal,cl_filter};const char* ops[]={"canonical-equality","precomputed-lite-hit-then-equality"};
    constexpr unsigned calls=32768;
    std::cout<<"trial,order,operation,scenario,length,slots,calls,elapsed_ns,accepted_hits\n";
    for(unsigned t=0;t<5;++t){
        std::shuffle(jobs.begin(),jobs.end(),gen);unsigned order=0;
        for(auto [i,j]:jobs){const auto& c=cases[i];const auto fn=fns[j];unsigned witness=0;
            const auto start=std::chrono::steady_clock::now();
            for(unsigned k=0;k<calls;++k){const auto& s=c.slots[k&255];witness+=fn(s.x,s.y,s.a.data(),s.b.data(),c.n);}
            const auto elapsed=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-start).count();
            if(elapsed<=0||witness!=(c.mode==0?calls:0))throw std::runtime_error("filter timing witness");
            std::cout<<t<<','<<order++<<','<<ops[j]<<','<<labels[c.mode]<<','<<c.n<<",256,"<<calls<<','<<elapsed<<','<<witness<<'\n';
        }
    }
}

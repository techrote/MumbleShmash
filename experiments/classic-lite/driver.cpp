#include "candidate.hpp"
#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
using namespace msh_classic;
static unsigned nibble(char c) {
    if(c>='0'&&c<='9') return unsigned(c-'0');
    if(c>='a'&&c<='f') return unsigned(c-'a'+10);
    throw std::runtime_error("bad input hex");
}
static std::string hex(const Digest& d,unsigned bits) {
    std::string s; constexpr char table[]="0123456789abcdef";
    for(unsigned i=0;i<bits/8;++i) {s+=table[d[i]>>4];s+=table[d[i]&15];}
    return s;
}
static void forced_collision() {
    std::array<Byte,16> a{},b{};
    a[0]=1;a[8]=2;b[0]=2;b[8]=1;
    for(U32 seed:{0u,1u,0xffffffffu}) {
        if(lite64(a.data(),a.size(),seed)!=lite64(b.data(),b.size(),seed))
            throw std::runtime_error("predicted Lite collision missing");
        if(verified_lite_hit(a.data(),a.size(),b.data(),b.size(),seed) ||
           !verified_lite_hit(a.data(),a.size(),a.data(),a.size(),seed) ||
           verified_lite_hit(a.data(),a.size(),a.data(),a.size()-1,seed))
            throw std::runtime_error("equality filter regression");
        const Digest forced{};
        if(verify_precomputed_hit(forced,forced,a.data(),a.size(),b.data(),b.size()) ||
           !verify_precomputed_hit(forced,forced,a.data(),a.size(),a.data(),a.size()) ||
           verify_precomputed_hit(forced,forced,a.data(),a.size(),a.data(),a.size()-1))
            throw std::runtime_error("forced collision bypassed equality");
        // Replacement/stale candidate cannot reuse different canonical bytes.
        auto replacement=a;replacement[7]=0xff;
        if(verify_precomputed_hit(forced,forced,a.data(),a.size(),replacement.data(),replacement.size()))
            throw std::runtime_error("replacement incorrectly accepted");
        if(!verified_lite_hit(nullptr,0,nullptr,0,seed)) throw std::runtime_error("empty equality");
    }
}
int main(int argc,char** argv) {
    try {
        if(argc!=2) throw std::runtime_error("use --batch or --filter-test");
        std::string_view mode=argv[1];
        if(mode=="--filter-test") {forced_collision();std::cout<<"PASS: predicted Lite permutation and forced digest collision rejected by equality\n";return 0;}
        if(mode!="--batch") throw std::runtime_error("unknown mode");
        std::ios::sync_with_stdio(false);std::cin.tie(nullptr);
        U64 seed=0;unsigned off=0;std::string key;
        while(std::cin>>seed>>off>>key) {
            if(seed>0xffffffffULL || off>63) throw std::runtime_error("bad seed/offset");
            if(key=="-") key.clear();
            if(key.size()%2) throw std::runtime_error("odd hex");
            const auto n=key.size()/2;
            // Exact requested allocation boundary; no readable padding after input.
            auto storage=std::make_unique<Byte[]>(n+off);
            Byte* p=n||off?storage.get()+off:nullptr;
            for(std::size_t i=0;i<n;++i) p[i]=Byte((nibble(key[2*i])<<4)|nibble(key[2*i+1]));
            for(unsigned j=0;j<hashes.size();++j) {
                const auto d=hashes[j](p,n,U32(seed));
                if(d!=hashes[j](p,n,U32(seed))) throw std::runtime_error("nondeterminism");
                if(j) std::cout<<',';
                std::cout<<hex(d,widths[j]);
            }
            std::cout<<'\n';
        }
        if(!std::cin.eof()) throw std::runtime_error("malformed batch");
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}

#include "adapters.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
using namespace mshbench;
using Clock=std::chrono::steady_clock;
static_assert(Clock::is_steady);
constexpr std::uint64_t input_seed=0xc0ffee1234abcdefull, order_seed=0x1029384756abcdefull;
std::uint64_t next(std::uint64_t& s) {
    auto z=(s+=0x9e3779b97f4a7c15ull);
    z=(z^(z>>30))*0xbf58476d1ce4e5b9ull;
    z=(z^(z>>27))*0x94d049bb133111ebull; return z^(z>>31);
}
std::string csv(std::string_view s) {
    std::string r="\""; for(char c:s) {if(c=='"') r+='"'; r+=c;} return r+'"';
}
struct Case {
    const char* mode;
    std::size_t length, offset, stride, slots, count;
    bool dependent;
};
Case make_case(const char* mode,std::size_t len,std::size_t off,std::size_t bytes,std::size_t calls,bool dep) {
    auto stride=std::max<std::size_t>(64,(len+off+63)/64*64);
    auto slots=std::max<std::size_t>(1,bytes/stride);
    // Power-of-two slot count for a division-free dependent pointer lookup.
    std::size_t power=1; while(power<=slots/2) power*=2;
    if(dep) slots=power;
    if(std::string_view(mode).starts_with("bulk")) calls=std::max(calls,slots);
    return {mode,len,off,stride,slots,calls,dep};
}
std::uint64_t fold(const Digest& d) {
    std::uint64_t w[4]; std::memcpy(w,d.data(),32); return w[0]^w[1]^w[2]^w[3];
}
// Every returned digest contributes to an emitted checksum. Separate adapter TU and no LTO.
struct Result {std::int64_t ns; std::uint64_t witness;};
Result measure(const Algorithm& a,const Case& c,const Byte* data,std::size_t calls) {
    std::uint64_t lane[4]{}; std::size_t slot=0;
    const auto start=Clock::now();
    if(c.dependent) {
        std::uint64_t dep=0;
        for(std::size_t i=0;i<calls;++i) {
            auto h=fold(a.hash(data+slot*c.stride+c.offset,c.length));
            dep=h; lane[i&3]+=h; slot=static_cast<std::size_t>(dep)&(c.slots-1);
        }
    } else {
        for(std::size_t i=0;i<calls;++i) {
            auto h=fold(a.hash(data+slot*c.stride+c.offset,c.length));
            lane[i&3]+=h; if(++slot==c.slots) slot=0;
        }
    }
    const auto finish=Clock::now();
    return {std::chrono::duration_cast<std::chrono::nanoseconds>(finish-start).count(),
            lane[0]+3*lane[1]+5*lane[2]+7*lane[3]+static_cast<std::uint64_t>(slot)};
}
void inventory(const Cpu& c,const std::vector<Algorithm>& a) {
    std::cout<<"algorithm,bits,revision,seed,dispatch,status,reason,alignment,cpu,x86,cpuid_sse42,cpuid_aes,cpuid_pclmul,cpuid_sha,cpuid_avx,cpuid_avx2,cpuid_avx512f,cpuid_osxsave,cpuid_ssse3,cpuid_sse41\n";
    for(const auto& x:a)
        std::cout<<csv(x.id)<<','<<x.bits<<','<<csv(x.revision)<<','<<csv(x.seed)<<','<<csv(x.dispatch)<<','
                 <<(x.hash?"available":"unavailable")<<','<<csv(x.missing)<<','<<x.alignment<<','<<csv(c.brand)<<','
                 <<c.x86<<','<<c.sse42<<','<<c.aes<<','<<c.pclmul<<','<<c.sha<<','<<c.avx<<','<<c.avx2<<','<<c.avx512f<<','<<c.osxsave<<','<<c.ssse3<<','<<c.sse41<<'\n';
}
void run(std::string_view profile,const std::vector<Algorithm>& a) {
    const bool smoke=profile=="--smoke", full=profile=="--full";
    unsigned trials=smoke?3:(full?7:5);
    std::size_t small=16*1024, large=smoke?256*1024:(full?128*1024*1024:8*1024*1024);
    std::vector<Case> cases;
    const std::size_t lens[]={0,1,2,3,4,5,7,8,9,12,15,16,17,24,31,32,33,63,64,65,127,128,129,255,256,257,511,512,513,4095,4096,4097};
    for(auto n:lens) {
        auto count=smoke?std::size_t(256):std::max<std::size_t>(1024,(full?8*1024*1024:1024*1024)/std::max<std::size_t>(1,n));
        count=std::min(count,full?std::size_t(262144):std::size_t(32768));
        cases.push_back(make_case("dependent",n,0,small,count,true));
        cases.push_back(make_case("independent",n,0,small,count,false));
    }
    for(auto n:{8u,16u,32u,64u,512u,4096u})
        for(auto off:{1u,7u,15u,16u})
            cases.push_back(make_case("independent",n,off,small,smoke?256:4096,false));
    cases.push_back(make_case("bulk-small",4096,0,small,smoke?64:2048,false));
    cases.push_back(make_case("bulk-large",4096,0,large,smoke?64:large/4096,false));
    // Data allocated and generated once, outside all measured intervals.
    auto owner=std::make_unique<Byte[]>(large+64);
    void* aligned=owner.get(); auto space=large+64;
    if(!std::align(64,large,aligned,space)) throw std::runtime_error("alignment failed");
    auto data=static_cast<Byte*>(aligned);
    auto s=input_seed;
    for(std::size_t i=0;i<large;i+=8) {auto v=next(s);for(unsigned j=0;j<8;++j) data[i+j]=static_cast<Byte>(v>>(8*j));}
    struct Job {std::size_t alg,which;};
    std::vector<Job> jobs;
    for(std::size_t i=0;i<a.size();++i) for(std::size_t j=0;j<cases.size();++j) jobs.push_back({i,j});
    std::cout<<"profile,trial,order,algorithm,bits,mode,length,offset,stride,slots,working_set_bytes,calls,input_seed,order_seed,worker_count,warm_calls,status,elapsed_ns,witness\n";
    auto rng=order_seed;
    for(unsigned t=0;t<trials;++t) {
        // Explicit Fisher-Yates for reproducibility across standard-library implementations.
        for(std::size_t j=jobs.size();j>1;--j) std::swap(jobs[j-1],jobs[next(rng)%j]);
        std::size_t order=0;
        for(auto job:jobs) {
            const auto& x=a[job.alg]; const auto& c=cases[job.which];
            const char* status=!x.hash?"unavailable":(c.offset%x.alignment?"unsupported_alignment":"ok");
            auto warm=std::min(c.count,std::max<std::size_t>(c.slots,64));
            std::cout<<profile.substr(2)<<','<<t<<','<<order++<<','<<x.id<<','<<x.bits<<','<<c.mode<<','<<c.length<<','<<c.offset<<','
                     <<c.stride<<','<<c.slots<<','<<c.slots*c.stride<<','<<c.count<<','<<input_seed<<','<<order_seed<<",1,";
            if(std::string_view(status)!="ok") {std::cout<<0<<','<<status<<",,\n";continue;}
            // Emit the warm-up witness too, so the optimiser cannot discard its hashes.
            auto w=measure(x,c,data,warm); auto result=measure(x,c,data,c.count);
            if(result.ns<=0) throw std::runtime_error("timer resolution insufficient");
            std::cout<<warm<<",ok,"<<result.ns<<','<<(result.witness+3*w.witness)<<'\n';
        }
    }
}
}
int main(int argc,char** argv) {
    try {
        std::string_view arg=argc==2?argv[1]:"--help";
        if(arg=="--help") {
            std::cout<<"msh_bench --inventory | --check | --smoke | --quick | --full\n"
                       "CSV to stdout; errors to stderr. Use run.py for full evidence capture.\n"
                       "Profiles: smoke (3 trials, 256 KiB), quick (5 trials, 8 MiB), full (7 trials, 128 MiB).\n";
            return argc<=2?0:2;
        }
        const auto cpu=cpu_features(); const auto a=registry(cpu);
        if(arg=="--inventory") {inventory(cpu,a);return 0;}
        if(arg!="--check" && arg!="--smoke" && arg!="--quick" && arg!="--full") throw std::runtime_error("unknown argument; see --help");
        check_known_answers(a);
        if(arg=="--check") {
            for(const auto& x:a) std::cout<<x.id<<": "<<(!x.hash?"UNAVAILABLE":(x.bits?"KAT + offset PASS":"CONTROL"))<<' '<<x.missing<<'\n';
        } else run(arg,a);
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}

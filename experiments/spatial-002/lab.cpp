#include "model.hpp"
#include <fstream>
#include <cstdlib>
#include <iterator>
#include <iomanip>
#include <sstream>
#include <string>
#include <tuple>
#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif
using namespace s2;
using Clock=std::chrono::steady_clock;
static std::string hex(D128 d){
    std::ostringstream out;out<<std::hex<<std::setfill('0')<<std::setw(16)<<d[0]<<std::setw(16)<<d[1];return out.str();
}
static U64 peak_rss(){
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS p{};p.cb=sizeof(p);
    return GetProcessMemoryInfo(GetCurrentProcess(),&p,sizeof(p))?U64(p.PeakWorkingSetSize):0;
#else
    rusage r{};if(getrusage(RUSAGE_SELF,&r))return 0;
#if defined(__APPLE__)
    return U64(r.ru_maxrss);
#else
    return U64(r.ru_maxrss)*1024;
#endif
#endif
}
static Op setop(int l,int s,U64 seed){Op o;o.kind=Op::set;o.leaf=l;o.slot=s;o.p=payload(seed);return o;}

// Independent logical replay: absolute-coordinate ordered records and an
// independent allocated-chunk map. This is not the indexed cache state and
// never reads Model entries, cached generations or the dirty journal.
struct Logical {
    std::map<Coord,Payload> records;
    std::map<Coord,bool> allocated;
    Meta meta{};
    static Coord coord(int id,int slot){
        int c=id/16,l=id%16;
        return {-128+128*(c/2)+32*(l%4)+(slot%32),-128+128*(c%2)+32*(l/4)+(slot/32)};
    }
    static Coord chunk(Coord p){return {p.first<0?-1:0,p.second<0?-1:0};}
    std::optional<Payload> read(Coord p)const{
        auto i=records.find(p);if(i==records.end())return {};return i->second;
    }
    void write(Coord p,std::optional<Payload> value){
        if(value){allocated.try_emplace(chunk(p),false);records[p]=*value;}
        else records.erase(p);
    }
    void apply(const Op& o){
        auto a=coord(o.leaf,o.slot),b=coord(o.other_leaf<0?o.leaf:o.other_leaf,o.other);
        auto c=chunk(a);
        switch(o.kind){
        case Op::set:write(a,o.p);break;
        case Op::erase:records.erase(a);break;
        case Op::thermal:{auto value=read(a).value_or(Payload{});value[6]^=255;value[7]^=128;write(a,value);break;}
        case Op::move:if(a!=b){auto value=read(a);if(value){write(b,value);records.erase(a);}}break;
        case Op::swap:{auto va=read(a),vb=read(b);write(a,vb);write(b,va);break;}
        case Op::alloc:allocated.try_emplace(c,false);break;
        case Op::drop:{
            allocated.erase(c);
            for(auto it=records.begin();it!=records.end();){
                if(chunk(it->first)==c)it=records.erase(it);else ++it;
            }break;}
        case Op::awake:allocated[c]=bool(o.slot);break;
        case Op::meta:meta=o.m;break;
        }
    }
    D128 full()const{
        mshfs::World w(-128,-128,256,32,Mixer::murmur128);
        w.meta(meta);
        for(auto [c,awake]:allocated){w.allocate(c);w.awake(c,awake);}
        for(auto& [c,p]:records)w.set(c.first,c.second,p);
        Stats s;return w.full(s);
    }
};
static void logical_test(){
    U64 seed=56037;
    Model m(256);Logical q;
    for(int n=0;n<768;++n){
        std::vector<Op> ops;
        for(int j=0;j<1+n%4;++j){
            Op o;o.kind=Op::K(rng(seed)%9);o.leaf=int(rng(seed)%64);
            o.slot=int(rng(seed)%1024);o.other_leaf=int(rng(seed)%64);o.other=int(rng(seed)%1024);
            o.p=payload(rng(seed));o.m={rng(seed),rng(seed),rng(seed),bool(rng(seed)&1)};
            ops.push_back(o);
            if(n%5==0)ops.push_back(o);
        }
        for(auto& o:ops)q.apply(o);
        auto r=m.run(ops,n%3==0?Path::full:Path::verified,.25);
        require(r.hash==q.full(),"independent mutation replay mismatch");
        if(n%128==0)std::cout<<"logical "<<n<<" "<<hex(r.hash)<<"\n";
        if(n%64==0){Model saved=m;Logical snapshot=q;Op o=setop(0,0,rng(seed));q.apply(o);m.run({o},Path::verified,0);
            m=saved;q=snapshot;m.invalidate();require(m.run({},Path::verified,0).hash==q.full(),"independent rollback");
        }
    }
}

static void test(){
    logical_test();
    U64 seed=1234;
    // Exercise every length/tail, offsets and byte value using independent mixer.
    for(int n=0;n<256;++n)for(int off=0;off<16;++off){
        Bytes b(std::size_t(n+off+1));for(auto& p:b)p=B(rng(seed));
        View v(b.data()+off,std::size_t(n));require(murmur(v)==reference_mix(v),"reference mix parity");
    }
    Model m(256);m.initialize(1,seed);auto initial=m.run({},Path::verified,0);
    require(initial.hash==m.predecessor(),"predecessor initial root");
    std::cout<<"initial "<<hex(initial.hash)<<"\n";
    // All 128 payload bits and signed coordinate boundaries, including temperature-only.
    for(int b=0;b<128;++b){
        Op o=setop(0,0,0);o.p={};o.p[b/8]=B(1u<<(b%8));
        auto a=m.run({o},Path::verified,0);
        require(a.hash==m.predecessor(),"predecessor field parity");
        std::cout<<"bit "<<b<<" "<<hex(a.hash)<<"\n";
    }
    for(int id:{0,3,15,16,31,32,63})for(int slot:{0,31,32,1023}){
        auto a=m.run({setop(id,slot,rng(seed))},Path::verified,0);
        require(a.hash==m.predecessor(),"coordinate parity");
    }
    Op move=setop(0,0,0);move.kind=Op::move;move.other_leaf=16;move.other=3;
    auto moved=m.run({move},Path::verified,0);require(moved.hash==m.predecessor(),"cross chunk move");
    move.kind=Op::swap;auto swapped=m.run({move},Path::verified,0);require(swapped.hash==m.predecessor(),"cross chunk swap");
    Model saved=m;
    for(int i=0;i<512;++i){
        int leaf=int(rng(seed)%64);int slot=int(rng(seed)%1024);U64 value=rng(seed);Op o=setop(leaf,slot,value);
        o.kind=Op::K(rng(seed)%9);o.other=int(rng(seed)%1024);
        o.m={rng(seed),rng(seed),rng(seed),bool(rng(seed)&1)};
        auto a=m.run({o,o},Path::verified,0);
        require(a.hash==m.predecessor(),"independent predecessor root");
        if(i%64==0)std::cout<<"property "<<i<<" "<<hex(a.hash)<<"\n";
    }
    // Deliberate invalidation omission must be detected, not merely compare two
    // shared incremental paths.
    Model broken=saved;broken.test_omit_invalidation();
    auto faulty=broken.run({},Path::inc,0);
    Metrics q;require(faulty.hash!=broken.reference(true,q),"omission not detected");
    require(!broken.exact(saved),"forced collision exact equality false accept");
    Model recovered=broken;recovered.invalidate();require(recovered.run({},Path::verified,0).hash==broken.reference(true,q),"unknown journal full rebuild");
    // Forced matching digest: equality must still reject unequal logical state.
    const auto forced=initial.hash;require(!exact_filter128(forced,forced,broken,saved),"forced collision");
    Session s(saved);auto t=s.capture();require(s.complete(t),"valid ticket");
    auto old=s.fence();auto before=s.snapshot();
    Op invalid=setop(64,0,0);
    bool rejected=false;try{s.commit(old,{setop(0,0,7),invalid},Path::inc,0);}catch(const std::exception&){rejected=true;}
    require(rejected&&s.snapshot().exact(before),"partial malformed commit");
    require(s.commit(old,{setop(0,0,99)},Path::verified,0).has_value(),"valid commit");
    require(!s.complete(t)&&!s.commit(old,{},Path::inc,0),"stale fence");
    auto fresh=s.capture();require(s.complete(fresh),"fresh completion");
    s.replace(saved);require(!s.complete(fresh),"rollback ABA");
    auto cancelled=s.fence();auto cancelledTicket=s.capture();require(s.cancel(cancelled),"cancel");
    require(s.snapshot().exact(saved)&&!s.complete(cancelledTicket)&&!s.commit(cancelled,{},Path::inc,0),"cancel left state or accepted stale work");
    auto replaced=s.fence();s.replace(saved);require(!s.commit(replaced,{},Path::inc,0),"replacement fence");
    // Deterministic real synchronization: two writers at same version, one wins.
    auto f=s.fence();std::barrier gate(3);std::atomic<int> count{0};
    auto writer=[&](U64 x){gate.arrive_and_wait();if(s.commit(f,{setop(0,0,x)},Path::verified,0))++count;};
    std::thread a(writer,101),b(writer,102);gate.arrive_and_wait();a.join();b.join();
    require(count==1,"concurrent commit count");
    // Ordered completion: stale worker captures, main commits, newer worker
    // completes first, stale result delivered afterwards.
    std::barrier ready(2),release(2);std::atomic<bool> stale{false};
    std::thread worker([&]{auto ticket=s.capture();ready.arrive_and_wait();release.arrive_and_wait();stale=!s.complete(ticket);});
    ready.arrive_and_wait();require(s.commit(s.fence(),{setop(1,2,123)},Path::verified,0).has_value(),"main commit");
    auto newer=s.capture();require(s.complete(newer),"newer worker");release.arrive_and_wait();worker.join();
    require(stale,"out of order completion");
    // Drop/reentry, empty allocation distinction, metadata and rollback.
    Model empty(256);auto absent=empty.run({},Path::verified,0);
    Op al;al.kind=Op::alloc;auto allocated=empty.run({al},Path::verified,0);
    require(absent.hash!=allocated.hash,"absent/allocated empty");
    Op dr;dr.kind=Op::drop;require(empty.run({dr},Path::verified,0).hash==absent.hash,"delete reentry");
    require(empty.run({al},Path::verified,0).hash==allocated.hash,"reentry identity");
    Op md;md.kind=Op::meta;md.m={1,UINT64_MAX,3,true};
    require(empty.run({md},Path::verified,0).hash!=allocated.hash,"global binding");
    s.replace(saved);auto restore=s.commit(s.fence(),{},Path::verified,0);
    require(restore&&restore->hash==saved.predecessor(),"rollback restored root");
    std::cout<<"PASS spatial002 deterministic contracts\n";
}
static U64 read_le(const B* p){U64 v=0;for(int i=0;i<8;++i)v|=U64(p[i])<<(8*i);return v;}
static std::int64_t signed_le(const B* p){return std::bit_cast<std::int64_t>(read_le(p));}
static void bridge(const char* file){
    std::ifstream in(file,std::ios::binary);require(bool(in),"fixture open");
    Bytes b((std::istreambuf_iterator<char>(in)),{});require(b.size()%32==0,"fixture length");
    // Independently validate every 32B record field (including coordinates) by
    // byte packing vs typed little-endian writer. The actual source-shaped
    // fixture may contain coordinates beyond bounded World; never silently clip.
    U64 count=0;Logical logical;Model model(256);std::vector<Op> ops;
    for(std::size_t off=0;off<b.size();off+=32){
        const B* p=b.data()+off;Writer w;
        auto x=signed_le(p),y=signed_le(p+8);w.le(U64(x));w.le(U64(y));
        w.le(std::uint16_t(load(p+16,2)));w.le(std::uint16_t(load(p+18,2)));
        w.le(p[20]);w.le(p[21]);w.le(std::uint16_t(load(p+22,2)));
        w.le(std::uint16_t(load(p+24,2)));w.le(std::uint16_t(load(p+26,2)));w.le(std::uint32_t(load(p+28,4)));
        View original(p,32);require(std::ranges::equal(w.view(),original),"fixture exact bytes");
        require(reference_mix(original)==murmur(w.view()),"fixture exact digest");++count;
        require(x>=-128&&x<128&&y>=-128&&y<128,"fixture outside supported world");
        require(!logical.records.contains({x,y}),"duplicate fixture coordinate");
        Payload suffix{};std::copy_n(p+16,16,suffix.begin());
        logical.write({x,y},suffix);
        auto dx=int(x+128),dy=int(y+128);Op o;o.kind=Op::set;o.leaf=(dx/128*2+dy/128)*16+(dy%128/32)*4+dx%128/32;o.slot=(dy%32)*32+dx%32;o.p=suffix;ops.push_back(o);
    }
    auto built=model.run(ops,Path::verified,0);require(built.hash==logical.full(),"fixture hierarchy root");
    std::cout<<count<<" "<<hex(reference_mix(b))<<" "<<hex(built.hash)<<"\n";
}
struct Trace{std::vector<Op> ops;U64 id=0;};
static Trace trace(const Model& m,int per_mille,int shape,U64 seed){
    std::vector<int> ids(std::size_t(m.leaf_count()));std::iota(ids.begin(),ids.end(),0);
    // Stable, cross-stdlib shuffle, clustered and striped order by geometry.
    if(shape==0){for(std::size_t i=ids.size();i>1;--i)std::swap(ids[i-1],ids[std::size_t(rng(seed)%i)]);}
    else{
        auto center=m.position(int(rng(seed)%ids.size()),0);
        auto key=[&](int id){auto [x,y]=m.position(id,0);
            if(shape==1)return std::tuple{std::abs(x-center.first)+std::abs(y-center.second),x,y};
            return std::tuple{((x-center.first+16384)/32)%8,y,x};
        };
        std::sort(ids.begin(),ids.end(),[&](int a,int b){return key(a)<key(b);});
    }
    auto k=per_mille?std::max<std::size_t>(1,ids.size()*std::size_t(per_mille)/1000):0;
    Trace t;t.ops.reserve(k+1);Writer desc;
    for(std::size_t i=0;i<k;++i){
        Op o=setop(ids[i],0,rng(seed));o.other=1;
        // Creation/deletion/move/swap/thermal mix. Ensure a nonzero selected
        // leaf mutation even if move/swap/erase of absent state is a no-op:
        // thermal-only mutation is its own class; others are followed by set
        // into distinct slot 1023, so density selection is controlled.
        o.kind=Op::K(i%5);if(o.kind==Op::set)o.slot=1023;
        t.ops.push_back(o);
        if(o.kind!=Op::thermal&&o.kind!=Op::set)t.ops.push_back(setop(ids[i],1023,rng(seed)));
    }
    if(k){Op o;o.kind=Op::meta;o.m={rng(seed),rng(seed),rng(seed),true};t.ops.push_back(o);}
    for(auto& o:t.ops){desc.le(std::uint32_t(o.kind));desc.le(std::uint32_t(o.leaf));desc.le(std::uint32_t(o.slot));desc.le(std::uint32_t(o.other));desc.le(std::uint32_t(o.other_leaf));desc.raw(o.p);desc.le(o.m.epoch);desc.le(o.m.policy);desc.le(o.m.event);desc.le(B(o.m.settled));}
    t.id=murmur(desc.view())[0];return t;
}
struct Timing{Result r;double ms;};
static Timing trial(const Model& start,const Trace& t,Path path,double thresh,bool profile=false){
    Session s(start);auto f=s.fence();auto t0=Clock::now();
    auto r=s.commit(f,t.ops,path,thresh,profile);
    auto t1=Clock::now();require(r.has_value(),"trial commit failed");s.account(*r);
    return {*r,std::chrono::duration<double,std::milli>(t1-t0).count()};
}
static void row(std::ostream& out,const char* cohort,int side,int occ,int per,int shape,int rep,U64 seed,
                const Trace& t,const char* name,double th,const Timing& v){
    auto& r=v.r;auto& m=r.met;
    out<<cohort<<','<<side<<','<<occ<<','<<per<<','<<shape<<','<<rep<<','<<seed<<','<<t.id<<','<<t.ops.size()<<','<<name<<','<<th<<','<<r.ratio<<','<<r.parents<<','<<r.score<<','<<r.full<<','<<v.ms<<','<<hex(r.hash)<<','<<m.leaves_hashed<<','<<m.parents_hashed<<','<<m.records<<','<<r.bytes<<','<<r.entries<<','<<r.retained<<','<<r.journal<<','<<r.scratch<<','<<peak_rss()<<','<<m.leaf_encode<<','<<m.leaf_mix<<','<<m.parents<<','<<m.global<<','<<m.mutation<<','<<m.decision<<'\n';
}
static constexpr const char* header="cohort,side,occupancy,dirty_per_mille,shape,rep,seed,trace_id,ops,method,threshold,actual_leaf_ratio,parent_ratio,score,full,ms,root,leaves,parents,records,wire_bytes,entries,retained_capacity_bytes,journal_capacity_bytes,scratch_capacity_bytes,process_peak_rss_bytes,leaf_encode_ns,leaf_mix_ns,parent_ns,global_ns,mutation_ns,decision_ns\n";
static void bench(const char* profile,const char* outFile,const char* policyFile){
    bool full=std::string(profile)=="full";require(full||std::string(profile)=="hosted"||std::string(profile)=="smoke","profile");
    bool smoke=std::string(profile)=="smoke";
    std::ofstream out(outFile),policy(policyFile);require(bool(out)&&bool(policy),"output");
    out<<std::setprecision(12)<<header;policy<<"occupancy,threshold,training_loss\n";
    constexpr std::array<int,9> ratios{0,1,10,50,100,250,500,750,1000};
    constexpr std::array<double,6> thresholds{0.05,0.15,0.25,0.50,0.75,1.01};
    std::array<double,3> selected{};
    // Preregistered: train 512, scattered and clustered; two distinct seeds
    // for training, holdout new seeds and shapes. Optimize average normalized
    // latency relative to full; tie -> lower threshold, safety fallback.
    for(int occ=0;occ<3;++occ){
        std::array<double,6> loss{};
        for(int rep=0;rep<(smoke?1:2);++rep){
            U64 seed=21001+U64(occ)*100+rep;
            Model m(512);m.initialize(occ,seed);m.run({},Path::full,0);
            for(int per:ratios)for(int shape=0;shape<(smoke?1:2);++shape){
                auto t=trace(m,per,shape,seed+U64(per)*9+shape);
                Timing f,i;
                if((per+shape+rep)%2){i=trial(m,t,Path::inc,0);f=trial(m,t,Path::full,0);}
                else{f=trial(m,t,Path::full,0);i=trial(m,t,Path::inc,0);}
                require(f.r.hash==i.r.hash,"training root");
                row(out,"train",512,occ,per,shape,rep,seed,t,"full",0,f);
                row(out,"train",512,occ,per,shape,rep,seed,t,"inc",0,i);
                for(std::size_t k=0;k<thresholds.size();++k)loss[k]+=(i.r.score>=thresholds[k]?f.ms:i.ms)/std::max(0.000001,f.ms);
            }
        }
        auto k=std::min_element(loss.begin(),loss.end())-loss.begin();selected[occ]=thresholds[std::size_t(k)];
        policy<<occ<<','<<selected[occ]<<','<<loss[std::size_t(k)]<<'\n';
    }
    policy.flush();
    std::vector<int> sides=smoke?std::vector<int>{512}:std::vector<int>{512,2048,8192};
    for(int side:sides)for(int occ=0;occ<3;++occ){
        if(side==8192&&occ==2)continue; // explicit bounded 8192 sparse/empty only
        int repeats=full?3:1;
        for(int rep=0;rep<repeats;++rep){
            U64 seed=192001+U64(side)*11+U64(occ)*100+rep;
            Model m(side);m.initialize(occ,seed);
            auto cold=trial(m,{},Path::full,0);row(out,"cold",side,occ,0,0,rep,seed,{},"full",0,cold);
            m.run({},Path::full,0);
            // Repeated restore with a new owner and all dirty: same logical root.
            {
                Session s(m);auto modified=s.commit(s.fence(),{setop(0,0,seed+1)},Path::inc,0);
                require(modified.has_value(),"restore setup");
                auto a=Clock::now();s.replace(m);auto r=s.commit(s.fence(),{},Path::inc,0);
                auto end=Clock::now();require(r&&r->hash==cold.r.hash,"restore");s.account(*r);
                row(out,"restore",side,occ,0,0,rep,seed,{},"restore_inc",0,{*r,std::chrono::duration<double,std::milli>(end-a).count()});
            }
            for(int per:ratios)for(int shape=0;shape<3;++shape){
                auto t=trace(m,per,shape,seed+U64(per)*13+shape);
                std::array<Path,6> methods{Path::old,Path::full,Path::inc,Path::adaptive,Path::verified,Path::bounded};
                const char* names[]={"old","full","inc","adaptive","oracle_on","bounded"};
                std::optional<D128> expected;
                for(int j=0;j<6;++j){
                    int k=(j+rep+shape+per/10)%6;
                    auto v=trial(m,t,methods[k],selected[occ]);
                    if(expected)require(*expected==v.r.hash,"holdout root");else expected=v.r.hash;
                    row(out,"holdout",side,occ,per,shape,rep,seed,t,names[k],selected[occ],v);
                }
                if(rep==0&&per==10&&shape==0){
                    for(Path p:{Path::full,Path::inc}){
                        auto v=trial(m,t,p,selected[occ],true);
                        require(v.r.hash==*expected,"profile root");
                        row(out,"phase",side,occ,per,shape,rep,seed,t,p==Path::full?"full":"inc",selected[occ],v);
                    }
                }
                out.flush();
            }
        }
    }
}
int main(int argc,char** argv){
    try{
        if(argc==2&&std::string(argv[1])=="--test")test();
        else if(argc==3&&std::string(argv[1])=="--bridge")bridge(argv[2]);
        else if(argc==5&&std::string(argv[1])=="--bench")bench(argv[2],argv[3],argv[4]);
        else throw std::runtime_error("usage: --test | --bridge file | --bench smoke|hosted|full raw.csv policy.csv");
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}

#include "spatial.hpp"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <unordered_map>
#ifdef MSH_NATIVE_CONTROL
#include "MurmurHash3.h"
#endif
using namespace mshfs;
using Clock=std::chrono::steady_clock;
constexpr std::array<Kind,6> kinds{Kind::state,Kind::coord,Kind::content,Kind::physical,Kind::inertial,Kind::proposal};
constexpr std::array<const char*,6> names{"state-cell","coord","content-cell","physical-cell","inertial-cell","proposal40"};
constexpr std::array<U64,6> kats{0xf3b5b79f8e2cf3b9ULL,0x28f61062dcc99299ULL,0x6e05d033f9e6899eULL,0x31606a060019103bULL,0x27bc2f1360278ba0ULL,0x521b857e953e4e3aULL};
U64 random_word(U64& s){
    U64 x=(s+=0x9e3779b97f4a7c15ULL);x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;
    x=(x^(x>>27))*0x94d049bb133111ebULL;return x^(x>>31);
}
U64 ns(Clock::time_point a){return U64(std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-a).count());}
void print_digest(D128 d){std::cout<<std::hex<<std::setfill('0')<<std::setw(16)<<d[0]<<std::setw(16)<<d[1]<<std::dec;}
Payload sample(U64 n){Payload p{};for(std::size_t i=0;i<p.size();++i)p[i]=B(n>>(8*(i%8)));return p;}
std::vector<Mixer> mixers(){
    std::vector<Mixer> m{Mixer::murmur128};
#ifdef MSH_COMPETITIVE
    m.push_back(Mixer::xxh128);
#endif
    return m;
}
const char* mixer_name(Mixer m){return m==Mixer::murmur128?"msh-spatial-murmur128-v1":"msh-spatial-xxh128-v1";}
D128 verify(World& w){
    Stats a,b;auto x=w.incremental(a),y=w.full(b);
    require(x==y,"incremental/full divergence");return x;
}
void spatial_test(Mixer m,int leaf){
    World w(-128,-128,256,leaf,m),saved(-128,-128,256,leaf,m),other(-128,-128,256,leaf,m);
    auto empty=verify(w);
    w.allocate({-1,-1});require(verify(w)!=empty,"allocation presence not bound");
    w.erase_chunk({-1,-1});require(verify(w)==empty,"allocation removal");
    w.set(-1,-1,sample(1));auto one=verify(w);
    auto bytes=w.canonical_leaf(-1,-1);
    require(bytes.size()==95 && load(bytes.data()+8,8)==U64(-128) &&
            load(bytes.data()+32,8)==U64(-1) && load(bytes.data()+48,2)==U64((128/leaf)*(128/leaf)-1) &&
            load(bytes.data()+63,8)==U64(-1) && load(bytes.data()+71,8)==U64(-1),"canonical signed leaf bytes");
    auto collision=bytes;collision.back()^=1;
    require(!exact_filter(5,5,bytes,collision)&&exact_filter(5,5,bytes,bytes),"forced collision equality");
    w.set(0,-1,sample(2));auto before=verify(w);
    w.set(-1,-1,sample(2));verify(w);w.set(0,-1,sample(1));require(verify(w)!=before,"swap identity");
    w.set(0,-1,sample(2));verify(w);w.set(-1,-1,sample(1));require(verify(w)==before,"swap rollback");
    w.erase(0,-1);verify(w);w.erase_chunk({0,-1});require(verify(w)==one,"delete restores root");
    auto p=sample(1);p[6]^=1;w.set(-1,-1,p);require(verify(w)!=one,"temperature-only");
    p[2]^=1;w.set(-1,-1,p);verify(w);
    auto prior=w.capture(-1,-1);w.set(-1,-1,sample(3));auto newer=w.capture(-1,-1);
    require(w.complete(newer)&&!w.complete(prior)&&!other.complete(newer),"completion generation/owner");
    verify(w);
    auto old=w.capture(-1,-1);w.erase_chunk({-1,-1});verify(w);w.set(-1,-1,sample(3));
    require(!w.complete(old),"delete/reallocate ABA");verify(w);
    w.meta({1,2,3,true});auto meta=verify(w);w.meta({2,2,3,true});require(verify(w)!=meta,"global epoch");
    w.meta({1,2,3,true});require(verify(w)==meta,"metadata restore");
    w.awake({-1,-1},true);require(verify(w)!=meta,"wake");w.awake({-1,-1},false);require(verify(w)==meta,"settle");
    old=w.capture(-1,-1);w.invalidate_all();require(!w.complete(old),"unknown mutation fence");require(verify(w)==meta,"full fallback");
    saved.set(-1,-1,sample(3));saved.meta({1,2,3,true});require(verify(saved)==meta,"independent construction");
    old=w.capture(-1,-1);w.set(127,127,sample(9));verify(w);w.restore(saved);
    require(!w.complete(old)&&verify(w)==meta,"restore fence");
    U64 rng=0x83f429ac;
    for(int i=0;i<256;++i){
        auto x=std::int64_t(random_word(rng)%256)-128,y=std::int64_t(random_word(rng)%256)-128;
        switch(i%7){case 0:w.erase(x,y);break;case 1:w.meta({U64(i),U64(i%3),U64(i%5),bool(i%2)});break;
        case 2:w.awake({x<0?-1:0,y<0?-1:0},bool(i%2));break;
        case 3:w.erase_chunk({x<0?-1:0,y<0?-1:0});break;
        default:w.set(x,y,sample(random_word(rng)));break;}
        verify(w);
    }
    // Independent insertion orders (mirror must change coordinate binding).
    World a(-128,-128,256,leaf,m),b(-128,-128,256,leaf,m),mirror(-128,-128,256,leaf,m);
    for(int i=0;i<32;++i){a.set(i-32,i,sample(U64(i)));mirror.set(31-i,i,sample(U64(i)));}
    for(int i=31;i>=0;--i)b.set(i-32,i,sample(U64(i)));
    require(verify(a)==verify(b)&&verify(a)!=verify(mirror),"order/mirror");
    bool rejected=false;try{w.set(128,0,{});}catch(const std::exception&){rejected=true;}require(rejected,"bounds");
    std::cout<<"spatial,"<<mixer_name(m)<<","<<leaf<<",";print_digest(verify(w));std::cout<<"\n";
}
void tests(){
    U64 rng=0x4904f7bf7;
    for(std::size_t k=0;k<kinds.size();++k){
        auto n=width(kinds[k]);Bytes bytes(n);std::iota(bytes.begin(),bytes.end(),B(0));
        require(fixed_checked(kinds[k],bytes)==kats[k]&&fixed_reference(kinds[k],bytes)==kats[k],"fixed KAT");
        std::cout<<names[k]<<","<<std::hex<<kats[k]<<std::dec<<"\n";
        auto fs=fields(kinds[k]);require(std::accumulate(fs.begin(),fs.end(),std::size_t(0))==n,"field width");
        for(std::size_t off=0;off<16;++off)for(int j=0;j<64;++j){
            Bytes b(n+off);for(auto& x:b)x=B(random_word(rng));
            View v(b.data()+off,n);auto h=fixed_checked(kinds[k],v);
            require(h==fixed_reference(kinds[k],v),"offset/reference parity");
            for(std::size_t bit=0;bit<n*8;bit+=7){b[off+bit/8]^=B(1u<<(bit%8));require(fixed_checked(kinds[k],v)==fixed_reference(kinds[k],v),"bit mutation parity");b[off+bit/8]^=B(1u<<(bit%8));}
            bool rejected=false;try{(void)fixed_checked(kinds[k],v.first(n-1));}catch(const std::exception&){rejected=true;}require(rejected,"unsupported extent");
        }
    }
    // Deliberate actual algebraic collision, independently derived by inversion
    // of the odd-word lane. A positive random bit screen does NOT refute this.
    const Bytes coord_a(16,0);
    const Bytes coord_b{1,0,0,0,0,0,0,0,0x71,0xdc,0x0e,0x8a,0xd6,0x4d,0xee,0x31};
    auto ca=fixed_checked(Kind::coord,coord_a),cb=fixed_checked(Kind::coord,coord_b);
    require(ca==0x9b1bb2a193629d82ULL&&ca==cb&&!exact_filter(ca,cb,coord_a,coord_b),"negative chosen-collision witness");
    std::cout<<"known-negative-coordinate-collision,"<<std::hex<<ca<<std::dec<<"\n";
    const Bytes hello{'h','e','l','l','o'};
    require(fnv(hello)==0x005a0d15131ec7a1ULL&&fnv(hello,14695981039346656037ULL)==0xa430d84680aabd0bULL,"FNV controls");
    require(murmur(hello)==D128{0xcbd8a7b341bd9b02ULL,0x5b1e906a48ae1d19ULL},"Murmur KAT");
    for(auto m:mixers())for(int l:{16,32,64})spatial_test(m,l);
    std::cout<<"PASS\n";
}
struct alignas(16) Slot{std::array<U64,5> words{};const B* data()const{return reinterpret_cast<const B*>(words.data());}};
template<class F> void time_hash(const char* name,int trial,const std::vector<Slot>& slots,std::size_t n,F f){
    U64 acc=0;for(const auto& s:slots)acc+=f(s.data(),n);
    const auto loops=std::max<std::size_t>(1,65536/slots.size());auto t=Clock::now();
    for(std::size_t i=0;i<loops;++i)for(const auto& s:slots)acc+=f(s.data(),n);
    auto elapsed=ns(t);
    std::cout<<name<<","<<trial<<","<<slots.size()*loops<<","<<elapsed<<","<<acc<<"\n";
}
template<Kind K,std::size_t N> void fixed_bench(const std::vector<Slot>& slots){
    std::vector<int> algorithms{0,1,2,3,4};
#ifdef MSH_NATIVE_CONTROL
    if constexpr(std::endian::native==std::endian::little)algorithms.push_back(5);
#endif
#ifdef MSH_COMPETITIVE
    algorithms.push_back(6);algorithms.push_back(7);
#endif
    std::mt19937 rng(42);
    for(int r=0;r<5;++r){
        std::shuffle(algorithms.begin(),algorithms.end(),rng);
        for(int a:algorithms)switch(a){
        case 0:time_hash("fixed-inline64-v1",r,slots,N,[](auto p,auto){return fixed_unchecked<K,N>(p);});break;
        case 1:time_hash("fixed-checked64-v1",r,slots,N,[](auto p,auto n){return fixed_checked(K,{p,n});});break;
        case 2:time_hash("legacy-fnv-per-record64",r,slots,N,[](auto p,auto n){return fnv({p,n});});break;
        case 3:time_hash("fnv1a-per-record64",r,slots,N,[](auto p,auto n){return fnv({p,n},14695981039346656037ULL);});break;
        case 4:time_hash("portable-murmur128-low64",r,slots,N,[](auto p,auto n){return murmur({p,n})[0];});break;
#ifdef MSH_NATIVE_CONTROL
        case 5:time_hash("original-murmur128-low64",r,slots,N,[](auto p,auto n){alignas(16) U64 d[2]{};MurmurHash3_x64_128(p,int(n),0,d);return d[0];});break;
#endif
#ifdef MSH_COMPETITIVE
        case 6:time_hash("xxh3-64",r,slots,N,[](auto p,auto n){return XXH3_64bits(p,n);});break;
        case 7:time_hash("rapidhash-64",r,slots,N,[](auto p,auto n){return rapidhash_withSeed(p,n,0);});break;
#endif
        }
    }
}
void stages(Kind k,const std::vector<Slot>& slots){
    const auto n=width(k);const auto fs=fields(k);
    std::vector<std::size_t> order(slots.size());Bytes encoded;encoded.reserve(slots.size()*n);
    auto row=[&](const char* id,int r,U64 t,U64 witness){std::cout<<id<<","<<r<<","<<slots.size()<<","<<t<<","<<witness<<"\n";};
    for(int r=0;r<5;++r){
        U64 sum=0;auto t=Clock::now();
        for(const auto& s:slots)sum+=load(s.data(),std::min<std::size_t>(n,8));
        row("scan-first-field",r,ns(t),sum);
        std::iota(order.begin(),order.end(),0);t=Clock::now();
        if(k!=Kind::state){
            const std::size_t off=k==Kind::proposal?16:0;
            std::stable_sort(order.begin(),order.end(),[&](auto i,auto j){
                const auto a=slots[i].data()+off,b=slots[j].data()+off;
                return std::pair{std::bit_cast<std::int64_t>(load(a,8)),std::bit_cast<std::int64_t>(load(a+8,8))}
                     < std::pair{std::bit_cast<std::int64_t>(load(b,8)),std::bit_cast<std::int64_t>(load(b+8,8))};
            });
            row("sort-coordinate",r,ns(t),order.front());
        }
        auto encode=[&](){encoded.clear();for(auto i:order){std::size_t off=0;for(auto f:fs){put(encoded,load(slots[i].data()+off,f),f);off+=f;}}};
        t=Clock::now();encode();auto elapsed=ns(t);row("encode-canonical-fields",r,elapsed,fnv(encoded));
        t=Clock::now();auto whole=fnv(encoded);row("legacy-fnv-stream",r,ns(t),whole);
        t=Clock::now();encode();U64 witness=0;for(std::size_t i=0;i<encoded.size();i+=n)witness+=fixed_checked(k,View(encoded).subspan(i,n));
        row("encode-plus-fixed-record-mix",r,ns(t),witness);
        t=Clock::now();encode();whole=fnv(encoded);row("encode-plus-legacy-stream",r,ns(t),whole);
    }
}
void fixed_file(Kind k,const char* path){
    std::ifstream f(path,std::ios::binary);require(bool(f),"fixture open");
    const auto n=width(k);std::vector<Slot> slots;Bytes b(n);
    while(f.read(reinterpret_cast<char*>(b.data()),std::streamsize(n))){
        Slot s;std::memcpy(s.words.data(),b.data(),n);slots.push_back(s);
#ifdef MSH_NATIVE_CONTROL
        if constexpr(std::endian::native==std::endian::little){
            alignas(16) U64 out[2]{};MurmurHash3_x64_128(s.words.data(),int(n),0,out);
            require(murmur(b)==D128{out[0],out[1]},"original/portable mismatch");
        }
#endif
    }
    require(f.eof()&&f.gcount()==0&&!slots.empty(),"truncated or empty fixture");
    std::cout<<"algorithm,trial,calls,elapsed_ns,witness\n";
    switch(k){case Kind::state:fixed_bench<Kind::state,8>(slots);break;case Kind::coord:fixed_bench<Kind::coord,16>(slots);break;
    case Kind::content:fixed_bench<Kind::content,23>(slots);break;case Kind::physical:fixed_bench<Kind::physical,32>(slots);break;
    case Kind::inertial:fixed_bench<Kind::inertial,38>(slots);break;case Kind::proposal:fixed_bench<Kind::proposal,40>(slots);break;}
    stages(k,slots);
}
void structured_file(Kind k,const char* path){
    std::ifstream f(path,std::ios::binary);require(bool(f),"fixture open");
    const auto n=width(k);Bytes b(n);U64 i=0;
    std::cout<<"index,hash_u64_hex\n";
    while(f.read(reinterpret_cast<char*>(b.data()),std::streamsize(n))){
        std::cout<<i++<<","<<std::hex<<std::setfill('0')<<std::setw(16)<<fixed_checked(k,b)<<std::dec<<"\n";
    }
    require(f.eof()&&f.gcount()==0&&i>0,"truncated or empty structured fixture");
}
void equality_bench(){
    // Separate non-authoritative filter cost; distinct input pairs, late
    // differences, actual 16-byte algebraic collision and exact equality.
    std::cout<<"kind,scenario,trial,calls,elapsed_ns,accepted\n";
    U64 rng=42;
    for(std::size_t k=0;k<kinds.size();++k){
        const auto n=width(kinds[k]);
        struct Pair{Bytes a,b;U64 ha,hb;};
        std::vector<Pair> v;
        for(unsigned i=0;i<4096;++i){
            Bytes a(n);for(auto& x:a)x=B(random_word(rng));
            v.push_back({a,a,0,0});
        }
        for(int scenario=0;scenario<3;++scenario){
            const char* label=scenario==0?"equal-hit":scenario==1?"digest-miss":"forced-equal-digest-late-byte";
            for(auto& p:v){
                p.b=p.a;if(scenario)p.b.back()^=1;
                p.ha=fixed_checked(kinds[k],p.a);
                p.hb=scenario==2?p.ha:fixed_checked(kinds[k],p.b);
            }
            for(int trial=0;trial<5;++trial){
                U64 accepted=0;auto t=Clock::now();
                for(int repeat=0;repeat<32;++repeat)for(const auto& p:v)accepted+=exact_filter(p.ha,p.hb,p.a,p.b);
                auto elapsed=ns(t);
                require(accepted==(scenario==0?U64(v.size())*32:0),"equality witness");
                std::cout<<names[k]<<","<<label<<","<<trial<<","<<v.size()*32<<","<<elapsed<<","<<accepted<<"\n";
            }
        }
    }
}
void quality(U64 seed){
    std::cout<<"kind,index,input_hex,hash_a,hash_b\n";
    U64 rng=seed;
    for(std::size_t k=0;k<kinds.size();++k)for(unsigned i=0;i<4096;++i){
        Bytes b(width(kinds[k]));for(auto& x:b)x=B(random_word(rng));
        U64 prefix=U64(i)*2+(seed==43?8192:0);for(int z=0;z<4;++z)b[std::size_t(z)]=B(prefix>>(8*z));
        auto a=fixed_checked(kinds[k],b);b[0]^=1;auto c=fixed_checked(kinds[k],b);b[0]^=1;
        std::cout<<names[k]<<","<<i<<","<<std::hex<<std::setfill('0');
        for(B x:b)std::cout<<std::setw(2)<<unsigned(x);
        std::cout<<","<<std::setw(16)<<a<<","<<std::setw(16)<<c<<std::dec<<"\n";
    }
}
U64 splitmix_final(U64 x){x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;x=(x^(x>>27))*0x94d049bb133111ebULL;return x^(x>>31);}
struct EngineHasher{std::size_t operator()(Coord c)const{return std::size_t(splitmix_final(U64(c.first))^std::rotl(splitmix_final(U64(c.second)),29));}};
struct FixedHasher{std::size_t operator()(Coord c)const{
    std::array<B,16> p{};for(int i=0;i<8;++i){p[std::size_t(i)]=B(U64(c.first)>>(8*i));p[std::size_t(i+8)]=B(U64(c.second)>>(8*i));}
    return std::size_t(fixed_unchecked<Kind::coord,16>(p.data()));
}};
template<class H> void table_run(const char* name){
    std::unordered_map<Coord,U64,H> map;map.max_load_factor(0.8f);map.reserve(4096);
    std::vector<Coord> keys;for(int x=-32;x<32;++x)for(int y=-32;y<32;++y){Coord c{x,y};keys.push_back(c);map.emplace(c,U64(keys.size()));}
    std::mt19937 rng(42);std::shuffle(keys.begin(),keys.end(),rng);
    std::size_t max_bucket=0;for(std::size_t i=0;i<map.bucket_count();++i)max_bucket=std::max(max_bucket,map.bucket_size(i));
    for(int r=0;r<5;++r)for(bool hit:{true,false}){
        U64 witness=0;auto t=Clock::now();
        for(int repeat=0;repeat<64;++repeat)for(auto c:keys){
            if(!hit)c.first+=64;
            auto it=map.find(c);if(it!=map.end())witness+=it->second;
        }
        auto elapsed=ns(t);require((witness!=0)==hit,"table exact-key result");
        std::cout<<name<<","<<r<<","<<hit<<","<<keys.size()*64<<","<<elapsed<<","<<map.bucket_count()<<","<<max_bucket<<","<<witness<<"\n";
    }
}
void spatial_bench(int side,int leaf,bool dense,bool profile=false){
    require(side>=128&&side<=8192&&side%128==0&&(leaf==16||leaf==32||leaf==64),"bench bounds");
    const auto origin=-std::int64_t(side/256)*128;
    const int across=side/leaf;const int total=across*across;
    std::cout<<"mixer,side,leaf,dense,dirty_per_mille,scattered,trial,mutate_ns,incremental_ns,full_ns,leaves_seen,leaves_hashed,parents_hashed,records_inc,records_full,leaf_bytes_inc,leaf_bytes_full,parent_bytes_inc,parent_bytes_full,root_bytes,leaf_capacity_bytes,entry_capacity_bytes,chunk_object_bytes,witness0,witness1,leaf_encode_ns,leaf_mix_ns,parent_ns,root_ns,full_leaf_encode_ns,full_leaf_mix_ns,full_parent_ns,full_root_ns\n";
    for(auto m:mixers()){
        World w(origin,origin,side,leaf,m);
        for(int y=0;y<side;y+=128)for(int x=0;x<side;x+=128)w.allocate({(origin+x)/128,(origin+y)/128});
        if(dense){for(int y=0;y<side;++y)for(int x=0;x<side;++x)if((x+3*y)%4!=0)w.set(origin+x,origin+y,sample(U64((x+1)*(y+1))));}
        else{for(int y=0;y<side;y+=128)for(int x=0;x<side;x+=128)w.set(origin+x,origin+y,sample(1));}
        verify(w);
        std::vector<int> order(std::size_t(total),0);std::iota(order.begin(),order.end(),0);
        std::mt19937 rng(42);U64 value=0x9988000000000000ULL;
        for(int ratio:{0,1,10,50,250,500,1000})for(bool scatter:{false,true})for(int trial=0;trial<3;++trial){
            std::iota(order.begin(),order.end(),0);if(scatter)std::shuffle(order.begin(),order.end(),rng);
            int count=ratio==0?0:std::max(1,total*ratio/1000);auto t=Clock::now();
            for(int i=0;i<count;++i){int j=order[std::size_t(i)];w.set(origin+(j%across)*leaf,origin+(j/across)*leaf,sample(++value));}
            auto mutate=ns(t);Stats a,b;a.profile=b.profile=profile;t=Clock::now();auto root=w.incremental(a);auto inc=ns(t);
            t=Clock::now();auto oracle=w.full(b);auto full=ns(t);require(root==oracle,"bench oracle divergence");
            require(a.leaves_hashed==U64(count),"dirty fraction mismatch");
            const auto mem=w.memory();
            std::cout<<mixer_name(m)<<","<<side<<","<<leaf<<","<<dense<<","<<ratio<<","<<scatter<<","<<trial<<","<<mutate<<","<<inc<<","<<full<<","<<a.leaves_seen<<","<<a.leaves_hashed<<","<<a.parents_hashed<<","<<a.records<<","<<b.records<<","<<a.leaf_bytes<<","<<b.leaf_bytes<<","<<a.parent_bytes<<","<<b.parent_bytes<<","<<a.root_bytes<<","<<mem.leaf_capacity_bytes<<","<<mem.entry_capacity_bytes<<","<<mem.chunk_object_bytes<<","<<root[0]<<","<<root[1]<<","<<a.leaf_encode_ns<<","<<a.leaf_mix_ns<<","<<a.parent_ns<<","<<a.root_ns<<","<<b.leaf_encode_ns<<","<<b.leaf_mix_ns<<","<<b.parent_ns<<","<<b.root_ns<<"\n";
        }
    }
}
int main(int argc,char** argv){
    try{
        require(argc>=2,"command required");std::string mode=argv[1];
        if(mode=="--test"&&argc==2)tests();
        else if(mode=="--quality"&&argc==3){U64 seed=std::stoull(argv[2]);require(seed==42||seed==43,"preregistered seed");quality(seed);}
        else if(mode=="--fixed"&&argc==4)fixed_file(kind(argv[2]),argv[3]);
        else if(mode=="--structured"&&argc==4)structured_file(kind(argv[2]),argv[3]);
        else if(mode=="--equality"&&argc==2)equality_bench();
        else if(mode=="--coord-table"&&argc==2){std::cout<<"algorithm,trial,hit,calls,elapsed_ns,buckets,max_bucket,witness\n";table_run<EngineHasher>("engine-shaped-coord-hash");table_run<FixedHasher>("fixed-coordinate-v1");}
        else if((mode=="--spatial"||mode=="--spatial-profile")&&argc==5)spatial_bench(std::stoi(argv[2]),std::stoi(argv[3]),std::stoi(argv[4])!=0,mode=="--spatial-profile");
        else throw std::invalid_argument("bad command/arity");
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";return 1;}
}

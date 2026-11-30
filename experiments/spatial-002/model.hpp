#pragma once
// Standalone research. No engine identity or authority. Existing v1 Murmur wire.
#include "../fixed-spatial/spatial.hpp"
#include <atomic>
#include <type_traits>
#include <mutex>
#include <optional>
#include <thread>
#include <barrier>
#include <numeric>
#include <iostream>
namespace s2 {
using namespace mshfs;
constexpr int leafside=32, chunkSide=128, leaves=16, slots=1024;
constexpr std::size_t journal_cap=65536;
struct Writer {
    Bytes data; std::size_t n=0;
    void clear(){n=0;}
    B* take(std::size_t k){
        if(n+k>data.size())data.resize(std::max(n+k,data.size()*2+64));
        auto p=data.data()+n;n+=k;return p;
    }
    template<class T> void le(T x){
        static_assert(std::is_unsigned_v<T>);
        B* p=take(sizeof(T));
        if constexpr(std::endian::native==std::endian::little)std::memcpy(p,&x,sizeof(T));
        else for(std::size_t i=0;i<sizeof(T);++i)p[i]=B(x>>(8*i));
    }
    void raw(View v){if(!v.empty())std::memcpy(take(v.size()),v.data(),v.size());}
    View view()const{return {data.data(),n};}
};
struct Entry2 {
    std::uint16_t slot=0;Payload payload{};
    bool operator==(const Entry2&)const=default;
};
struct Leaf {std::vector<Entry2> entries;D128 hash{};bool dirty=false;};
struct Chunk {std::array<Leaf,leaves> leaf;D128 hash{};bool present=false,awake=false,dirty=false;};
struct Op {
    enum K {set,erase,thermal,move,swap,alloc,drop,awake,meta} kind=set;
    int leaf=0,slot=0,other=1,other_leaf=-1;
    Payload p{};Meta m{};
};
struct Metrics {
    U64 leaves_hashed=0,parents_hashed=0,bytes=0,records=0;
    U64 leaf_encode=0,leaf_mix=0,parents=0,global=0,mutation=0,decision=0;
    bool profile=false;
};
enum class Path{old,full,inc,adaptive,verified,bounded};
struct Result{
    D128 hash{};double score=0,ratio=0,parents=0;bool full=false;
    Metrics met{};
    std::size_t bytes=0,entries=0,retained=0,journal=0,scratch=0;
};
inline U64 rng(U64& x){x+=0x9e3779b97f4a7c15ULL;U64 z=x;z=(z^(z>>30))*0xbf58476d1ce4e5b9ULL;z=(z^(z>>27))*0x94d049bb133111ebULL;return z^(z>>31);}
inline Payload payload(U64 seed){Payload p{};for(int i=0;i<16;++i)p[i]=B(rng(seed));return p;}
// Independent byte-at-a-time x64-128 transcription; no shared load/rotate/fmix
// helper. Same algorithm, not a new digest. KAT and predecessor root differential.
inline D128 reference_mix(View v){
    constexpr U64 a1=0x87c37b91114253d5ULL,a2=0x4cf5ad432745937fULL;
    auto rot=[](U64 x,unsigned n){return (x<<n)|(x>>(64-n));};
    auto read=[&](std::size_t off,unsigned n){U64 x=0;for(unsigned j=0;j<n;++j)x+=U64(v[off+j])<<(8*j);return x;};
    auto final=[](U64 x){x^=x>>33;x*=0xff51afd7ed558ccdULL;x^=x>>33;x*=0xc4ceb9fe1a85ec53ULL;return x^(x>>33);};
    U64 x=0,y=0;std::size_t off=0;
    while(v.size()-off>=16){
        x^=rot(read(off,8)*a1,31)*a2;
        x=rot(x,27);x+=y;x=x*5+0x52dce729;
        y^=rot(read(off+8,8)*a2,33)*a1;
        y=rot(y,31);y+=x;y=y*5+0x38495ab5;off+=16;
    }
    unsigned tail=unsigned(v.size()-off);
    if(tail>8)y^=rot(read(off+8,tail-8)*a2,33)*a1;
    if(tail)x^=rot(read(off,std::min(8u,tail))*a1,31)*a2;
    x^=v.size();y^=v.size();x+=y;y+=x;x=final(x);y=final(y);x+=y;y+=x;return {x,y};
}
class Model {
    int side_,n_;std::int64_t origin_;
    std::vector<Chunk> chunks_;
    Meta meta_{};
    std::vector<int> dl_,dc_;
    std::size_t present_=0;
    Writer scratch_;
    std::vector<D128> root_hashes_;
    static void check(bool yes,const char* why){require(yes,why);}
    std::int64_t cx(int c)const{return origin_/128+c/n_;}
    std::int64_t cy(int c)const{return origin_/128+c%n_;}
    void prefix(Writer& w,B role)const{
        const std::array<B,8> p{'M','S','H','S','P',1,1,role};w.clear();w.raw(p);
        w.le(U64(origin_));w.le(U64(origin_));w.le(std::uint32_t(side_));
        w.le(std::uint16_t(128));w.le(std::uint16_t(32));
    }
    void coord(Writer& w,int c)const{w.le(U64(cx(c)));w.le(U64(cy(c)));}
    static void put_digest(Writer& w,D128 d){w.le(d[0]);w.le(d[1]);}
    View leaf_wire(Writer& w,int c,int l)const{
        const auto& es=chunks_[c].leaf[l].entries;prefix(w,1);coord(w,c);
        w.le(std::uint16_t(l));w.le(B(1));w.le(std::uint32_t(es.size()));w.le(U64(es.size())*32);
        const auto x0=cx(c)*128+(l%4)*32,y0=cy(c)*128+(l/4)*32;
        for(const auto& e:es){
            w.le(U64(x0+e.slot%32));w.le(U64(y0+e.slot/32));w.raw(e.payload);
        }return w.view();
    }
    View chunk_wire(Writer& w,int c,const std::array<D128,16>& h)const{
        prefix(w,2);coord(w,c);w.le(B(1));w.le(B(chunks_[c].awake));
        w.le(std::uint32_t(16));w.le(U64(16*19));
        for(int l=0;l<16;++l){w.le(std::uint16_t(l));w.le(B(1));put_digest(w,h[l]);}return w.view();
    }
    View root_wire(Writer& w,const std::vector<D128>& hashes)const{
        prefix(w,3);w.le(meta_.epoch);w.le(meta_.policy);w.le(meta_.event);w.le(B(meta_.settled));
        w.le(std::uint32_t(present_));w.le(U64(present_)*33);
        for(int c=0;c<int(chunks_.size());++c)if(chunks_[c].present){coord(w,c);w.le(B(1));put_digest(w,hashes[c]);}
        return w.view();
    }
    // Deliberately separate reference writer, no fast prefix, coord or record writer.
    Bytes ref_header(int role)const{
        Bytes b{77,83,72,83,80,1,1,B(role)};
        put(b,U64(origin_),8);put(b,U64(origin_),8);put(b,side_,4);put(b,128,2);put(b,32,2);return b;
    }
    void ref_coord(Bytes& b,int c)const{
        put(b,U64((origin_+128*(c/n_))/128),8);put(b,U64((origin_+128*(c%n_))/128),8);
    }
    Bytes ref_leaf(int c,int l)const{
        auto b=ref_header(1);ref_coord(b,c);put(b,l,2);put(b,1,1);
        const auto& v=chunks_[c].leaf[l].entries;
        put(b,v.size(),4);put(b,v.size()*32,8);b.reserve(63+v.size()*32);
        for(auto& e:v){
            auto x=origin_+(c/n_)*128+(l&3)*32+(e.slot&31);
            auto y=origin_+(c%n_)*128+(l>>2)*32+(e.slot>>5);
            put(b,U64(x),8);put(b,U64(y),8);
            for(auto p:e.payload)b.push_back(p);
        }return b;
    }
    Bytes ref_chunk(int c,const std::array<D128,16>& h)const{
        auto b=ref_header(2);ref_coord(b,c);put(b,1,1);put(b,chunks_[c].awake?1:0,1);
        put(b,h.size(),4);put(b,h.size()*19,8);
        for(std::size_t l=0;l<h.size();++l){put(b,l,2);put(b,1,1);put(b,h[l][0],8);put(b,h[l][1],8);}return b;
    }
    Bytes ref_root(const std::vector<D128>& h)const{
        auto b=ref_header(3);put(b,meta_.epoch,8);put(b,meta_.policy,8);put(b,meta_.event,8);put(b,meta_.settled?1:0,1);
        std::size_t count=0;for(auto& ch:chunks_)if(ch.present)++count;
        put(b,count,4);put(b,count*33,8);
        for(int c=0;c<int(chunks_.size());++c)if(chunks_[c].present){ref_coord(b,c);put(b,1,1);put(b,h[c][0],8);put(b,h[c][1],8);}return b;
    }
    void mark(int c,int l){
        auto& ch=chunks_[c];auto& a=ch.leaf[l];
        if(!a.dirty){check(dl_.size()<journal_cap,"journal capacity");dl_.push_back(c*16+l);a.dirty=true;}
        mark_parent(c);
    }
    void mark_parent(int c){
        if(!chunks_[c].dirty){dc_.push_back(c);chunks_[c].dirty=true;}
    }
    void allocate(int c){
        auto& ch=chunks_[c];if(ch.present)return;
        ch.present=true;ch.awake=false;++present_;for(int l=0;l<16;++l)mark(c,l);
    }
    void drop(int c){
        auto& ch=chunks_[c];if(!ch.present)return;
        ch.present=false;ch.awake=false;--present_;
        for(int l=0;l<16;++l){ch.leaf[l].entries.clear();mark(c,l);}
    }
    auto find(int id,int s)const{
        const auto& v=chunks_[id/16].leaf[id%16].entries;
        return std::lower_bound(v.begin(),v.end(),s,[](const Entry2& a,int b){return a.slot<b;});
    }
    std::optional<Payload> get(int id,int s)const{
        const auto& ch=chunks_[id/16];const auto& v=ch.leaf[id%16].entries;
        auto it=find(id,s);if(ch.present&&it!=v.end()&&it->slot==s)return it->payload;return {};
    }
    void write(int id,int s,std::optional<Payload> p){
        int c=id/16,l=id%16;if(!chunks_[c].present){if(!p)return;allocate(c);}
        auto& es=chunks_[c].leaf[l].entries;
        auto it=std::lower_bound(es.begin(),es.end(),s,[](const Entry2& a,int b){return a.slot<b;});
        if(it!=es.end()&&it->slot==s){
            if(p&&it->payload==*p)return;
            mark(c,l);if(p)it->payload=*p;else es.erase(it);
        }else if(p){mark(c,l);es.insert(it,Entry2{std::uint16_t(s),*p});}
    }
    D128 hash_leaf(int c,int l,Metrics& m){
        auto t=m.profile?PhaseClock::now():PhaseClock::time_point{};
        auto v=leaf_wire(scratch_,c,l);auto u=m.profile?PhaseClock::now():PhaseClock::time_point{};
        auto d=murmur(v);
        if(m.profile){m.leaf_encode+=U64(std::chrono::duration_cast<std::chrono::nanoseconds>(u-t).count());m.leaf_mix+=phase_ns(u);}
        ++m.leaves_hashed;m.bytes+=v.size();m.records+=chunks_[c].leaf[l].entries.size();return d;
    }
    D128 hash_chunk(int c,Metrics& m){
        auto t=m.profile?PhaseClock::now():PhaseClock::time_point{};
        std::array<D128,16> a{};for(int i=0;i<16;++i)a[i]=chunks_[c].leaf[i].hash;
        auto v=chunk_wire(scratch_,c,a);auto d=murmur(v);
        if(m.profile)m.parents+=phase_ns(t);
        ++m.parents_hashed;m.bytes+=v.size();return d;
    }
    void clear_dirty(){
        for(int id:dl_)chunks_[id/16].leaf[id%16].dirty=false;
        for(int c:dc_)chunks_[c].dirty=false;
        dl_.clear();dc_.clear();
    }
    void check_op(const Op& o)const{
        check(o.kind>=Op::set&&o.kind<=Op::meta,"unsupported op");
        check(o.leaf>=0&&o.leaf<leaf_count()&&o.slot>=0&&o.slot<slots&&o.other>=0&&o.other<slots&&o.other_leaf>=-1&&o.other_leaf<leaf_count(),"out of range");
    }
    void apply_one(const Op& o){
        switch(o.kind){
        case Op::set:write(o.leaf,o.slot,o.p);break;
        case Op::erase:write(o.leaf,o.slot,{});break;
        case Op::thermal:{auto p=get(o.leaf,o.slot).value_or(Payload{});p[6]^=0xff;p[7]^=0x80;write(o.leaf,o.slot,p);break;}
        case Op::move:{int d=o.other_leaf<0?o.leaf:o.other_leaf;if(o.slot!=o.other||d!=o.leaf){auto p=get(o.leaf,o.slot);if(p){write(d,o.other,p);write(o.leaf,o.slot,{});}}break;}
        case Op::swap:{int d=o.other_leaf<0?o.leaf:o.other_leaf;auto a=get(o.leaf,o.slot),b=get(d,o.other);write(o.leaf,o.slot,b);write(d,o.other,a);break;}
        case Op::alloc:allocate(o.leaf/16);break;
        case Op::drop:drop(o.leaf/16);break;
        case Op::awake:allocate(o.leaf/16);if(chunks_[o.leaf/16].awake!=bool(o.slot)){chunks_[o.leaf/16].awake=bool(o.slot);mark_parent(o.leaf/16);}break;
        case Op::meta:meta_=o.m;break;
        }
    }
public:
    explicit Model(int side):side_(side),n_(side/128),origin_(-side/2){
        check(side>=256&&side<=8192&&side%256==0,"unsupported side");
        chunks_.resize(std::size_t(n_)*n_);root_hashes_.resize(chunks_.size());dl_.reserve(std::size_t(leaf_count()));dc_.reserve(chunks_.size());
    }
    void prepare_trial(){dl_.reserve(std::size_t(leaf_count()));dc_.reserve(chunks_.size());}
    int leaf_count()const{return int(chunks_.size())*16;}
    int side()const{return side_;}
    std::pair<std::int64_t,std::int64_t> position(int id,int slot)const{
        int c=id/16,l=id%16;return {cx(c)*128+l%4*32+slot%32,cy(c)*128+l/4*32+slot/32};
    }
    void initialize(int occupancy,U64 seed){
        check(present_==0,"initialization on live model");
        for(int c=0;c<int(chunks_.size());++c){
            allocate(c);
            if(occupancy==1)chunks_[c].leaf[0].entries.push_back({0,payload(rng(seed))});
            if(occupancy==2)for(auto& l:chunks_[c].leaf){
                l.entries.reserve(768);
                for(int i=0;i<768;++i)l.entries.push_back({std::uint16_t(i),payload(rng(seed))});
            }
        }
    }
    void validate(const std::vector<Op>& ops)const{
        check(ops.size()<=2*journal_cap+16,"transaction capacity");for(auto& o:ops)check_op(o);
    }
    void mutate(const std::vector<Op>& ops){validate(ops);for(auto& o:ops)apply_one(o);}
    void invalidate(){for(int c=0;c<int(chunks_.size());++c)if(chunks_[c].present)for(int l=0;l<16;++l)mark(c,l);}
    double density()const{return double(dl_.size())/std::max<std::size_t>(1,present_*16);}
    double parent_density()const{return double(dc_.size())/std::max<std::size_t>(1,present_);}
    // Reference full traversal never uses cached digests or dirty journal.
    // verify=true compares exact node bytes and independent Murmur digest.
    D128 reference(bool verify,Metrics& m)const{
        Writer independentScratch;std::vector<D128> h(chunks_.size());
        auto test=[&](Bytes b,View fast){
            auto d=murmur(b);
            if(verify){check(std::ranges::equal(b,fast),"canonical bytes mismatch");check(d==reference_mix(b),"independent mix mismatch");}
            m.bytes+=b.size();return d;
        };
        for(int c=0;c<int(chunks_.size());++c)if(chunks_[c].present){
            std::array<D128,16> children{};
            for(int l=0;l<16;++l){
                auto b=ref_leaf(c,l);View fast{};if(verify)fast=leaf_wire(independentScratch,c,l);
                children[l]=test(std::move(b),fast);++m.leaves_hashed;m.records+=chunks_[c].leaf[l].entries.size();
            }
            auto b=ref_chunk(c,children);View fast{};if(verify)fast=chunk_wire(independentScratch,c,children);
            h[c]=test(std::move(b),fast);++m.parents_hashed;
        }
        auto b=ref_root(h);View fast{};if(verify)fast=root_wire(independentScratch,h);
        return test(std::move(b),fast);
    }
    D128 rebuild(bool full,Metrics& m){
        if(full){
            for(int c=0;c<int(chunks_.size());++c)if(chunks_[c].present){
                for(int l=0;l<16;++l)chunks_[c].leaf[l].hash=hash_leaf(c,l,m);
                root_hashes_[c]=chunks_[c].hash=hash_chunk(c,m);
            }
        }else{
            for(int id:dl_)if(chunks_[id/16].present)chunks_[id/16].leaf[id%16].hash=hash_leaf(id/16,id%16,m);
            for(int c:dc_)if(chunks_[c].present)root_hashes_[c]=chunks_[c].hash=hash_chunk(c,m);
        }
        auto t=m.profile?PhaseClock::now():PhaseClock::time_point{};
        auto v=root_wire(scratch_,root_hashes_);auto d=murmur(v);m.bytes+=v.size();
        clear_dirty();if(m.profile)m.global+=phase_ns(t);return d;
    }
    bool exact(const Model& b)const{
        if(side_!=b.side_||origin_!=b.origin_||meta_!=b.meta_||present_!=b.present_)return false;
        for(std::size_t c=0;c<chunks_.size();++c){
            const auto& x=chunks_[c];const auto& y=b.chunks_[c];
            if(x.present!=y.present)return false;
            if(x.present){
                if(x.awake!=y.awake)return false;
                for(int l=0;l<16;++l)if(x.leaf[l].entries!=y.leaf[l].entries)return false;
            }
        }return true;
    }
    Result run(const std::vector<Op>& ops,Path p,double threshold,bool profile=false){
        auto t=profile?PhaseClock::now():PhaseClock::time_point{};
        mutate(ops);Result r;r.met.profile=profile;if(profile)r.met.mutation=phase_ns(t);
        t=profile?PhaseClock::now():PhaseClock::time_point{};
        r.ratio=density();r.parents=parent_density();r.score=std::max(r.ratio,0.2*r.parents);
        r.full=p==Path::old||p==Path::full||((p==Path::adaptive||p==Path::bounded)&&r.score>=threshold)||(p==Path::bounded&&r.ratio>=1.0);
        if(profile)r.met.decision=phase_ns(t);
        if(p==Path::old)r.hash=reference(false,r.met);
        else r.hash=rebuild(r.full,r.met);
        if(p==Path::verified){Metrics q;check(r.hash==reference(true,q),"oracle mismatch");r.met.bytes+=q.bytes;r.met.records+=q.records;r.met.leaves_hashed+=q.leaves_hashed;r.met.parents_hashed+=q.parents_hashed;}
        r.bytes=r.met.bytes;return r;
    }
    void account(Result& r)const{
        r.journal=(dl_.capacity()+dc_.capacity())*sizeof(int);
        r.scratch=scratch_.data.capacity();
        r.retained=sizeof(Model)+chunks_.capacity()*sizeof(Chunk)+root_hashes_.capacity()*sizeof(D128)+r.journal+r.scratch;
        for(auto& ch:chunks_)for(auto& l:ch.leaf){r.entries+=l.entries.size();r.retained+=l.entries.capacity()*sizeof(Entry2);}
        r.bytes=r.met.bytes;
    }
    D128 predecessor()const{
        // Third control: replay the logical state into the unmodified prior World.
        mshfs::World w(origin_,origin_,side_,32,Mixer::murmur128);w.meta(meta_);
        for(int c=0;c<int(chunks_.size());++c)if(chunks_[c].present){
            Coord k{cx(c),cy(c)};w.allocate(k);w.awake(k,chunks_[c].awake);
            for(int l=0;l<16;++l)for(auto& e:chunks_[c].leaf[l].entries){
                auto [x,y]=position(c*16+l,e.slot);w.set(x,y,e.payload);
            }
        }
        for(int c=0;c<int(chunks_.size());++c)if(chunks_[c].present)for(int l=0;l<16;++l){auto [x,y]=position(c*16+l,0);require(std::ranges::equal(w.canonical_leaf(x,y),ref_leaf(c,l)),"predecessor canonical leaf");}
        Stats s;return w.full(s);
    }
    void test_omit_invalidation(){
        // Deliberate fault injection, never an admissible mutation path.
        for(auto& ch:chunks_)if(ch.present)for(auto& l:ch.leaf)if(!l.entries.empty()){l.entries.front().payload[6]^=1;return;}
        throw std::runtime_error("fault injection needs a record");
    }
};
inline bool exact_filter128(D128 a,D128 b,const Model& x,const Model& y){return a==b&&x.exact(y);}
class Session{
    std::mutex mutex_;
    Model model_;
    std::shared_ptr<const int> owner_=std::make_shared<const int>(0);
    U64 revision_=0;bool healthy_=true;
    void advance(){require(revision_!=UINT64_MAX,"revision exhausted");++revision_;}
public:
    struct Fence{std::shared_ptr<const int> owner;U64 revision;};
    class Ticket{
        friend class Session;
        Fence fence_;Model snapshot_;D128 root_{};
        Ticket(Fence f,Model m):fence_(std::move(f)),snapshot_(std::move(m)){}
    };
    explicit Session(Model m):model_(std::move(m)){model_.prepare_trial();}
    Fence fence(){std::scoped_lock l(mutex_);return {owner_,revision_};}
    std::optional<Result> commit(const Fence& f,const std::vector<Op>& ops,Path p,double threshold,bool profile=false){
        std::scoped_lock l(mutex_);
        if(!healthy_||f.owner!=owner_||f.revision!=revision_)return {};
        model_.validate(ops);advance();
        try{return model_.run(ops,p,threshold,profile);}catch(...){healthy_=false;throw;}
    }
    Ticket capture(){
        auto ticket=[&]{std::scoped_lock l(mutex_);require(healthy_,"poisoned session");return Ticket({owner_,revision_},model_);}();
        Metrics q;ticket.root_=ticket.snapshot_.reference(true,q);return ticket;
    }
    bool complete(const Ticket& t){
        std::scoped_lock l(mutex_);
        if(!healthy_||t.fence_.owner!=owner_||t.fence_.revision!=revision_)return false;
        // Even a forced digest collision cannot establish exact equality.
        Metrics q;return exact_filter128(t.root_,model_.reference(true,q),t.snapshot_,model_);
    }
    bool cancel(const Fence& f){std::scoped_lock l(mutex_);if(!healthy_||f.owner!=owner_||f.revision!=revision_)return false;advance();return true;}
    void account(Result& r){std::scoped_lock l(mutex_);model_.account(r);}
    void replace(Model m){
        std::scoped_lock l(mutex_);
        auto nextOwner=std::make_shared<const int>(0);m.invalidate();
        model_=std::move(m);owner_=std::move(nextOwner);revision_=0;healthy_=true;
    }
    Model snapshot(){std::scoped_lock l(mutex_);require(healthy_,"poisoned session");return model_;}
};
}

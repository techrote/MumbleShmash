#pragma once
#include "fixed.hpp"
#include <chrono>
#include <limits>
#include <memory>
#include <tuple>
#include <map>
#include <utility>
namespace mshfs {
using Coord=std::pair<std::int64_t,std::int64_t>;
using Payload=std::array<B,16>; // exact 16-byte suffix of physical-cell fragment
struct Entry{std::uint16_t slot;Payload payload;bool operator==(const Entry&)const=default;};
struct Meta{
    U64 epoch=0,policy=0,event=0;bool settled=false;
    bool operator==(const Meta&)const=default;
};
struct Stats{
    U64 leaves_seen=0,leaves_hashed=0,parents_hashed=0,records=0,leaf_bytes=0,parent_bytes=0,root_bytes=0;
    bool profile=false;
    U64 leaf_encode_ns=0,leaf_mix_ns=0,parent_ns=0,root_ns=0;
};
using PhaseClock=std::chrono::steady_clock;
inline U64 phase_ns(PhaseClock::time_point t){
    return U64(std::chrono::duration_cast<std::chrono::nanoseconds>(PhaseClock::now()-t).count());
}
struct Memory{U64 leaf_capacity_bytes=0,entry_capacity_bytes=0,chunk_object_bytes=0;};
class World {
    struct Leaf{std::vector<Entry> cells;U64 generation=0,cached_generation=0;D128 cached{};};
    struct Chunk{std::vector<Leaf> leaves;bool awake=false;bool valid=false;D128 cached{};};
    std::map<Coord,Chunk> chunks_;
    std::int64_t ox_,oy_;int side_,leaf_,n_;
    Mixer mixer_;
    U64 generation_=0;Meta meta_{};
    const std::shared_ptr<const int> identity_=std::make_shared<const int>(0);
    U64 next(){
        require(generation_!=std::numeric_limits<U64>::max(),"generation exhausted");
        return ++generation_;
    }
    static std::int64_t floor_chunk(std::int64_t x){
        auto q=x/128;return q-(x%128<0?1:0);
    }
    bool contains(std::int64_t x,std::int64_t y)const{
        return x>=ox_ && x<ox_+side_ && y>=oy_ && y<oy_+side_;
    }
    void check_chunk(Coord c)const{
        require(c.first>=floor_chunk(ox_) && c.first<floor_chunk(ox_)+side_/128 &&
                c.second>=floor_chunk(oy_) && c.second<floor_chunk(oy_)+side_/128,"outside chunk window");
    }
    auto locate(std::int64_t x,std::int64_t y)const{
        require(contains(x,y),"outside world");
        Coord c{floor_chunk(x),floor_chunk(y)};
        int lx=int(x-c.first*128),ly=int(y-c.second*128);
        int id=(ly/leaf_)*n_+lx/leaf_;
        std::uint16_t slot=std::uint16_t((ly%leaf_)*leaf_+lx%leaf_);
        return std::tuple{c,id,slot};
    }
    Bytes prefix(B role)const{
        Bytes p{'M','S','H','S','P',1,B(mixer_),role};
        put(p,U64(ox_),8);put(p,U64(oy_),8);put(p,U64(side_),4);
        put(p,128,2);put(p,U64(leaf_),2);return p;
    }
    static void coord(Bytes& p,Coord c){put(p,U64(c.first),8);put(p,U64(c.second),8);}
    static void child(Bytes& p,D128 d){put(p,d[0],8);put(p,d[1],8);}
    Bytes leaf_bytes(Coord c,int id,const Leaf& l)const{
        auto p=prefix(1);coord(p,c);put(p,U64(id),2);put(p,1,1);
        put(p,l.cells.size(),4);put(p,l.cells.size()*32,8);
        p.reserve(p.size()+l.cells.size()*32);
        for(const auto& e:l.cells){
            const auto x=c.first*128+(id%n_)*leaf_+e.slot%leaf_;
            const auto y=c.second*128+(id/n_)*leaf_+e.slot/leaf_;
            coord(p,{x,y});p.insert(p.end(),e.payload.begin(),e.payload.end());
        }
        return p;
    }
    Bytes chunk_bytes(Coord c,bool awake,const std::vector<D128>& children)const{
        auto p=prefix(2);coord(p,c);put(p,1,1);put(p,awake,1);
        put(p,children.size(),4);put(p,children.size()*19,8);
        for(std::size_t i=0;i<children.size();++i){
            put(p,i,2);put(p,1,1);child(p,children[i]);
        }
        return p;
    }
    Bytes root_bytes(const std::vector<std::pair<Coord,D128>>& children)const{
        auto p=prefix(3);put(p,meta_.epoch,8);put(p,meta_.policy,8);
        put(p,meta_.event,8);put(p,meta_.settled,1);
        put(p,children.size(),4);put(p,children.size()*33,8);
        for(const auto& [c,d]:children){coord(p,c);put(p,1,1);child(p,d);}
        return p;
    }
    D128 hash_leaf(Coord c,int id,const Leaf& l,Stats& s)const{
        const auto t=s.profile?PhaseClock::now():PhaseClock::time_point{};
        auto p=leaf_bytes(c,id,l);
        const auto m=s.profile?PhaseClock::now():PhaseClock::time_point{};
        auto d=digest(mixer_,p);
        if(s.profile){s.leaf_encode_ns+=U64(std::chrono::duration_cast<std::chrono::nanoseconds>(m-t).count());s.leaf_mix_ns+=phase_ns(m);}
        ++s.leaves_hashed;s.records+=l.cells.size();s.leaf_bytes+=p.size();
        return d;
    }
    D128 hash_chunk(Coord c,bool awake,const std::vector<D128>& children,Stats& s)const{
        const auto t=s.profile?PhaseClock::now():PhaseClock::time_point{};
        auto p=chunk_bytes(c,awake,children);auto d=digest(mixer_,p);
        if(s.profile)s.parent_ns+=phase_ns(t);
        ++s.parents_hashed;s.parent_bytes+=p.size();return d;
    }
    D128 hash_root(const std::vector<std::pair<Coord,D128>>& children,Stats& s)const{
        const auto t=s.profile?PhaseClock::now():PhaseClock::time_point{};
        auto p=root_bytes(children);auto d=digest(mixer_,p);
        if(s.profile)s.root_ns+=phase_ns(t);
        s.root_bytes=p.size();return d;
    }
public:
    struct Ticket{
    private:
        friend class World;
        std::shared_ptr<const int> owner;Coord c{};int id=0;U64 generation=0;D128 value{};
    };
    World(std::int64_t ox,std::int64_t oy,int side,int leaf,Mixer m):
        ox_(ox),oy_(oy),side_(side),leaf_(leaf),n_(leaf>0?128/leaf:0),mixer_(m){
        require(side>=128 && side<=8192 && side%128==0,"unsupported extent");
        require((leaf==16||leaf==32||leaf==64),"unsupported leaf size");
        require(ox>=-(1LL<<40)&&oy>=-(1LL<<40)&&ox< (1LL<<40)&&oy< (1LL<<40)
                &&ox%128==0&&oy%128==0,"unsupported origin");
    }
    World(const World&)=delete;World& operator=(const World&)=delete;
    void allocate(Coord c){
        check_chunk(c);
        if(chunks_.contains(c))return;
        require(chunks_.size()<4096,"chunk capacity");
        Chunk fresh;fresh.leaves.resize(std::size_t(n_*n_));
        for(auto& l:fresh.leaves)l.generation=next();
        chunks_.emplace(c,std::move(fresh));
    }
    void erase_chunk(Coord c){check_chunk(c);chunks_.erase(c);}
    void set(std::int64_t x,std::int64_t y,Payload p){
        auto [c,id,slot]=locate(x,y);allocate(c);
        auto& l=chunks_.at(c).leaves[std::size_t(id)];
        auto it=std::lower_bound(l.cells.begin(),l.cells.end(),slot,[](const Entry& e,auto s){return e.slot<s;});
        if(it!=l.cells.end()&&it->slot==slot&&it->payload==p)return;
        auto g=next(); // acquire generation before modifying state
        if(it!=l.cells.end()&&it->slot==slot)it->payload=p;
        else l.cells.insert(it,Entry{slot,p});
        l.generation=g;
    }
    void erase(std::int64_t x,std::int64_t y){
        auto [c,id,slot]=locate(x,y);auto found=chunks_.find(c);if(found==chunks_.end())return;
        auto& l=found->second.leaves[std::size_t(id)];
        auto it=std::lower_bound(l.cells.begin(),l.cells.end(),slot,[](const Entry& e,auto s){return e.slot<s;});
        if(it!=l.cells.end()&&it->slot==slot){auto g=next();l.cells.erase(it);l.generation=g;}
    }
    void awake(Coord c,bool value){allocate(c);auto& ch=chunks_.at(c);if(ch.awake!=value){ch.awake=value;ch.valid=false;}}
    void meta(Meta m){meta_=m;}
    // Unknown or incomplete mutation journal -> invalidate all caches, fence tickets.
    // This does not magically detect unreported writes; all model state is private.
    void invalidate_all(){
        for(auto& [c,ch]:chunks_){
            (void)c;ch.valid=false;
            for(auto& l:ch.leaves)l.generation=next();
        }
    }
    // Restore into the SAME owner instance, never restore internal generations.
    // Source is another synthetic model with identical layout/algorithm.
    void restore(const World& saved){
        if(this==&saved){invalidate_all();return;}
        require(ox_==saved.ox_&&oy_==saved.oy_&&side_==saved.side_&&leaf_==saved.leaf_&&mixer_==saved.mixer_,"restore schema mismatch");
        auto replacement=saved.chunks_;
        for(auto& [c,ch]:replacement){
            (void)c;ch.valid=false;
            for(auto& l:ch.leaves){l.generation=next();l.cached_generation=0;}
        }
        chunks_.swap(replacement);meta_=saved.meta_;
    }
    Ticket capture(std::int64_t x,std::int64_t y)const{
        auto [c,id,slot]=locate(x,y);(void)slot;
        const auto& l=chunks_.at(c).leaves[std::size_t(id)];
        Ticket t;t.owner=identity_;t.c=c;t.id=id;t.generation=l.generation;
        // Synchronous immutable snapshot result. No thread-safety claim.
        t.value=digest(mixer_,leaf_bytes(c,id,l));return t;
    }
    bool complete(const Ticket& t){
        if(t.owner!=identity_)return false;
        auto ch=chunks_.find(t.c);if(ch==chunks_.end())return false;
        auto& l=ch->second.leaves[std::size_t(t.id)];
        if(l.generation!=t.generation)return false;
        if(l.cached_generation!=l.generation){l.cached=t.value;l.cached_generation=l.generation;ch->second.valid=false;}
        return true;
    }
    D128 incremental(Stats& s){
        std::vector<std::pair<Coord,D128>> root;root.reserve(chunks_.size());
        for(auto& [c,ch]:chunks_){
            bool dirty=!ch.valid;
            for(std::size_t i=0;i<ch.leaves.size();++i){
                auto& l=ch.leaves[i];++s.leaves_seen;
                if(l.generation!=l.cached_generation){
                    l.cached=hash_leaf(c,int(i),l,s);l.cached_generation=l.generation;dirty=true;
                    // Parent invalid before any later allocation or exception.
                    ch.valid=false;
                }
            }
            if(dirty){
                std::vector<D128> children;children.reserve(ch.leaves.size());
                for(const auto& l:ch.leaves)children.push_back(l.cached);
                ch.cached=hash_chunk(c,ch.awake,children,s);ch.valid=true;
            }
            root.emplace_back(c,ch.cached);
        }
        return hash_root(root,s);
    }
    // Independent full traversal; no cached digests, dirty flags or tickets read.
    // Shared wire encoding/mixer only. Canonical encoding has separate byte tests.
    D128 full(Stats& s)const{
        std::vector<std::pair<Coord,D128>> root;
        for(const auto& item:chunks_){
            const auto& c=item.first;const auto& ch=item.second;
            std::vector<D128> children;
            int id=0;
            for(const auto& l:ch.leaves){++s.leaves_seen;children.push_back(hash_leaf(c,id++,l,s));}
            root.emplace_back(c,hash_chunk(c,ch.awake,children,s));
        }
        return hash_root(root,s);
    }
    Memory memory()const{
        Memory m;
        for(const auto& [c,ch]:chunks_){
            (void)c;m.chunk_object_bytes+=sizeof(Coord)+sizeof(Chunk);
            m.leaf_capacity_bytes+=ch.leaves.capacity()*sizeof(Leaf);
            for(const auto& l:ch.leaves)m.entry_capacity_bytes+=l.cells.capacity()*sizeof(Entry);
        }
        return m;
    }
    Bytes canonical_leaf(std::int64_t x,std::int64_t y)const{
        auto [c,id,slot]=locate(x,y);(void)slot;return leaf_bytes(c,id,chunks_.at(c).leaves[std::size_t(id)]);
    }
};
}

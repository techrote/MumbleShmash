#include "digest.hpp"
extern "C" void msh_evolution_abi(unsigned id,const void* p,std::size_t n,std::uint64_t seed,void* out) noexcept {
 auto d=evo::portable[id+2](static_cast<const evo::B*>(p),n,static_cast<evo::U>(seed));std::memcpy(out,d.data(),16);
}

#include "candidate.hpp"
extern "C" void msh_classic_abi(unsigned id,const void* in,std::size_t n,std::uint64_t seed,void* out) noexcept {
    const auto d=msh_classic::hashes[id](static_cast<const msh_classic::Byte*>(in),n,static_cast<std::uint32_t>(seed));
    std::memcpy(out,d.data(),msh_classic::widths[id]/8);
}

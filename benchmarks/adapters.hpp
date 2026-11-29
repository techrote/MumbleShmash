#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mshbench {
using Byte = unsigned char;
using Digest = std::array<Byte,32>;
using Hash = Digest(*)(const Byte*,std::size_t);
struct Algorithm {
    const char* id;
    unsigned bits;
    const char* revision;
    const char* seed;
    const char* dispatch;
    const char* missing;
    unsigned alignment;
    Hash hash;
};
struct Cpu {
    std::string brand;
    bool x86=false, sse42=false, aes=false, pclmul=false, sha=false;
    bool avx=false, avx2=false, avx512f=false, osxsave=false;
    bool ssse3=false, sse41=false;
};
Cpu cpu_features();
std::vector<Algorithm> registry(const Cpu&);
void check_known_answers(const std::vector<Algorithm>&);
std::string hex(const Digest&, unsigned bits);
}

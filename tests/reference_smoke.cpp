#include "MurmurHash3.h"
#include <bit>
#include <cstdint>
#include <iostream>

int main() {
    // Pinned upstream uses native-endian loads and stores.
    if constexpr (std::endian::native != std::endian::little) {
        std::cerr << "Reference smoke is limited to little-endian platforms\n";
        return 77;
    }
    alignas(16) const unsigned char hello[16] = {'h','e','l','l','o'};
    std::uint32_t h32 = 0;
    std::uint64_t h128[2] = {};
    MurmurHash3_x86_32(hello, 5, 0, &h32);
    MurmurHash3_x64_128(hello, 5, 0, h128);
    if (h32 != UINT32_C(0x248bfa47) ||
        h128[0] != UINT64_C(0xcbd8a7b341bd9b02) ||
        h128[1] != UINT64_C(0x5b1e906a48ae1d19)) {
        std::cerr << "MurmurHash3 hello known-answer mismatch\n";
        return 1;
    }
    MurmurHash3_x86_32(hello, 0, 0, &h32);
    MurmurHash3_x64_128(hello, 0, 0, h128);
    if (h32 || h128[0] || h128[1]) {
        std::cerr << "MurmurHash3 empty known-answer mismatch\n";
        return 1;
    }
    std::cout << "Reference smoke PASS (32-bit and x64-128; little endian)\n";
    return 0;
}

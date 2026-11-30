// Standalone synthetic raw-byte FNV witness. No CyberSand source or writer.
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    std::ifstream input(argv[1], std::ios::binary);
    if (!input) return 2;
    constexpr std::uint64_t limit = 4ULL * 1024 * 1024;
    std::uint64_t count = 0;
    std::uint64_t h = 1469598103934665603ULL;
    std::array<char, 4096> data{};
    while (input) {
        input.read(data.data(), static_cast<std::streamsize>(data.size()));
        const auto n = input.gcount();
        if (n < 0 || static_cast<std::uint64_t>(n) > limit-count) return 2;
        count += static_cast<std::uint64_t>(n);
        for (std::streamsize i = 0; i < n; ++i) {
            h ^= static_cast<unsigned char>(data[static_cast<std::size_t>(i)]);
            h *= 1099511628211ULL;
        }
    }
    if (input.bad() || !input.eof()) return 2;
    std::cout << count << " " << h << "\n";
}

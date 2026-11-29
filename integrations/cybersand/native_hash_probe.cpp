// Original MSH research probe, not engine code. Not yet compiled against CyberSand.
// No changes to World methods. All calls on one serialized completed owner.
#include "cybersand/world.hpp"
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <stdexcept>

using Clock = std::chrono::steady_clock;

int main(int argc, char** argv) {
    try {
        const int side = argc > 1 ? std::stoi(argv[1]) : 512;
        const std::string scenario = argc > 2 ? argv[2] : "settled";
        const int ticks = argc > 3 ? std::stoi(argv[3]) : 12;
        const int workers = argc > 4 ? std::stoi(argv[4]) : 1;
        if ((side != 256 && side != 512 && side != 2048) ||
            (scenario != "settled" && scenario != "sparse" && scenario != "dense") ||
            ticks < 1 || ticks > 30 || (workers != 1 && workers != 4))
            throw std::invalid_argument("side 256/512/2048, settled/sparse/dense, ticks 1..30, workers 1/4");
        auto cfg = std::make_unique<cybersand::WorldConfig>();
        cfg->worker_threads = static_cast<std::uint32_t>(workers);
        auto owner = std::make_unique<cybersand::World>(*cfg);
        auto& w = *owner;
        w.reserve_region({-128, -128, side + 256, side + 256});
        for (int x = 0; x < side; ++x) w.set(x, side - 1, cybersand::Material::Wall);
        if (scenario == "settled" || scenario == "sparse") {
            for (int y = 0; y < side; y += 64)
                for (int x = 0; x < side; x += 64) w.set(x, y, cybersand::Material::Wall);
        }
        if (scenario == "dense" || scenario == "sparse") {
            const int n = scenario == "dense" ? side : 64;
            for (int y = 0; y < n / 2; ++y)
                for (int x = 0; x < n; ++x)
                    w.set(x, y, (x + y) % 3 ? cybersand::Material::Sand : cybersand::Material::Water);
        }
        for (int i = 0; i < 4; ++i) (void)w.tick();
        std::cout << "scenario,side,workers,tick,active_chunks,allocated_chunks,resident_cell_bytes,physical_version,phase,rep,elapsed_ns,digest_hex\n";
        const auto emit = [&](const char* phase, int rep, Clock::duration d, std::uint64_t v) {
            std::cout << scenario << ',' << side << ',' << workers << ',' << w.completed_tick_index()
                      << ',' << w.active_chunk_count() << ',' << w.chunk_count()
                      << ',' << w.resident_cell_bytes() << ',' << w.physical_state_hash_version()
                      << ',' << phase << ',' << rep << ','
                      << std::chrono::duration_cast<std::chrono::nanoseconds>(d).count()
                      << ',' << std::hex << v << std::dec << '\n';
        };
        for (int i = 0; i < ticks; ++i) {
            const auto start = Clock::now();
            (void)w.tick();
            const auto end = Clock::now();
            if (w.has_failed()) throw std::runtime_error("World tick failed");
            emit("tick-no-explicit-hash", i, end - start, 0);
        }
        // Warm-up excluded. Rotate order to reduce cache/order confounding.
        (void)w.state_hash(); (void)w.content_hash(); (void)w.physical_state_hash();
        for (int rep = 0; rep < 9; ++rep) {
            for (int arm = 0; arm < 3; ++arm) {
                const int kind = (rep + arm) % 3;
                const auto start = Clock::now();
                const auto value = kind == 0 ? w.state_hash() : kind == 1 ? w.content_hash() : w.physical_state_hash();
                const auto end = Clock::now();
                emit(kind == 0 ? "state_hash" : kind == 1 ? "content_hash" : "physical_state_hash",
                     rep, end - start, value);
            }
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "MSH probe failed: " << e.what() << '\n';
        return 1;
    }
}

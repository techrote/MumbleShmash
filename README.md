# MumbleShmash

**Less murmur. More smash.**

Experimental high-performance, non-cryptographic hashing descended from Austin Appleby's MurmurHash3. CyberSand is the first intended proving ground, not a mandatory dependency.

## Research questions

- Can a recognisable MurmurHash3 derivative beat the original at equivalent digest width and adequate statistical quality?
- Can fixed-size, structured simulation inputs outperform modern general-purpose hashes?
- Can hardware-aware implementation, batching and incremental spatial fingerprints reduce end-to-end engine cost?
- Where is deliberately reduced mixing acceptable, and where must it be rejected?

## Status

**Research bootstrap — no production MSH algorithm, published speedup, or CyberSand adoption yet.** Names below describe candidate research lanes, not completed products.

| Lane | Research focus |
|---|---|
| Classic | Murmur-derived scalar mixing and finalisation |
| Lite | Explicitly bounded quality/cost trade-offs |
| Wide | Independent accumulators, SIMD and bulk throughput |
| Fixed | Canonical fixed-layout and small-key hashing |
| Silicon | AES, carry-less multiplication and other hardware-assisted designs |
| Spatial | Coordinate-bound, incremental hierarchical fingerprints |
| Auto | Dispatch between bit-identical qualified implementations of an algorithm |

## Project principles

- Retain pristine, pinned MurmurHash3 source and document algorithmic ancestry.
- Compare against same-width MurmurHash3, FNV-style engine hashing, XXH3, rapidhash, CRC32C, BLAKE3 and software/hardware SHA-256 where relevant.
- Require measured hash quality, reproducibility, negative results and end-to-end workload evidence.
- Different algorithms get different IDs. Hardware dispatch must not silently change digest semantics.
- No security claims: retain cryptographic digests for provenance, adversarial integrity and authoritative content identity where required.
- Never trade simulation correctness for an unverified speed claim.

## Build the pinned reference

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

This runs a small known-answer smoke test, not statistical qualification or performance measurement. [CI](https://github.com/techrote/MumbleShmash/actions) exercises the reference on Linux, Windows and macOS.

## Research queue

Start with [MSH-001: benchmarks](https://github.com/techrote/MumbleShmash/issues/1), [MSH-002: qualification](https://github.com/techrote/MumbleShmash/issues/2) and [MSH-006: CyberSand profiling](https://github.com/techrote/MumbleShmash/issues/6). See the [full issue queue](https://github.com/techrote/MumbleShmash/issues) for algorithm experiments, spatial research and the adoption gate.

See [research charter](docs/RESEARCH_CHARTER.md), [roadmap](docs/ROADMAP.md), [qualification contract](docs/QUALIFICATION.md), [lineage](upstream/murmur3/README.md) and [CyberSand integration](integrations/cybersand/README.md) for the current research contracts.

Original upstream: [aappleby/smhasher](https://github.com/aappleby/smhasher). Independent qualification target: [SMHasher3](https://github.com/fwojcik/smhasher3).

## Licensing

The original MurmurHash3 files carry their author's public-domain dedication. Licensing of new project code remains an owner decision; do not assume the upstream dedication applies to new contributions.

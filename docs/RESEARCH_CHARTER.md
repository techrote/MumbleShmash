# Research charter — MSH-001

## Intent

Develop a credible independent family of non-cryptographic hashes descended from MurmurHash3, with demonstrated advantages on CyberSand and independently reproducible benchmarks. The playful project name is intentional; evidence standards are not relaxed.

## Hypotheses

H1: Remove or reschedule unnecessary mixing, exploit independent accumulators and tune finalisers to improve throughput at comparable output width and statistical quality.
H2: Fixed-size canonical encodings and inlining reduce latency for coordinates, descriptors and cell records versus general-purpose hashes.
H3: SIMD, AES and carry-less multiplication offer useful architecture-dependent throughput or latency improvements.
H4: Dirty-block/chunk fingerprint hierarchies may yield larger end-to-end wins than a faster one-shot digest.
H5: Some reduced-quality fingerprints can be safe as speculative filters if equality is independently verified. Reject weaker digests as sole authoritative identities.

## Design principles

- C++20 initial research toolchain; portable unsigned arithmetic, explicit little-endian loads/stores, no uninitialised padding or undefined behaviour in new implementations.
- Prefer no allocation, bounded reads and explicit length/seed semantics; stream and one-shot equality only where specified.
- Digest width, domain, encoding, algorithm version and seed are part of the contract. Never substitute another algorithm under an existing identity.
- Hardware implementations of the same version must be bit-identical to scalar reference, including tails and unaligned inputs. Dispatch by supported features; portable fallback required.
- Keep alternative hardware-dependent algorithms as separate IDs. Do not assume all targets support SHA, AES, AVX2, AVX-512 or NEON.
- Research candidates start Draft/HOLD. Independently review correctness, evidence and licensing before promotion. No CyberSand mainline changes without workload benefit and compatibility review.
- Preserve failed hypotheses and raw data. Never present targets as measurements or select only favourable lengths.

## Scope exclusions

Not cryptographic, MAC, password hashing, hostile-input hash-table DoS protection or a replacement for security-sensitive SHA-256. Untrusted input, persisted identities, provenance and compare-and-swap contracts require separate threat-model review. A hash match alone is not proof of equality.

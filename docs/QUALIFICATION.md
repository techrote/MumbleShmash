# Qualification contract

## Baselines

MurmurHash3 x86-32, x86-128, x64-128; actual CyberSand FNV-style hashes (do not assume standard FNV offset basis); FNV-1a64; XXH3 64/128; rapidhash; hardware CRC32C; BLAKE3; portable and accelerated SHA-256. Pin source versions, licenses and build flags; compare matched widths/guarantees, label other comparisons as contextual.

## Benchmark design

- Test 0, 1, 2, 4, 8, 12, 16, 24, 32, 64, 128, 256, 512, 4096 bytes, larger chunks and actual record sizes; cover tails and offsets.
- Distinguish dependent single-call latency, independent-key throughput, cache-resident bulk, DRAM-resident bulk, multi-thread scaling and full engine operations.
- Record CPU model, feature flags/dispatch, OS, compiler, optimisation, memory size, affinity, workload seed, cache regime, input/output widths, revision and binary identity. Warm up; randomise comparison order; repeat and report medians and dispersion. Prevent dead-code elimination; separately account for harness overhead.
- Do not extrapolate hosted CI timings to owner hardware. Priority machines: Ryzen 5 2600 and Xeon E5-2686 v4; report detected CPU features, not assumed support. Linux/Windows first; ARM and WASM later. GPU only when data residency and transfer costs justify it.
- End-to-end profile hash computation separately from allocation, canonical encoding, sorting, IO, flushes, and comparison/locking. Report Amdahl-limited application gains and any extra memory/update costs.

## Statistical and correctness gates

- Independent pinned SMHasher3 suite, with configuration, complete reports, seed tests and failure dispositions. Establish baseline expected failures before comparing.
- Test avalanche, bit independence, distributions, low-entropy and repeated keys, differential collisions and adversarially structured inputs. Quantify statistical uncertainty and multiple-testing effects. No zero-collision guarantee.
- Use structured CyberSand fixtures: blank/solid chunks, repeated materials, sparse edits, swapped positions, mirrored structures, boundary transfers, temperature/state changes, dense activity and varied seeds.
- New code: known-answer vectors; length/tail/alignment coverage; fuzz and sanitizers; cross-compiler/platform reproducibility; scalar/dispatch parity. Do not run unmodified upstream code as an assumed sanitiser-clean production implementation.
- Require explicit algorithm IDs and digest encodings. 32-bit fingerprints are not unique identifiers; collision risk depends on population and usage. For a reduced-quality filter, independently verify equality before reuse.
- Spatial: compare incremental roots to full recomputation after mutations, swaps, deletion, restoration, rollback, re-entry and concurrent worker completion. Ensure coordinates/domain separation and canonical child ordering; avoid commutative XOR-only aggregation.
- Public results must include exact code/configuration, raw machine-readable data, negative results, limitations and independently reproduced claims. CI green is not evidence of competitive performance.

## Promotion

Research only -> candidate -> independently qualified -> engine shadow -> owner-approved adoption. Historical hashes and external SHA-256 contracts remain readable. Never silently relabel or replace them. All candidate APIs provisional until approved.

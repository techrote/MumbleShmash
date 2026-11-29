# WIDE-SILICON-001 — Draft/HOLD

Frozen application d5d585e963daf32229b9daff4a6e30fe18b9f994; tree b5ff5f8747e88758963c7848255c30d734047d10. Read handover at d7dec419b6a821dd11d4e257a5dbfa2361ec17d4. Links: #4, #11. No shared registry/build changes or CyberSand writes.

## Identity and scope

The experiment accelerates the historical **murmur3-x86-32** ID, not a new digest. Lane-local implementation IDs: wide-m32-serial-v1, wide-m32-interleaved-v1, wide-m32-avx2x8-v1, wide-m32-masked-v1. All produce exactly one existing 32-bit digest per record in input order. A seed is the original unsigned 32-bit seed, shared by records of a call; comparison uses seed zero. Output words are host integers; canonical byte encoding is little endian (explicit shifts in verification). No replacement of original reference, persisted identities, random mixer or cryptographic authority. No streaming contract. Caller provides valid buffers/strides, len <= INT_MAX, including valid sentinel for empty keys. 32-bit collision budget is inadequate for authoritative equality.

For each full little-endian word k, k = rotl(k * cc9e2d51,15) * 1b873593; h = rotl(h xor k,13)*5 + e6546b64. Zero-extend final 0–3 bytes and apply same key mix; xor length; fmix32 (xor shifts 16,13,16; multipliers 85ebca6b and c2b2ae35). All operations modulo 2^32. AVX2 performs same operations across eight separate states. Four-key batches and incomplete groups use scalar; not eight-way acceleration for one buffer. The scalar interleave may be autovectorized by the compiler (baseline ISA); do not assume instruction-level scalar-only. Separate AVX2 object; CPUID leaf 1 XSAVE/OSXSAVE/AVX, XGETBV XMM/YMM state, leaf 7 AVX2. Masked mode bypasses accelerated code; WIDE_DISABLE_X86 also builds without it. No unsafe forced AVX2.

| Path | Semantics | Width | Availability |
|---|---|---:|---|
| serial, interleaved, AVX2x8 | original Murmur3 x86-32, unchanged seed/tails | 32 | portable fallback, AVX2 guard |
| original x64-128 / x86-128 | original, different algorithms | 128 | frozen reference |
| XXH3-64/128, rapid-64 | unrelated hashes, contextual | 64/128 | exact pinned optional registry |
| CRC32C / SHA-NI | checksum / cryptographic digest, not equivalent | 32/256 | frozen ISA-gated registry |
| AESENC, CLMUL low half, 64-bit multiply emulation | raw operation controls, **not registered digests** | n/a | separately gated |

AVX2 low-64 multiply uses 3 packed unsigned low-32 x 32 multiplies, two high-half shifts, cross-term add, shift and final add. It is exact modulo 2^64 but not a new hash. AES round has a zero-state/key KAT; PCLMUL has bitwise portable polynomial-product oracle. No mixing-quality or security claim; a complete AES/CLMUL-derived digest would require distinct ID, portable spec and full independent qualification. No AVX512/NEON/WASM implementation.

## Reproduction

From root, use fresh paths. Linux:
    python benchmarks/deps.py --dir wide-deps --only xxhash rapid sha-intrinsics
    cmake -S experiments/wide-silicon -B wide-build -DCMAKE_BUILD_TYPE=Release -DMSH_DEPS_DIR="$PWD/wide-deps"
    cmake --build wide-build --config Release --parallel
    ctest --test-dir wide-build -C Release -R wide_equivalence --output-on-failure
    python experiments/wide-silicon/run.py --build wide-build --out wide-evidence --profile quick

Windows x64 Developer PowerShell: same commands, add -A x64 and use an absolute dependency directory (-DMSH_DEPS_DIR=C:/path/wide-deps). Use --profile full, idle machine, consistent power plan, cool-down repeats, archive CPU identification/affinity and physical cache topology. Run separately on Broadwell Xeon E5-2686 v4 and Ryzen 5 2600; do not assume actual CPUID/OS support. Build a separate -DWIDE_DISABLE_X86=ON for no-ISA witness. Clang/GCC sanitizer build -DWIDE_SANITIZE=ON and run --tests-only. Never enable AVX2 globally.

## Measurement

Frozen registry source compiled into a lane executable via read-only CMake extension. The comparison uses original direct Murmur32 and the frozen registry (includes materialization overhead), and identical seed/encoding. Batch sizes 1/2/4/8/16, fixed lengths including empty and high tails, 4KiB records, 16KiB/8MiB and full 128MiB working-set labels. Batch outputs are folded in order; same-ID witness agreement checked. Warm-up, deterministic shuffle, raw trials and median/MAD. Stride is padded to 16 bytes (including fixture records); packing/copy occurs outside timer, but actual lane loads and tail staging are timed. Fixture runner verifies bridge and permanently labels synthetic-source-shaped; fixture generation is not hash timing. Whole-buffer rows separately time one key of 4KiB–8MiB (128MiB full), whereas bulk-working-set rows are independent 4KiB records. Offset-1 rows omit alignment-restricted legacy paths. Single-key rows do not activate AVX2. Dependent-latency rows use a digest-derived next record index, one hash in flight and identical starting slot; they are distinct from independent batch=1 throughput. Index/fold/function-call overhead is included, zero-length or short digest cycles may repeat slots, and the rows do not prove instruction latency. Full profile expands fixed/bulk trials and working sets; bridge fixture runs remain quick (three trials). Raw operations TSV reports call-inclusive timings for four scalar versus four emulated low-64 multiplies, polynomial reference versus PCLMUL and raw AESENC; these are not hash throughput or equivalent digest comparisons. Small trial durations, cache/DRAM residency, frequency, thermal and owner CPU performance unverified. Fold cost is included; different width folds incur different costs. No subtraction or extrapolation. The original native oracle has historical aliasing/object-lifetime limitations; only lane code is sanitized.

## Qualification

KAT empty, hello, seed 1 and pinned SMHasher3 verification B0F57EE3; aligned original differential oracle, exact sized buffers with offsets 0–31, lengths 0–256, four seeds, varied counts and high-bit pseudorandom tails, long-buffer parity; masked dispatch plus separate no-x86 build. Canonical witness across builds. Same digest semantics, so no new statistical quality claim: original baseline findings remain applicable; full candidate suite and owner acceptance not established. No new algorithm registered as production. Separate self-review is not external review. CI results must be checked at the actual head; unsupported ISA is SKIP. Hosted results not owner qualification. License decision outstanding.

## Bounded load-path recovery

The staged path is retained as a control. A second opt-in AVX2 direct-load variant packs eight exact-width memcpy loads through setr_epi32, preserving high-bit tails and the CPUID/XCR0 gate. The portable scalar uses exact-width memcpy on little-endian and explicit decoding on other hosts. This tests a compiler/code-generation hypothesis raised by the initial Windows regression, not a proven explanation. Existing automatic mode still selects the staged path on supported hardware; direct mode is an explicit experiment, neither is a production selection policy. No out-of-bounds gather, aligned-load assumption, or digest change. All five paths undergo equivalence and cross-build witness checks. Compare both paths within each exact revision/run; do not attribute timing differences across different hosted processors solely to the load change.

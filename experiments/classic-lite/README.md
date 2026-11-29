# CLASSIC-LITE-001 — scalar invention laboratory (Draft/HOLD)

Frozen application d5d585e963daf32229b9daff4a6e30fe18b9f994, tree b5ff5f8747e88758963c7848255c30d734047d10; dispatch handover d7dec419b6a821dd11d4e257a5dbfa2361ec17d4. #3, stacked on #11. No common source changed. No production ID, license, merge or CyberSand mutation.

## Design and dependency chains
Murmur x86-32 full word: multiply, rol15, multiply; xor into h, rol13, multiply-by-five and add. Each full word serially updates h. x64-128 mixes two words separately (multiply, rol31/33, multiply) but a receives b and b receives the new a; the inter-state additions force a dependency across each full block. Tail uses partial LE words and mixer only; final length xor, cross-add, fmix, cross-add. Original files untouched.
- independent128 eliminates exactly the two per-block cross-state additions; both multiply/rotate/affine chains can progress independently. Retains 128 bits and final original cross-coupling; this does not prove good mixing between input halves.
- stripe32 unrolls the original x86-32 recurrence into two stripes; merge via xor with rotated second state, length xor and fmix32. 32-bit result, no claim of 64-bit equivalence. Seed and linear combination may introduce weaknesses.
- single64 uses a single x64 first-word mixer and state affine step; no genuine original 64-bit Murmur3 counterpart. Compare XXH3-64, rapid64 and engine FNV; do not truncate x64-128.
- lite64 removes the state affine step, preserving the word mixer and finalizer. Commutativity makes same-length word permutations exact collisions for every seed, so reject general identity use. Full equality is mandatory even in a speculative filter; stale/replacement candidates and deliberate equal digests are checked. No cache lifecycle or application adoption claimed.

Constants are fixed parent values, not a statistical search. See PREREGISTRATION.md committed before execution and reference.py for independent arithmetic. Source contract: unsigned modulo arithmetic, memcpy LE full words with explicit byte fallback, exact tail bytes, null only for zero length, no allocations in candidate, no streaming, no hidden dispatch. A 32-bit length fold is modulo 2^32.

## Reproduce from repository root (Linux/Windows)
Use a clean lane checkout, full history (frozen commit required) and fresh directories. CMake 3.20+, Python 3.10+, C++20.
    cmake -S experiments/classic-lite -B cl-build -DCMAKE_BUILD_TYPE=Release
    cmake --build cl-build --config Release --parallel
    ctest --test-dir cl-build -C Release --output-on-failure
    python experiments/classic-lite/quality.py --exe cl-build/classic_lab --out cl-quality
On Windows use cl-build/Release/classic_lab.exe (MSVC multi-config). Use clang/GCC ASan+UBSan separately with -DMSH_CLASSIC_SANITIZE=ON and quality.py --safety-only. Raw requests, outputs, stderr, SHA-256 and phase reports retained. Candidate oracle executes arbitrary precision lane-wise reductions; deterministic exact-end offsets and random lengths exercise both implementations. Not coverage-guided fuzz. CI compares canonical output file digests, not platform-specific binaries.

    python experiments/classic-lite/overlay.py --out cl-overlay
    python benchmarks/deps.py --dir cl-deps --only xxhash rapid
    cmake -S cl-overlay/benchmarks -B cl-bench -DCMAKE_BUILD_TYPE=Release -DMSH_DEPS_DIR=/absolute/path/to/cl-deps
    cmake --build cl-bench --config Release --parallel
    python cl-overlay/benchmarks/run.py --exe cl-bench/msh_bench --build-dir cl-bench --output cl-timing --profile quick
    python cl-overlay/benchmarks/report.py cl-timing

Windows use -A x64 and cl-bench/Release/msh_bench.exe, absolute Windows deps path. Optional deps are pinned and clean-gated. Overlay script obtains exact frozen files via git show, records all original and generated hashes, changes only copies: candidate wrappers, local registry, oracle KATs and extra lengths 23/38/40. Original runner/CSV/aggregation unchanged. Preserve manifest with timings; do not compare unmatched widths. Dependent slot chains include digest/address overhead and may cycle; no control subtraction. Independent profile is pointer-dispatched, not inlined fixed-size. Full profile on Ryzen 5 2600 and Broadwell Xeon E5-2686 v4: repeat --profile full in new output dirs with recorded power plan, affinity, clocks, compiler flags and thermal/counter context. Working-set labels not verified cache residency. Hosted quick/smoke results illustrative only.

## Gates
Raw bounded training/holdout and structured collision reports; preserve failures and non-excursions separately. No quality verdict inferred from green CI. Lite predicted failure is retained, not waived. No full/extended independent candidate SMHasher3, owner timing, real engine captures or external reviewer yet. Fixture bridge remains synthetic-source-shaped; see fixture adapter and CI. No winner until evidence supports a defensible shortlist; even a shortlist is HOLD. A separate candidate external build needs reviewed ABI/verification constants and licensing separation per qualification/SMHASHER3.md; do not represent baseline smoke as candidate campaign.

## Post-screen review and supplementary timing
Run `python experiments/classic-lite/review.py --exe cl-build/classic_lab --out cl-review` for explicit algebraic collision witnesses and oracle KAT vectors. This is a separate adversarial diagnostic, not an extension of the preregistered statistical inference or a retuning pass. For Independent128 the uncoupled lanes create a conditional effective-width bound: with lane 1 constant, lane 0 can occupy only 2^64 states; final bijections cannot restore lost distinctions. Exact constructed collisions verified for all four candidate IDs. Invertible noncryptographic recurrences can be targeted; the 128-bit conditional weakness is more concerning than a generic chosen 64-bit collision. Lite is rejected as a generic digest based also on ordinary structured permutations/repetitions.

`classic_filter_bench` times precomputed-digest comparisons and canonical equality in a separate TU (no LTO). Equal, digest-miss, and forced first/last-byte collision scenarios, 256 slots, five interleaved trials; all accepted-hit witnesses verified. Does not include hash generation, cache lookup or actual application cost. Retain CSV and timing environment; no admission for Lite. `filter_summary.py` aggregates the raw data. The overlay additionally includes allocation-free portable parent32/128 controls with identical candidate load helpers, KATs and original aligned parity 0..513, and 64/128 KiB larger-record cases. These are separately identified implementations of parent digest contracts, not new algorithms.

For independent suite locally on Linux: `python experiments/classic-lite/external.py --source cl-smh-src --build cl-smh-build --out cl-smh-bounded --mode bounded --timeout 120`. Full/extended modes run in fresh directories with explicit timeout and seed; expect long runtimes. No linked suite binary redistributed. The external candidate registration uses the pinned framework's exact verification recipe, separate C++20 ABI, and explicit canonical-both digest semantics. 

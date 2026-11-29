# FIXED-SPATIAL-001 — Draft/HOLD

Research only, #5 and #6. Base exact application d5d585e963daf32229b9daff4a6e30fe18b9f994 (tree b5ff5f8747e88758963c7848255c30d734047d10); handover d7dec419b6a821dd11d4e257a5dbfa2361ec17d4. No other candidate dependency, engine edits, authoritative substitution, production registry allocation, release or license decision. Full quality and owner acceptance remain HOLD. See SCHEMA.md, PILOT.md and candidates.json.

## Research questions and evidence

A: Does fixed-size, separately domain-tagged 64-bit Murmur-derived mixing help on 8/16/23/32/38/40-byte shapes? The fixed candidate has two independent word chains, truncated to 64 bits after one fmix64; it is not the original Murmur and not a stream hash. Each lane is deliberately simple and may have exploitable differential structure. A finite avalanche screen is insufficient to establish quality. The candidate is not a security primitive. Reject as sole authority. Any speculative reuse requires independent exact bytes; tests exercise an intentionally forced collision.

B: Does skipping serialization/mixing of unchanged leaves help even with a conventional mixer? Compare the SAME hierarchy with portable original-style Murmur128 and pinned XXH3-128; neither is a new mixing algorithm. Root IDs differ. Each model has ordered coordinate-bound chunks and leaves with explicit allocated-empty vs absent semantics. Model is not CyberSand physical state: no engine dependency/pressure topology/quantity ledger/etc. Consult SCHEMA.md. This intentionally prioritizes work reduction, not an invented 128-bit mixer. Full recomputation does not read cached digests, dirty flags or worker tickets. The oracle shares canonical serialization and the mixer, so independent wire-format witnesses and future separate implementation review remain necessary.

## Linux or WSL

From repository root; paths below are disposable. Verify exact checked-out candidate SHA before running. Without dependency acquisition, portable Murmur and both FNV controls run; XXH3/rapidhash absent. For full comparisons explicitly acquire the two already pinned foundation research controls:

    python3 benchmarks/deps.py --dir /tmp/msh-fs-deps --only xxhash rapid
    cmake -S experiments/fixed-spatial -B /tmp/msh-fs-build -DCMAKE_BUILD_TYPE=Release -DMSH_DEPS_DIR=/tmp/msh-fs-deps
    cmake --build /tmp/msh-fs-build --parallel
    ctest --test-dir /tmp/msh-fs-build --output-on-failure
    python3 experiments/fixed-spatial/run.py --exe /tmp/msh-fs-build/msh_fixed_spatial --build-dir /tmp/msh-fs-build --out /tmp/msh-fs-owner-01 --profile full

For portable sanitizers:

    cmake -S experiments/fixed-spatial -B /tmp/msh-fs-san -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug -DMSH_FS_SANITIZE=ON
    cmake --build /tmp/msh-fs-san --parallel
    ctest --test-dir /tmp/msh-fs-san --output-on-failure

## Windows x64 (PowerShell, Visual Studio 2022 toolchain)

    $Root = 'C:\scratch\MumbleShmash'
    Set-Location $Root
    git rev-parse HEAD
    py -3 benchmarks/deps.py --dir C:\scratch\msh-fs-deps --only xxhash rapid
    cmake -S experiments/fixed-spatial -B C:\scratch\msh-fs-build -A x64 "-DMSH_DEPS_DIR=C:\scratch\msh-fs-deps"
    cmake --build C:\scratch\msh-fs-build --config Release --parallel
    ctest --test-dir C:\scratch\msh-fs-build -C Release --output-on-failure
    py -3 experiments/fixed-spatial/run.py --exe C:\scratch\msh-fs-build\Release\msh_fixed_spatial.exe --build-dir C:\scratch\msh-fs-build --out C:\scratch\msh-fs-owner-01 --profile full

Use a fresh output directory. Record actual power plan, clock settings, memory/cache topology and competing processes. No assumed cache residency or owner timings. Profiles: smoke uses 16^2 bridge fixtures and 128/512 model; hosted uses 64^2 and includes 512/2048 dense, 8192 sparse max 4096 chunks; full raises fixture side to 128. Run time depends on machine. Source-matched native CyberSand probe is separate. No physical engine run here.

## Evidence boundaries

run.py uses the frozen MSH-FIXTURE-BRIDGE-V1 build/verify commands, 5 supported kinds x 8 patterns, raw SHA and both FNV witnesses; generator/validation excluded from timed loops. Proposal40 is a separate synthetic fixture with own manifest. All fields are little endian, no padding hashed, no engine RNG change, no capture claim. Pure mixing: warm one traversal, five shuffled repetitions; exact width + inline vs checked callable, legacy and standard per-record FNV, low64 of portable and original 128-bit Murmur (contextual truncated output; actual cost 128-bit), pinned XXH3-64 and rapidhash-64. Native original only on little-endian, aligned typed slots, not sanitized. Other paths use bounded reads. No same-width equivalence of quality claimed; FNV continuous stream measured separately. Timing includes loop/checksum and slot layout. Scan-first-field, stable sort coordinate, canonical decode/re-encode and encoding-plus-mix rows separately measure synthetic operation boundaries, not native traversal. Record-layout bench uses preallocated contiguous buffer and synthetic coordinate sorting, not CyberSand ordering. No control subtraction. A real unordered_map hit/miss test preserves exact key equality, compares source-shaped engine hasher with fixed coordinate hash, reports bucket count/max load; not actual engine directory or workload frequencies.

Spatial: 0, .1, 1, 5, 25, 50, 100 percent of *modeled leaves*, floor rounded with minimum one nonzero. Contiguous row-major prefix vs seeded shuffle scattered; mutation cost includes private indexed set and generation update, selection/sorting of dirty indices outside timer. Dense initially 75% of cells present; sparse initially one record per allocated chunk. Repeated dirty edits accumulate across scenarios, so raw record counts matter; this is not a randomized matched-world crossover trial. Timings are incremental root alone (oracle-off research boundary) and full root immediately after it; every sample compares the two. Oracle-on cost is measured update + incremental + full, not a production skip claim. Parent/root/leaf bytes and counts measured, not phase-specific clocks. Full root traverses ordered maps; all leaf generations visited even when zero dirty. Dense may regress; root parent assembly O(number of chunks) even at zero dirty. Resident allocated empty leaves are explicitly modeled and hashed. Memory counts vector capacities and object sizes, excludes map allocator overhead, transient vectors, shared-pointer control block, process RSS and allocator call counts; therefore lower-bound capacity estimate, not total memory. No separate dirty journal, no actual worker threads. Simulated completion fences, stale ticket rejection and independent equality tests. Exact equality timing and forced-collision performance are not yet separately measured. Full randomized rollback and all-field coverage remain HOLD beyond bounded tests.

Quality: C++ KATs derived before execution by independent integer arithmetic, Python independent oracle verifies all raw paired outputs. Two predefined disjoint cohorts (42/43), each 4096 pairs for each of six lengths, first bit flip, 64 outputs, family m=768, alpha=.01 Hoeffding/Bonferroni. All raw pairs retained; report observed distinct-key pair collisions, low 8-bit histogram, Hamming histogram, per-bit counts and max deviation. Structured fixtures used for timing but independent detailed structured-key collision/bit-independence analysis remains NOT_RUN. Offset 0..15, deterministic high-byte input and selected-bit mutations, wrong length rejection, original/portable parity on fixtures. Not a full candidate quality verdict; external full SMHasher3, independent holdout outside these two fixed cohorts, coverage-guided fuzz and independent reviewer outstanding. No tuned candidate selection after seeing results.

Evidence directory includes exact source/tree, CMakeCache, executable SHA-256 and bytes, CPU/OS, raw CSV, JSON summaries, fixture manifests, hashes and stderr, including partial failures. Hosted workflow checks both OS, portable sanitizer and canonical line parity (newline normalization only). Timings are hosted illustrative evidence. Workflow artifacts are temporary, download before expiry. No threshold asserts performance. If a run fails, retain failure and correct on a new commit rather than relabel the evidence. Review and physical timing remain required before any promotion.

## Independent dispositions

A and B may be rejected independently. No claim of 1.2–2x over XXH3, improved FPS, complete physical identity, or measured engine lookup acceleration without actual evidence. Current mission prototype uses fixed candidate only for record research and conventional mixers in hierarchy. Spatial work reduction is not evidence for novel mixing quality.


## Second-pass additions

The actual constructible coordinate collision is retained in the compiled contract test: distinct signed 64-bit keys (0,0) and (1,3597898736150174833) produce numerical digest 9b1bb2a193629d82; independent exact equality rejects the hit. The latter lies outside the bounded spatial model, but inside the fixed-coordinate API. By design the two lane transformations are individually invertible for a full word and the final sum can be held fixed by inverting the other lane. Thus a successful bit-0 random screen is insufficient. Fixed64-v1 is a rejected research candidate for general-purpose advancement, not an algorithm to integrate. Keep all performance/quality negatives.

Added compiled structured digest dumps and independent oracle/deduplicated pair counts for all bridge cases, exact-equality hit/digest-miss/forced-match late-byte timing, and separate intrusive spatial phase runs (leaf canonical encoding, leaf mixing, parent node encoding+mixing, root/global encoding+mixing). Never use intrusive samples as the main crossover measurement. Phase clocks exclude parent child-list assembly and include timer overhead. No allocation count or true journal baseline; these remain NOT_RUN. See RESULTS-INITIAL.md for the first exact-application evidence and negative findings.

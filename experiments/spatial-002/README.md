# SPATIAL-002 — canonical packing and bounded incremental research

**Draft/HOLD.** Standalone laboratory only. No CyberSand changes, pilot authority, merge, release, licensing, new production ID, or identity substitution.

Start: CANDIDATE-SELECTION-001 application 171639b4056fca0ea5d766f0f21831bad32bb83e, tree 938dd5d16e07c076425d5e74af11a3657025166c, definitive docs a45920a5723ff002e6fc1977e14f3a4f71752d8e. The first-generation spatial code is consumed unchanged. Current branch targets the selection integration, not main.

## Algorithms and wire boundary

The spatial wire is exactly the predecessor [SCHEMA.md](../fixed-spatial/SCHEMA.md), ID **msh-spatial-murmur128-v1** for the supported model. Only seed-zero original Murmur x64-128 is used. No novel mixer and no Fixed64 revival. Experimental implementation labels msh-spatial-002-pack-journal-v1 and v2 are **implementation**, not new digest domains. Explicitly narrower model: square side 256..8192 in multiples of 256, symmetric aligned origin -side/2, 128-cell chunks, 32-cell leaves, at most 4096 chunk/65536 leaf slots; arbitrary 16-byte payload, explicit presence. All fields, coordinates, lengths, roles, child order, synthetic metadata and empty/absent distinction preserved. No padding, narrowing of signed coordinate bits or host-endian struct dumps. Other geometries and engine semantics unsupported. Physical-cell source-shaped bridge separately verifies exact 32-byte records, including signed values; v2 also replays the 16x16 fixtures into the bounded hierarchy, refusing out-of-range and duplicate coordinates, and compares independent predecessor roots. Bridge records are synthetic, including default-empty keys; not native capture and not a physical-v2 semantic serializer.

Fast writer uses reusable vector storage, typed little-endian writes, explicit payload copies, stable dense index of bounded chunk slots and ordered per-leaf records. Reference writer uses distinct byte-by-byte encoding, independent traversal from cache, reference mixer with separate loads/rotation/finalization, and predecessor full roots/leaf bytes. v2 independently replays random transactions into absolute-coordinate maps (independent record/allocated-chunk state) for comparison. All nodes compare exact bytes in the full oracle, not just hash. This is an independent implementation within this session, not an independent external review.

Journal: bounded deduplicated leaf/parent indices, validated operations before mutation, single mutex around commit/publication and immutable snapshots, owner-lifetime token + monotonic revision, stale and reordered work rejected. Cancel advances revision; replacement/rollback invalidates all and replaces owner token. Allocation failure poisons Session before any result escapes; no continued operation until replacement. Direct fault-injection regression intentionally misses invalidation and must be detected by oracle; exact equality rejects forced matching digest. Duplicate operations are ordered, not silently dropped. Full rebuild clears all dirty flags. The cache never supplies authoritative equality. No claim of parallel engine mutation or production journal coverage. Per-Session locking serializes writer commits; no lock-free claim. Ticket snapshots copy logical state; equality and full verification cost deliberately explicit.

## Reproduction

Linux/WSL (from repository root, fresh disposable dirs):
    git rev-parse HEAD HEAD^{tree}
    cmake -S experiments/spatial-002 -B /tmp/s2 -DCMAKE_BUILD_TYPE=Release
    cmake --build /tmp/s2 --parallel
    ctest --test-dir /tmp/s2 --output-on-failure
    python3 experiments/spatial-002/run.py run --exe /tmp/s2/msh_spatial_002 --build /tmp/s2 --out /tmp/s2-evidence --profile full

Windows x64 (VS 2022 C++20):
    cmake -S experiments/spatial-002 -B C:\scratch\s2 -A x64
    cmake --build C:\scratch\s2 --config Release --parallel
    ctest --test-dir C:\scratch\s2 -C Release --output-on-failure
    py -3 experiments/spatial-002/run.py run --exe C:\scratch\s2\Release\msh_spatial_002.exe --build C:\scratch\s2 --out C:\scratch\s2-evidence --profile full

Sanitizers:
    cmake -S experiments/spatial-002 -B /tmp/s2-san -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Debug -DMSH_S2_SANITIZE=ON
    cmake --build /tmp/s2-san --parallel
    ctest --test-dir /tmp/s2-san --output-on-failure
    /tmp/s2-san/msh_spatial_002 --bench smoke /tmp/s2-san-raw.csv /tmp/s2-san-policy.csv

Cross-OS:
    python3 experiments/spatial-002/run.py parity linux-evidence windows-evidence > transfer.json

No external dependency acquisition or shared build changes. Explicit unique workflow .github/workflows/msh-spatial-002.yml, exact PR head checkout, Linux/Windows, portable ASan+UBSan, cross-platform canonical/trace parity. On owner hardware record actual CPU, power, affinity, memory/cache topology, other load; never infer physical acceptance from hosted measurements. Keep ZIPs before expiry, never commit bulky generated results. Exe SHA is producer metadata; executable bytes not archived here.

## Experimental boundaries

TRACE-CONTRACT.json froze initial training/holdout design. TRACE-CONTRACT-v2.json freezes a separate new-seed replicated follow-up, preserving the negative initial adaptive result. Initial hosted repetitions n=1 per scenario, full n=3. Training 512 only, scattered/clustered, two distinct cohorts; holdout all three shapes, 512/2048 and bounded 8192 sparse/empty. Initial state allocated-empty, one record/chunk, or 768/1024 per leaf. Fresh identical base and exact trace for each arm, no accumulating state; trace selection and generation outside timed scope, mutation application/validation, locking, deduplicated invalidation, actual allocation, serialization, mixing, parent/root and equality where applicable inside. Timing includes operation/fence commit but excludes base clone, initial generation, memory accounting, raw output and process RSS queries. Scratch and journal capacities pre-reserved for warm trials; standard vector copy may trim entry capacity and is not real long-lived allocator behavior. Cold full hash is cold recomputation over already populated model, not world construction. Restore measures replacement clone, invalidation and rebuild. Profiled trials separate: mutation/validation/journal, selection, leaf encoding/mix, parent and global clocks, no subtracting intrusive timings. Stable order avoids sorting during hashing; trace sort is outside timing. Root still scans the bounded chunk index. All raw rows retained including dense regressions.

Arms:
- old: reference byte serialization, same Murmur, full traversal, no caching requirement.
- full: packed canonical encoding, full cache refresh.
- inc: journal-only leaf/ancestor recompute plus ordered root.
- adaptive: training-selected threshold based on max(leaf ratio, .2*parent ratio), never retuned using holdout.
- oracle_on: incremental plus independent reference full and exact canonical bytes at each node, including second mixer; not a production performance benefit or skip claim.
- bounded (v2 only): separate adaptive variant forces full at actual leaf ratio >=1, deterministic conservative guard, not fitted retrospectively. No guarantee at lesser densities.

Full benchmark has 3 paired trials per holdout scenario, raw min/median/max and cross-OS policy transfer replay. Transfer replay selects existing measured full/inc rows using the other host policy; does not time an opposite-host adaptive executable separately. If thresholds are the same, local adaptive timing is already same decision. Training loss targets relative latency, not worst-case regression; initial train selected never-full (1.01) and did not prove useful crossover. No hard timing gate, preserve negative. Full remains explicit supported fallback. 8192 dense intentionally NOT_RUN to bound memory. Memory: retained capacity incl chunk slots, record vector capacities, journal, scratch and root digest vector, no allocator rounding or transient reference vectors; peak RSS/Windows peak working set is process cumulative high-water including setup, copies and all earlier arms, not attributable to one trial. Allocation counts, per-arm isolated RSS, long-lived cache residency, TSan/coverage-guided fuzz and broader ISA/endian NOT_RUN.

## Engine boundary

See [SHADOW-CONTRACT.md](SHADOW-CONTRACT.md). This cannot establish actual CyberSand journal coverage, complete physical identity, engine throughput, guard replacement or owner acceptance. The hot owner scenes are Wave (physical-v6); the initial proposed v2 subset excludes Wave. No engine change under this mission. Keep original SHA, full physical guard and every admission/publication/evidence check. Owner native source/runtime capture, independent external review and separate explicit authorization remain HOLD.

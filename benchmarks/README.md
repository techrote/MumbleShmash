# MSH-001 competitive performance laboratory (Draft/HOLD)

Standalone C++20 build. No changes to root CMake, upstream reference, quality lane or CyberSand. See REGISTRY.md for version, semantics, licensing and omissions. No MumbleShmash performance claim. No hosted timing acceptance thresholds.

## Reproduce offline

Linux (GCC/Clang):
    cmake -S benchmarks -B bench-build -DCMAKE_BUILD_TYPE=Release
    cmake --build bench-build --parallel
    ctest --test-dir bench-build --output-on-failure
    python3 benchmarks/run.py --exe bench-build/msh_bench --build-dir bench-build --output evidence-linux-quick --profile quick

Windows PowerShell (Visual Studio x64 Native Tools prompt or CMake with MSVC generator):
    cmake -S benchmarks -B bench-build -A x64
    cmake --build bench-build --config Release --parallel
    ctest --test-dir bench-build -C Release --output-on-failure
    py -3 benchmarks/run.py --exe bench-build/Release/msh_bench.exe --build-dir bench-build --output evidence-win-quick --profile quick

For Ryzen 5 2600 and Xeon E5-2686 v4, use the same portable baseline commands. Repeat with --profile full and a fresh evidence directory named for each actual machine. On Windows use a consistent power plan, idle background jobs and repeat after cool-down; on Linux record governor and optionally externally pin to an identified physical core (taskset -c CORE, replacing CORE with a verified CPU). Do not set -march=native for a cross-machine build; if testing native optimisation separately, retain its exact compiler flags and separate run identity, and do not run that binary on a different CPU. CPUID flags are raw feature bits, not OS AVX/XCR0 or executed instruction claims. CRC dispatch uses only SSE4.2, which needs no AVX OS state. Non-x86 feature detection is not implemented; portable adapters remain available.

## Explicit opt-in dependencies

    python3 benchmarks/deps.py --dir /absolute/path/msh-deps
    cmake -S benchmarks -B bench-competitive -DCMAKE_BUILD_TYPE=Release -DMSH_DEPS_DIR=/absolute/path/msh-deps
    cmake --build bench-competitive --parallel
    python3 benchmarks/run.py --exe bench-competitive/msh_bench --build-dir bench-competitive --output evidence-competitive --profile full

On Windows use py -3, an absolute Windows path, -A x64 and the Release executable as above. Use --only to obtain a subset; --verify-only never fetches. Missing directories are optional, dirty or wrong pins are fatal. For optional OpenSSL, build the exact pinned source in REGISTRY.md separately with upstream instructions and record Configure arguments, installed library SHA-256, library path and version. Use -DMSH_OPENSSL=ON -DOPENSSL_ROOT_DIR=...; this adds generic SHA-256, never a verified-accelerated label. The optional direct SHA-NI baseline uses the pinned SHA-Intrinsics compression routine, separately compiled and selected only with SHA+SSSE3+SSE4.1 CPUID bits. No alternate path exists within that routine; every digest invokes at least one padded block. Known answers and portable parity precede timing. Linux evidence requires exact executable/object disassembly containing SHA256RNDS2, SHA256MSG1 and SHA256MSG2, recorded as sha-ni-disassembly.txt plus metadata. Windows records the same witness when a compatible object disassembler is available; otherwise do not claim a verified instruction witness there. This proves the direct instruction implementation, not OpenSSL dispatch. Hold unsupported systems rather than infer from CPUID, masked benchmark timing, or library branding. A no-asm build of that same library can be compared separately only when its build provenance is retained.

## Measurement design and constraints

- --inventory lists every ID, width, seed, dispatch and availability reason. --check tests available algorithms against fixed vectors and safe offset/tail parity. --smoke, --quick and --full emit CSV to stdout; run.py saves inventory, known answers, raw CSV, stderr, metadata (UTC, binary hash, Git identity, OS, CPU, memory, inherited affinity, configuration/compiler flags), and regenerated summary. Output directories must be new. Use python benchmarks/summarize.py evidence/raw.csv evidence/summary.csv to regenerate. Use python benchmarks/report.py evidence to validate trial coverage and print a small selected-length report from the summary, with full raw data retained.
- Fixed lengths include all requested sizes and selected tails around 4, 8, 16, 32, 64, 128, 256, 512, 4096. Inputs are deterministic SplitMix64 bytes, generated once before timing. Padded, 64-byte-aligned base; offsets 1,7,15,16 separately tested. Reference only little-endian and 16-byte-aligned; original aliasing and object-lifetime limitations retained, compiled separately with -fno-strict-aliasing where supported. Legacy tests are not a new-code sanitizer qualification.
- Dependent latency: previous digest selects the next key slot; independent keys: sequential cyclic slots and four independent witness accumulators. Function-pointer calls, digest materialization/folding, loop/address arithmetic and timer boundaries are included. The no-hash pointer control is reported independently, not subtracted or interpreted as a same-width hash. Empty keys (and any digest-index cycle) can degenerate to a single key; latency is this dependency-chain pattern, not a universal isolated instruction latency.
- Fixed working set: up to 16 KiB of padded slots, actual extent declared per row. Bulk-small: 16 KiB; bulk-large: 256 KiB smoke, 8 MiB quick, 128 MiB full. 4096-byte records, sequential passes with at least one full traversal. These are working-set labels, **not proven cache/DRAM residency**; compare against actual cache size/topology, memory limits and hardware counters. Full may exceed LLC on owner systems but measure before claiming DRAM-bound behavior.
- Warm each case immediately before timed pass, record warm-call count; repeat 3/5/7 trials (smoke/quick/full) and deterministic shuffled order. Digest witness emitted for each trial, including warm-up; adapters separate TU, LTO disabled by default. Timer uses steady_clock, no fabricated cycles. Report ns/hash, bytes/s (decimal GB/s = divide by 1e9), median, median absolute deviation and min/max. Missing/unsupported rows have blank elapsed and summary metrics; zero-byte hashes have no throughput rate.
- Hash-specific setup (e.g. BLAKE3 init/finalize, SHA one-shot allocation) is included. Input allocation/generation, CSV, aggregation and process setup are outside timing. No affinity tuning, calibration to a target duration, hardware counters or multithread scaling yet. Hosted smoke timings are functional evidence only. Do not compare short-key measurements across unequal widths as equivalent quality or extrapolate to engine performance.

## Handover

#2 ([Draft PR #9](https://github.com/techrote/MumbleShmash/pull/9)) may consume registry IDs, digest width/order, seed-zero adapters, KATs and availability semantics; statistical quality results stay in its own lane. #6 ([Draft PR #10](https://github.com/techrote/MumbleShmash/pull/10)) may provide pinned binary fixtures with manifest: case ID, exact source revision and path, record width/encoding, length/count, SHA-256 integrity, data classification, and observed engine frequency/bytes. New corpus ingestion is not implemented; add a separate fixture adapter after contract review. The independently verified engine FNV byte-stream baseline uses the actual non-standard offset basis and multiplier; it does not reproduce full state/content serialization, sorting, traversal or application semantics. The #6 workload contract and actual fixtures remain separate. Candidate experiments must add new explicit IDs and matched-width evidence, never replace existing digest contracts.

## Second-pass audit and open gates

KAT arithmetic witness in vectors.py. Review: clock monotonic, input generation outside timing, result folding all output bytes, no global ISA flags set by this build, SSE4.2 guarded at registry selection and no unsupported legacy offsets. Limitations: fold is XOR/weighted sum (not a collision test); latency index can cycle; library instruction path unverified; physical measurements and true residency verification absent. Portable SHA is a general educational implementation, not an optimized portable libcrypto comparator. Direct SHA-NI is a separate externally pinned benchmark-only wrapper, not an OpenSSL performance claim; its CPUID gate and mandatory padding block ensure a supported actual call path. External pinned acquisition and CI are subject to actual run results. Independent statistical quality/engine corpus and physical owner runs remain external gates. See Actions artifacts for exact source smoke, raw evidence and any failures. Do not promote or merge until assessed.

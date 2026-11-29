# Independent qualification — MSH-002 / QUALIFICATION-001

**Status: Draft/HOLD.** This is a qualification infrastructure lane, not promotion of any candidate. Existing root builds remain unchanged and offline. Original MurmurHash3 Git blobs remain byte-identical. New project code has no selected license.

## Read in order

- [Protocol and candidate admission](PROTOCOL.md) — pre-registered screen and decision rules; thresholds are proposals subject to review, not retrospective tuning.
- [Corpus contract](CORPUS.md) — synthetic binary+JSON interface for #1 and #6; not CyberSand's schema.
- [External SMHasher3 setup and adapter](SMHASHER3.md) — pinned opt-in executable, build and campaign instructions.
- [Archived baseline findings](evidence/UPSTREAM.md) — immutable upstream raw reports, failures and provenance.
- [Audit and remaining gates](AUDIT.md) — second-pass self-review; no independent reviewer approval.
- [Candidate registration template](candidate-template.json).

## Reproduce structured baseline (from repository root)

Requires Python 3.10+ standard library, CMake 3.20+, C++20 compiler; no network required. Use fresh output directories. In Bash:

```sh
python qualification/test_corpus.py
cmake -S qualification -B qbuild -DCMAKE_BUILD_TYPE=Release
cmake --build qbuild --config Release --parallel
python qualification/corpus.py qcorpus
python qualification/evaluate.py --portable qbuild/msh_qual_portable --original qbuild/msh_qual_original --source "$(git rev-parse HEAD)" --corpus qcorpus --out qevidence
python qualification/summarize.py qevidence/report.json
```

Native Windows PowerShell with Visual Studio C++:

```powershell
python qualification/test_corpus.py
cmake -S qualification -B qbuild
cmake --build qbuild --config Release --parallel
python qualification/corpus.py qcorpus
python qualification/evaluate.py --portable qbuild/Release/msh_qual_portable.exe --original qbuild/Release/msh_qual_original.exe --source (git rev-parse HEAD) --corpus qcorpus --out qevidence
python qualification/summarize.py qevidence/report.json
```

The native reference intentionally runs **only on little-endian** aligned typed storage. It is a historical differential oracle, not a sanitizer-clean guarantee. On other systems omit the native executable and explicitly mark its parity unavailable. Portable adaptation emits little-endian digest bytes, not a new candidate or alternate digest ID. It supports original Murmur variants on input lengths 0..1 MiB and 32-bit seeds via this harness. FNV-1a64-unseeded uses the standard offset, not CyberSand's possibly different basis or SMHasher3's seeded FNV adapter.

Portable-only sanitizer (Linux clang or GCC):

```sh
CXX=clang++ cmake -S qualification -B qsan -DCMAKE_BUILD_TYPE=Release -DMSH_QUAL_ORIGINAL=OFF -DMSH_QUAL_SANITIZE=ON
cmake --build qsan --config Release --parallel
ASAN_OPTIONS=halt_on_error=1:detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1 python qualification/evaluate.py --portable qsan/msh_qual_portable --source "$(git rev-parse HEAD)" --corpus qcorpus --out qsanevidence
```

CI: `Quality - structured reference and portable safety` runs GCC, MSVC and clang ASan+UBSan separately and compares canonical raw output SHA-256 across builds. `Quality - external SMHasher3 smoke` separately acquires and builds a pinned external suite on Linux. A green smoke or structured CI is execution evidence, not candidate quality qualification. See [Actions](https://github.com/techrote/MumbleShmash/actions). Evidence artifacts have 30-day retention; download before expiry. Keep raw results and failed attempts; for durable campaigns archive reports and provenance with content hashes, not large generated corpora in Git.

## Evidence and integration

`qevidence/report.json` includes exact source revision supplied by caller, executable digests, platform, corpus and manifest SHA-256, KAT/differential coverage, per-seed and per-family collision counts, bucket distributions, structured Hamming histograms, seed differentials, bounded avalanche inference and raw digest stream SHA-256. `digests.jsonl` has algorithm, seed, record id and canonical digest hex. Compiler/configuration is recorded in CI CMakeCache and job logs; local users must retain CMakeCache, compiler version and exact commands. Source identity alone is not binary provenance; retain both. If a correctness assertion or infrastructure exception occurs, retain partial raw file and stderr, do not synthesize a complete report.

#1 may consume the synthetic corpus directly once pinned to this lane's reviewed revision; no dependency on its branch. #6 owns actual format binding and frequencies. #3–5 must supply candidate registrations and a separate adapter, KATs, safety and parity campaigns; no algorithm is admitted here.

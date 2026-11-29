# CANDIDATE-SELECTION-001 handover — 2026-11-29

**Disposition: integrated application qualification PASS, Draft/HOLD. Research directions only; NO WINNER. No authority to merge to main, release, select a license, allocate production IDs, change CyberSand or replace equality/digest authority.**

## 1. Frozen identity and ancestry

- Application: `171639b4056fca0ea5d766f0f21831bad32bb83e`
- Tree: `938dd5d16e07c076425d5e74af11a3657025166c`
- Branch: `integration/msh-candidate-selection-001`
- Draft PR: https://github.com/techrote/MumbleShmash/pull/15 (target `integration/msh-foundations-001`, not main)
- Main observed: 0355bea90ecff1076866237a5fe04b8b9dfa0e64.
- Frozen foundation: d5d585e963daf32229b9daff4a6e30fe18b9f994, tree b5ff5f8747e88758963c7848255c30d734047d10; read docs at d7dec419b6a821dd11d4e257a5dbfa2361ec17d4.

Application is a four-parent merge object created from the documentation tree plus exact disjoint candidate subtrees. Parents in order:

| Parent | Exact head | Original tree |
|---|---|---|
| #11 documentation | d7dec419b6a821dd11d4e257a5dbfa2361ec17d4 | d5166c5ae0b8c0ab84044ff21a3dc2bf6a45d580 |
| #12 Wide | b07bc1fb0b721a76efedfe77f3b628650de3db37 | 643e1d554ac2716dfd15c80c0f827bb47a44afd0 |
| #13 Classic | fa0684d30d6a9b451a0f4c7e66ef243418e7e0b6 | a245fec9fba19123a20b8ad19e9fcd7a86006cd7 |
| #14 Fixed | 4de056b11ea29be2ea23845d08a8bd6474deb810 | 1c7e4ffb33818c349a6a0edbb72c6aeefe565e4d |

All matched mandate heads; all comparisons from parent to application have behind_by=0, all candidate merge bases against #11 were frozen foundation. No external review submissions on #11–14. No changed-path overlap. Exact subtree identities Wide a952618e2a24157b1185a4ca62ca1b5a57bf77d4; Classic c1d6d1fbf0c510504849d5222069ab498c6ef12d; Fixed f6491b79ba798821d9b4db69f9d90b14fa86c5ee. Original Murmur blobs aa7982d3eef2d891098d46afb191be87f31a5a29 and e1c6d34976c6a6bed2040fa10375d8603a916a12 unchanged. Original branches untouched, no algorithm changes. Subsequent documentation-only commits skip redundant CI; qualify application, not documentation head.

## 2. Re-reduction and dispositions

All 12 final candidate ZIPs and 35 selected foundation and historical ZIPs (initial failures and all named prior research runs) downloaded, independently SHA-256 rehashed and matched live metadata. Verified Wide raw file hashes (7 each pinned Linux/Windows), Fixed initial/final internal lists (163/254 files per OS, normalized Windows path separators without changing bytes), Classic external 12 log hashes. Final source/tree metadata matches actual Git objects. Executable identities recorded by producers; executable bytes not in sampled ZIPs, independent binary-byte rehash NOT_RUN. Fixtures synthetic, not actual stream capture.

Matched within-lane median comparison (Linux / Windows; separate hosts; decimal GB/s unless noted). Wide 3 trials seed 0, 8 MiB labelled working set, eight independent 4 KiB keys; Classic five interleaved trials, 4 KiB bulk-large, 8 MiB working set. No cross-lane throughput division, matched physical hosts or verified residency.

| Width | Domain/operation | Implementation/control | Linux | Windows | Disposition |
|---|---|---|---:|---:|---|
| 32 | Wide independent batch=8 | Original Murmur32 | 2.992 | 3.179 | historical control |
| 32 | same | portable serial | 2.960 | 2.957 | implementation research |
| 32 | same | interleaved | 5.575 | 4.276 | implementation research |
| 32 | same | staged AVX2 | 12.232 | 2.188 | HOLD, MSVC regression |
| 32 | same | direct-load AVX2 | 12.185 | 12.044 | implementation research |
| 32 | Wide single 8 MiB buffer | original/direct | 2.952/2.955 | 3.211/2.944 | no single-buffer gain |
| 32 | Wide dependent 16 B ns/key | original/direct | 17.858/18.360 | 18.213/18.475 | no latency gain |
| 128 | Classic bulk-large | original x64-128 | 6.869 | 6.598 | control |
| 128 | same | portable parent | 5.575 | 6.953 | control |
| 128 | same | Independent128 | 7.126 | 8.321 | rejected current version |
| 128 | same | XXH3-128 | 27.623 | 17.099 | modern control |
| 32 | Classic bulk-large | original x86-32 | 3.043 | 3.163 | control |
| 32 | same | portable parent | 3.005 | 2.915 | control |
| 32 | same | Stripe32 | 4.618 | 3.454 | rejected current version |
| 64 | Classic bulk-large | Single64 | 5.553 | 5.732 | exploratory control |
| 64 | same | Lite XOR64 | 15.432 | 11.447 | rejected current version |
| 64 | same | XXH3-64 | 30.420 | 17.246 | modern control |
| 64 | same | rapidhash-64 | 19.592 | 18.256 | modern control |

Wide direct 4.07x/3.79x vs original within same trials; unchanged digest. Source review: direct memcpy 4-byte loads into eight states on x86, same rounds/tail/length/finalization, guarded CPUID+XSAVE/OSXSAVE/AVX/XCR0+leaf7, partial groups scalar, explicit masked/no-ISA path. Valid nonnull sentinel for empty input. No global AVX2. Automatic staged path unchanged. Prefer explicit direct variant for later matched owner evaluation, no automatic or production dispatch change. Low64 multiply/AESENC/PCLMUL are operation controls not digest claims. 32-bit collision budget unsuitable for authoritative state ID.

Classic bounded SMHasher3 pinned 45f870d737f54254656d8968125aa1aa796c14c1, tree 46465fa5d7a187296b79b218a451184e4d7ebb60, binary metadata a9cbb69bd843a14da6f0a1e8cbec73282224cac8f8d383414796348c082414c1, seed 0/randseed 20261129. Sanity/Zeroes/Cyclic: Independent128 PASS/FAIL/PASS; Stripe32 FAIL/FAIL/FAIL; Single64 PASS/PASS/PASS; Lite PASS/PASS/FAIL. Independent128 independent recurrence lanes with one fixed permit conditional effective width <=64; Zeroes failure. Stripe32 seed bit 17 witness and external failures. Lite XOR cancels repeated words and ignores permutations; structured screen 302784 colliding pairs across 27 strata and external Cyclic failure. Reject current versions; retain witnesses and IDs. Single64 chosen collisions from invertible recurrences do not alone establish general statistical failure. Bounded pass not universal quality, slower than same-width controls. Precomputed Lite hit tests exclude hash cost/cache lifecycle, not application evidence.

Fixed64 all six domain IDs: reject current versions for general promotion. Coordinate pair (0,0) and (1,3597898736150174833) produces 9b1bb2a193629d82; exact equality rejects. Second key signed i64 domain, outside modeled spatial bounds. Chosen collision alone not universal statistical failure; performance failed target and rapidhash faster across tested cases per predecessor evidence. Retain raw fixed/stage/equality witnesses and exact regression.

Spatial **architectural research**, existing mixers, no novel mixing claim. Re-reduced 2048-square dense synthetic, 32-square leaves, scattered 1% dirty, XXH3-128, three paired trials (ms):
| OS/run | Full | Mutation + incremental, oracle-off | Mutation + incremental + full, oracle-on |
|---|---:|---:|---:|
| Linux initial | 29.318738 | 0.328667 | 29.651531 |
| Windows initial | 66.444200 | 0.643700 | 67.085800 |
| Linux final | 52.227541 | 0.447062 | 52.697809 |
| Windows final | 146.464800 | 1.587300 | 148.059600 |

Initial Windows predecessor reports ~0.647 ms (sum separate phase medians); paired-row median 0.6437. Initial Linux EPYC 9V45, Windows EPYC 9V74; final Linux Xeon Platinum 8573C, Windows EPYC 7763: no matched temporal regression claim. Intrusive phase run final full leaf encoding/mix Linux 51.581/2.625 ms, Windows 142.225/4.388 ms. Not comparable with unprofiled totals. Dense changes may regress; oracle-on negates saving. Ordered coordinate/role/version/count/length, absent/empty and generation fences valuable. Shared serializer/mixer oracle limitation, independent canonical implementation/synchronization/RSS/engine state coverage HOLD.

## 3. Exact application gates

All eight workflows on `171639b4056fca0ea5d766f0f21831bad32bb83e`, **32/32 jobs successful**, reference checkout explicitly pinned to PR head. Job success proves execution, not candidate promotion or absence of external statistical failures. No retry needed.

| Gate | Run | Result |
|---|---|---|
| Reference smoke | https://github.com/techrote/MumbleShmash/actions/runs/46323099160 | PASS 3/3 |
| Benchmark smoke | https://github.com/techrote/MumbleShmash/actions/runs/46323099094 | PASS 5/5 |
| Structured/sanitizer/parity | https://github.com/techrote/MumbleShmash/actions/runs/46323099120 | PASS 4/4 |
| External foundation smoke | https://github.com/techrote/MumbleShmash/actions/runs/46323099130 | PASS 1/1 |
| Fixture/probe/portfolio | https://github.com/techrote/MumbleShmash/actions/runs/46323099061 | PASS 3/3 |
| Wide | https://github.com/techrote/MumbleShmash/actions/runs/46323099064 | PASS 5/5 |
| Classic | https://github.com/techrote/MumbleShmash/actions/runs/46323099106 | PASS 7/7 |
| Fixed/Spatial | https://github.com/techrote/MumbleShmash/actions/runs/46323099127 | PASS 4/4 |

Manifest path triggers foundation workflows; reference push ignored for integration branch, exact PR head still tested; omitted redundant pinned quick benchmark, Classic and Fixed/Spatial smoke integration-only; Wide quick (only bounded timed profile), equivalence, no-ISA, sanitizer/parity. Classic bounded external retained, no full hosted campaign. Benchmark overlay copies exact foundation blobs, records current head/tree separately. Portfolio verifies 17 registered IDs, ancestry and immutable lane subtree hashes. Foundation native pinned probe compile pass, not runtime. Existing root offline build/registry/benchmark IDs untouched.

## 4. Evidence custody

[Artifact index](CANDIDATE-SELECTION-001-ARTIFACTS.json) records all 47 downloaded original ZIPs. Includes failed XXH3 KAT run 46279780032 (Linux/Windows stderr actual 1838525eaacf79c77f3e1b07adc1e9b5 vs erroneous 1838525eaacf79c77f3e1bd01a1c9eb5), Wide early runs, Classic initial external failures, Fixed initial run. Failure evidence retained. 2026-12-29 expiry particularly urgent for foundation/Classic quality/sanitizer/external evidence. Other early archives generally expire 2027-02-27. No expired/inaccessible predecessor ZIP among these 47.

External owner-downloadable archive: MumbleShmash-CANDIDATE-SELECTION-001-predecessor-evidence.zip, 73,231,811 bytes, SHA256 20573faf42da777f7ef1edfb3c88206aea8863fa1c0f9bbe08b7fb5637dab0d9. Save durable owner copy; chat sandbox is not archival storage. Authenticated original ZIP retrieval before expiry:
```sh
gh api repos/techrote/MumbleShmash/actions/artifacts/15332215950/zip > github-actions-artifact-15332215950.zip
sha256sum github-actions-artifact-15332215950.zip
```
Use IDs in JSON; expected SHA-256 is original ZIP bytes, not extracted/re-zipped. PowerShell Get-FileHash -Algorithm SHA256. Verify raw file hashes against internal metadata. Binary hashes producer records only if executable absent. [Integrated artifact index](CANDIDATE-SELECTION-001-INTEGRATED-ARTIFACTS.json) lists 22 exact-application ZIPs from live GitHub metadata; all 22 original ZIPs downloaded and independently SHA-256 matched. Exact application external Classic artifact 15334353062 confirms the same 12 PASS/FAIL results as predecessor (all 12 raw log hashes independently matched; campaign source/tree match application). The integrated owner-downloadable archive is MumbleShmash-CANDIDATE-SELECTION-001-integrated-evidence.zip, 38,621,716 bytes, SHA256 510df9b54c60e06d165661593ada71813ee98b7bebd5b666ddf6764eba35acda. Save a durable owner copy. Together both bundles preserve 69 original ZIPs. No large Git archives or release assets.

## 5. Next wave and reproduction

```sh
git fetch origin integration/msh-candidate-selection-001
git switch --detach 171639b4056fca0ea5d766f0f21831bad32bb83e
git rev-parse HEAD^{tree}
python experiments/check_candidate_portfolio.py
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Use fresh dirs and existing lane README commands. Exact profile selection in eight workflows executable reference. Offline baseline plus qualification and pinned opt-in commands in FOUNDATIONS-001-HANDOVER.md remain valid (use current HEAD for source fields); Wide run.py --tests-only or --profile quick; Classic isolated overlay --out cl-overlay then smoke/quick profile, quality.py and review.py, external.py bounded; Fixed run.py --profile smoke or owner full. Fixture bridge validates source contract, never relabel synthetic fixtures. No compulsory network acquisition in root CMake.

New reserved roots [evolution-128](../experiments/evolution-128/README.md) and [spatial-002](../experiments/spatial-002/README.md); start separately from frozen application. New IDs, unique lane workflow, preregistered qualification; no concurrent shared registry edits or production dispatch. Wide direct explicit evaluation candidate; next-wave true 128-bit evolution and architecture independent. Owner evaluator optional immutable head, separate evidence dir, actual CPU/ISA probes. Prior Ryzen 5 2600/Broadwell references proposed hosts, not availability; owner reports Ryzen 5 5600X elsewhere, not measured here. Capture actual OS/CPU/feature mask/affinity/power plan/cache/DRAM; avoid extrapolation.

## 6. Adversarial second pass and HOLDs

Same-session second pass checked actual parent/subtree/blob identities, manifest coverage, guard/domain contracts, false equivalence of batch vs single buffer, rejection vs statistical failure, independent-lane collapse, ordered hierarchy and shared-serializer limitation, raw reduction/phase attribution, exact-head run metadata, archived hashes and failure stderr. Not an independent external review. Corrections: paired median difference above and binary byte evidence limitation. Original Wide README historic ID list omits direct ID; authoritative lane registration and portfolio include it, no predecessor edit.

NOT_RUN/HOLD: full/extended multi-seed SMHasher3; independent reviewer; physical owner timing/ISA/counters/residency, true matched hosts, coverage-guided fuzz, broader ISA/endian; independent wire-format oracle, real mutation coverage/synchronization/allocation/RSS, real engine capture and native probe runtime, end-to-end CyberSand benefit, executable byte rehash where not archived; license/release/production admission. Retain original guard unconditionally in later authorized shadow pilot. No engine mutation, authoritative equality/persisted/provenance identity substitution or replacement of #800 work. All decisions independently rejectable.

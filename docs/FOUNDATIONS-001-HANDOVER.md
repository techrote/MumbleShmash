# FOUNDATIONS-001 handover

Status: **qualified research-infrastructure baseline, Draft/HOLD**. This handover does not promote any MumbleShmash algorithm, authorize a CyberSand change, select a license, authorize a release, or authorize a merge to `main`.

## Frozen application

The qualified application is the code/evidence head below. Documentation commits added after qualification are not part of this application identity.

- Application SHA: `d5d585e963daf32229b9daff4a6e30fe18b9f994`
- Application tree: `b5ff5f8747e88758963c7848255c30d734047d10`
- Base main: `0355bea90ecff1076866237a5fe04b8b9dfa0e64`
- Integration branch: `integration/msh-foundations-001`
- Draft/HOLD PR: https://github.com/techrote/MumbleShmash/pull/11
- Initial handover documentation commit: `9972d5940112d82e080a5d47b3bed655ebaac205` — documentation-only, later than and excluded from the qualified application identity.

Exact predecessor heads retained as merge parents:

| Lane | PR | Exact head | Integration merge commit |
|---|---|---|---|
| Competitive benchmark laboratory | #8 | `a41be92d223ec53c2cf3c3c76218cdde4621096b` | `0c082f8aa5b7bfba80162ad263025515906f08ef` |
| Structured/statistical qualification | #9 | `db5707df30c0d83e60e8579e03499cc26a040eca` | `562d5db3839bba6c08e39bf97b63e8e3c117ead9` |
| CyberSand archaeology/workloads | #10 | `536748965a76aee59f336ea6db74730a7e9f64d6` | `b640cc113e4311841d3c47665ca92be0e87cde98` |

Comparison from every predecessor head to the frozen application reports `behind_by=0`. The predecessor branches remain untouched and open.

The original MurmurHash3 lineage remains unchanged: upstream commit `07bb4de10a63e8cc2e1724865454eba635742383`, `MurmurHash3.h` blob `e1c6d34976c6a6bed2040fa10375d8603a916a12`, `MurmurHash3.cpp` blob `aa7982d3eef2d891098d46afb191be87f31a5a29`.

## Exact-head qualification

All workflows below ran against application SHA `d5d585e963daf32229b9daff4a6e30fe18b9f994`.

| Gate | Run | Result |
|---|---|---|
| Root reference smoke — Linux, Windows, macOS | https://github.com/techrote/MumbleShmash/actions/runs/46300464502 | PASS, 3/3 jobs |
| Competitive benchmark smoke — offline Linux/Windows/macOS + pinned Linux/Windows | https://github.com/techrote/MumbleShmash/actions/runs/46300464488 | PASS, 5/5 jobs |
| Structured quality — GCC, MSVC, clang ASan+UBSan + canonical parity | https://github.com/techrote/MumbleShmash/actions/runs/46300464484 | PASS, 4/4 jobs |
| External pinned SMHasher3 smoke | https://github.com/techrote/MumbleShmash/actions/runs/46300464490 | PASS |
| Foundations integration smoke — fixture contract + pinned CyberSand probe compile | https://github.com/techrote/MumbleShmash/actions/runs/46300464568 | PASS, 2/2 jobs |

The integrated benchmark evidence again contains 14,850 raw rows: 4,050 Linux pinned smoke + 6,750 Linux pinned quick + 4,050 Windows pinned smoke. Linux direct SHA-NI evidence retained the required SHA256RNDS2/SHA256MSG1/SHA256MSG2 disassembly witness; Windows pinned evidence also reports the verified direct path. Hosted timings remain functional/illustrative and are not owner performance qualification.

Integrated benchmark artifacts:

| Artifact | ID | GitHub ZIP SHA-256 | Expiry |
|---|---:|---|---|
| Ubuntu pinned | 15325098944 | `d26999d066f1891e0ce2cea7cc6d14adfab3bb21ff66e06708992c271c2039f8` | 2027-02-27 |
| Windows pinned | 15326290320 | `2be7c7db6e60cf2c31fc2c7874f05ff853ba608dc69961bb94375828be0419d1` | 2027-02-27 |
| Ubuntu offline | 15326255138 | `2df5ffd465dcc2780629f2cfe77a256fe9d0c53690f001006eed5308d5f179c1` | 2027-02-27 |
| Windows offline | 15325569233 | `e956dd4e768b650e9a9019da3f04a566417ee015f4fb81950cab188c764c3f78` | 2027-02-27 |
| macOS offline | 15325184728 | `a3783a1e75a99a430cc00d383956da96edf4f418ee6bed679c41b7a612dcc52f` | 2027-02-27 |

Integrated quality/foundation artifacts:

| Artifact | ID | GitHub ZIP SHA-256 | Expiry |
|---|---:|---|---|
| Quality Linux GCC | 15325592413 | `b7e01d77dec5c4f5d7004d20ff8ddfcfd958bee848c6af8a1604422ff853bdbe` | 2026-12-29 |
| Quality Windows MSVC | 15325557740 | `d2f977372f6904f8d19d0e0cb165ee21b4de703dc2a96c2d80dc16d0dbd34ac0` | 2026-12-29 |
| Quality clang sanitized | 15325494113 | `885b1d11cc72d5e6ef7433a8d027286e0836228ce9a9ac48930784ded4093c39` | 2026-12-29 |
| SMHasher3 smoke | 15325414562 | `c3306451e737b8329be831746feffe76e1ba5f8a739c5212e67fc50faa360642` | 2026-12-29 |
| Foundations fixture bridge | 15325713216 | `32f29ccd79403cfbbde6ecf3f57351d8e880cb14ef3c9be095e775b696522a02` | 2026-12-29 |

The Ubuntu pinned benchmark, Windows pinned benchmark, Linux quality, SMHasher3 and foundations fixture ZIPs were downloaded during consolidation and their bytes independently hashed to the GitHub-recorded digests before inspection. The fixture archive contains four cases and a `MSH-FIXTURE-BRIDGE-V1` manifest pinned to CyberSand `2e8d81dd9510657e537e52a6e9e493e9576bf89c`, labelled `synthetic-source-shaped` and `real_stream_capture=false`.

The retained benchmark negative result remains part of the evidence record: run https://github.com/techrote/MumbleShmash/actions/runs/46279780032 failed the pinned XXH3-128 hello KAT because of a hand-transcribed high-word encoding. The test literal was corrected only after an independent exact-version XXH3 oracle and mechanical little-endian packing established the expected words. The failed evidence was not deleted or relabelled.

**Retention:** benchmark artifacts currently expire 27 February 2027; integrated quality, SMHasher3 and fixture artifacts currently expire 29 December 2026. Owner archival should download the named ZIPs before those dates and verify the SHA-256 values above. Do not commit the large generated archives to Git merely to avoid expiry.

## Review disposition and stable interfaces

Review performed in this consolidation covered the predecessor implementations and a separate second pass over the integrated delta. Both passes were performed within one session and are **not** represented as a separate human or agent reviewer.

Accepted findings and contracts:

- `fnv1a-64` remains conventional FNV-1a64 with offset basis `14695981039346656037`. `cybersand-fnv-style` remains the independently verified CyberSand byte-stream mixer with basis `1469598103934665603`. They are different identities and must not be substituted.
- Original aligned/native MurmurHash3 remains the historical oracle. Portable qualification adaptations are separately labelled and do not alter the original source.
- Benchmark control cost, function-pointer/digest-fold overhead and possible dependent-index cycles are explicitly reported limitations; the harness does not subtract a control value or claim isolated instruction latency.
- Optional benchmark dependencies remain exact-commit, clean-checkout gated. ISA availability is witnessed rather than assumed. Direct SHA-NI has KAT/parity plus instruction disassembly; generic library dispatch remains labelled unverified where appropriate.
- Qualification multiplicity `m=928` applies only to the frozen initial baseline screen. It must not be reused for candidate cohorts. Structured fixtures are descriptive where independence assumptions do not hold.
- External SMHasher3 smoke is execution evidence only. Historical full reports retain their negative findings; a smoke PASS is not a full quality verdict.
- `integrations/cybersand/workloads-v1.json` and `generate_workloads.py` describe source-shaped synthetic fragments, not captured engine streams or whole-engine identities.
- `integrations/cybersand/fixture_bridge.py` is the stable cross-lane seam. It validates contract/source, width/count, file SHA-256, both FNV witnesses, stale files and unsafe paths, and permanently carries the synthetic provenance label. Generation and validation are outside candidate timing.
- The archaeology native probe compile-only gate now passes against pinned CyberSand headers after verifying `native/src/world.cpp` blob `bfb31bea0bc5262a8e77ccbcddd4d2fd3a91047c`. Runtime probe execution remains NOT_RUN because this repository does not establish an isolated source-complete CyberSand link/runtime contract.
- Shared benchmark/quality source, existing registry IDs, root build contracts and common workflow changes are integration-owner controlled. A candidate lane may add lane-local adapters/tests/evidence or a uniquely named workflow, but must not silently modify shared identities.

Open/deferred gates:

- Owner full-profile timing on target physical machines: **NOT_RUN**.
- Physical Windows performance qualification and verified cache/DRAM residency: **NOT_RUN/deferred**.
- Full and extended, multi-seed SMHasher3 campaigns: **NOT_RUN**; smoke only is complete.
- Coverage-guided candidate fuzzing, broad ARM/big-endian qualification and candidate dispatch parity: **NOT_RUN** because there is no new candidate yet.
- Real CyberSand stream capture/frequency corpus and source-complete native probe runtime: **NOT_RUN**.
- Independent external/human review of the integrated baseline and owner license decision remain required before any promotion or release.

## Candidate-lane handover

All three next research missions may use the frozen application head immediately, while the project remains Draft/HOLD:

- `experiments/classic-lite/` — scalar Classic and restricted Lite candidate research. New IDs only. Lite may only be a speculative filter when canonical equality is independently verified; never a sole authoritative identity.
- `experiments/wide-silicon/` — parallel/vector/hardware-assisted work. Same-ID accelerated implementations must be bit-identical to their scalar definition and have feature-gated portable fallback; genuinely different hardware algorithms receive different IDs.
- `experiments/fixed-spatial/` — fixed canonical encodings and incremental/spatial fingerprints. Bind domain, coordinate, version, length and canonical child order; independently compare incremental state with full recomputation.

Every candidate must follow `docs/ALGORITHM_REGISTRY.md` and `qualification/candidate-template.json`: unique versioned ID, width, seed semantics, canonical byte order/domain, lineage, KATs, fallback/dispatch rules, known limitations, quality evidence and benchmark evidence. Candidate workflows must use fresh evidence directories and keep negative results.

Recommended immutable start:

```sh
git fetch origin integration/msh-foundations-001
git switch --detach d5d585e963daf32229b9daff4a6e30fe18b9f994
```

Then create the candidate branch directly from that SHA, for example:

```sh
git switch -c research/msh-classic-lite-001 d5d585e963daf32229b9daff4a6e30fe18b9f994
```

Foundation reproduction:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure

cmake -S benchmarks -B bench-build -DCMAKE_BUILD_TYPE=Release
cmake --build bench-build --config Release --parallel
ctest --test-dir bench-build -C Release --output-on-failure

python qualification/test_corpus.py
cmake -S qualification -B qbuild -DCMAKE_BUILD_TYPE=Release
cmake --build qbuild --config Release --parallel
python qualification/corpus.py qcorpus
python qualification/evaluate.py --portable qbuild/msh_qual_portable --original qbuild/msh_qual_original --source d5d585e963daf32229b9daff4a6e30fe18b9f994 --corpus qcorpus --out qevidence

python integrations/cybersand/generate_workloads.py --selftest
python integrations/cybersand/test_fixture_bridge.py
```

Optional pinned benchmark and external SMHasher3 acquisition remain explicit opt-ins using the committed helper scripts; do not make network acquisition a mandatory root build step.

## CyberSand opportunity boundary

Carry forward the P0 measured opportunity: repeated physical-state FNV-style fingerprint evaluation during Mixed2048 construction/admission. The retained legacy guard cost includes **traversal, sorting and canonical field encoding as well as byte mixing**; a faster mixer cannot claim the whole guard speedup. Candidate work must decompose those costs and measure end-to-end operation impact.

CyberSand PR #800 separately owns bit-identical SHA acceleration and duplicate-payload work. MumbleShmash research must not restart, supersede or relabel that work.

There is **no authorization** from FOUNDATIONS-001 to replace persisted/provenance identities, external SHA-256 contracts, behaviour/world-generation mixers, publication/admission guard checks, or any authoritative equality decision. Any later CyberSand pilot must remain an opt-in shadow comparison with the original authority executed unconditionally until separately reviewed and approved.

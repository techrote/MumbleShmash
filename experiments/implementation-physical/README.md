# IMPLEMENTATION-PHYSICAL-QUALIFICATION-001 — Draft/HOLD

Research-only. Frozen predecessor PR #18 application dd59ea6cd3b62a8df4f09c7f9079959a0a8b73f4 and documentation successor 5516d15d4b587dc4133ba3c4b1fade1d1d7ba1d2. No production admission, engine writes, license or new digest. The pre-measurement matrix is PREREGISTRATION.json, committed separately. The historical wide/evolution/spatial trees are compiled unchanged.

## Owner Windows x64 evaluator

Download only **MumbleShmash-Physical-Windows-x64-qualified** from a successful exact-head workflow, not the staging artifact. Extract the outer Actions ZIP and then the contained evaluator ZIP into a new local folder. Keep the complete directory tree. No compiler, Python installation or internet required for execution. PowerShell is part of Windows. From that folder in Command Prompt or PowerShell:

    .\Run-Evaluator.cmd -Out "C:\MSH-results\ryzen5600x-run01"

The output directory must not already exist. Keep the system on its usual power plan, close heavy applications, do not change BIOS settings or disable safety features. Run a second complete campaign with a distinct directory if practical. A smoke run for extraction verification is:

    .\Run-Evaluator.cmd -Out "C:\MSH-results\smoke01" -Smoke

Smoke is not physical qualification. Full run performs the exact-size, alignment, guard-page and historical parity checks first, then full bounded hash and canonical trials. It reports progress per case, fails nonzero on mandatory execution failure and preserves logs. Full suite may be lengthy, especially portable paths and large footprints. It allocates bounded input (64 MiB target), reference/output/metadata and 64 MiB eviction buffer. Peak total memory is higher than input target; no cache/DRAM residency is asserted. No affinity or power settings changed. Temperature, actual counters and active clocks are not instrumented; CIM clocks are snapshots. Record ambient conditions, any thermal/power throttling and actual owner identity separately. Actual older non-AVX2 hardware is optional; portable build and forced masked path are distinct from such hardware.

Return the entire output directory as a ZIP: receipt.json, manifest.json, build-receipt.json, probe.txt, correctness.txt, raw.csv, spatial.csv, components.csv and all stderr files. Keep failed attempts separately. If Python 3 is installed, optionally reduce locally (not required to return raw):

    py -3 .\reduce.py C:\MSH-results\ryzen5600x-run01 --fixtures

For smoke add --smoke. Independent reduction checks complete arm matrix, identical same-case widths/denominators, checksum parity and trial IDs; it reports raw paired ratios, quantiles and a descriptive bootstrap interval for seven trials. No result automatically admits any candidate. Repeatable physical gain and actual callsite suitability both required.

## Interpretation and constraints

- Portable is primary historical same-width denominator. Original aligned-copy control includes alignment materialization, not a bare direct original call. XXH32 and XXH3-128 are unrelated controls, never digest-equality controls or width-crossing denominators. Pinned dependency optional for source builds; required in hosted native package. No new mixer.
- End-to-end grouping includes length discovery, allocation, copying, dispatch, scalar remainder, scatter and output fold. Contiguous runs of four intentionally cannot fill eight independent SIMD lanes. Stable regrouping is a separate measured arm, not automatic selector. The full_groups8 column counts eligible-size groups; AVX2 eligibility is a source/dispatch witness, not an instruction counter. Direct symbol calls in probe and AVX2 disassembly are independent evidence that CPUID alone is not the path witness. Compiler may vectorize baseline code.
- Warm/cold-attempt, nominal input footprint and actual storage bytes are explicit; cold-attempt uses a finite eviction buffer, not a hardware-validated cache flush. Metadata, scratch lower bound and output are separately reported; allocator overhead, reference buffers, evictor, and peak RSS are not included in scratch. Dependent chain can revisit indices; no SIMD single-message claim.
- Canonical old/full traversal uses the frozen Model, including digest and bookkeeping. Exact byte comparison with independent reference and predecessor root is mandatory. Per-phase profiling is a separate observation, not subtracting unrelated medians. Old path does not provide separate phase counters. Old transient serialization allocations are not fully accounted for; reported capacities are retained state, not peak RSS. No speculative composition.
- All negative cases and earlier negative evidence remain. Hosted evidence is correctness/smoke only, never owner physical or production. Original upstream oracle is compiled without sanitizer (historical aliasing contract); new harness and portable candidates are sanitized. No actual non-AVX2 host unless supplied.
- Full matrix 4 KiB batch crossover and offset sweep increase allocated target from nominal 16 KiB to at least 16 keys (approximately 64 KiB) so eight-lane groups can occur. This is an explicit preregistration clarification before any measurements; all raw footprints retained. A fixed 4 KiB/16 KiB case deliberately has only four keys.
- Separate instrumented component trials record grouping, gather/allocation, dispatch including scalar tails, scatter, and output fold; the timer overhead is retained and these phase medians are not subtracted from end-to-end timings. This supplementary fixed/mixed matrix was frozen before any new measurements.
- The single-buffer case caps repeat count by the byte target rather than record target; this avoids huge repeated long-buffer campaigns. This is not independent-record throughput. Cold attempts are one sweep.
- Independent external review not available in this session; distinct source/adversarial check and independent extracted consumer CI job are separate gates. No owner or callsite results claimed by hosted completion.

## Build and evidence custody

Use immutable application SHA, clean checkout; hosted workflow uses exact PR head not merge commit. Source subset archive, pinned xxHash source header/license, SHA-256 manifest, compiler hash/configuration, object disassembly, dependency inventory, executable and raw hosted logs accompany package. Static MSVC runtime; Windows system DLLs remain host dependencies and are listed. No installer. Linux native and portable sanitizer jobs must pass before Windows package staging; independent Windows extraction and execution must pass before qualified artifact upload. Check the workflow and artifact IDs at the actual head before distribution.

    python benchmarks/deps.py --dir physical-deps --only xxhash
    cmake -S experiments/implementation-physical -B physical-build -DCMAKE_BUILD_TYPE=Release -DXX_DIR=ABSOLUTE_PATH_TO_physical-deps/xxhash
    cmake --build physical-build --config Release --parallel 2
    python experiments/implementation-physical/host.py --build physical-build --out physical-host --expected EXACT_COMMIT --deps physical-deps

On Windows use -A x64; on Linux portable sanitizer build use -DPHYSICAL_PORTABLE=ON -DPHYSICAL_SANITIZE=ON -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ and --portable in host.py, without dependency requirement. A source-matched Windows executable is built and packaged by CI, not by this README.

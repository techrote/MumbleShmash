# External SMHasher3 setup and adapter contract

Upstream: https://github.com/fwojcik/smhasher3. Exact revision `45f870d737f54254656d8968125aa1aa796c14c1`, Git tree `46465fa5d7a187296b79b218a451184e4d7ebb60`. Upstream does not use stable release numbers; version string incorporates commit date. This pin is the inspected live default HEAD. [README](https://github.com/fwojcik/smhasher3/blob/45f870d737f54254656d8968125aa1aa796c14c1/README.md), [GPL v3 license](https://github.com/fwojcik/smhasher3/blob/45f870d737f54254656d8968125aa1aa796c14c1/LICENSE) (framework headers GPL-3.0-or-later; individual hashes have their own terms), [registration instructions](https://github.com/fwojcik/smhasher3/blob/45f870d737f54254656d8968125aa1aa796c14c1/hashes/README.addinghashes.md).

The default repository build has no network or SMHasher3 linkage. Optional external acquisition verifies exact commit/tree and archived blob identities, checks clean worktree, builds outside checkout and invokes a separate process. No vendored third-party code, no combined binary redistribution, no project license decision. Optional `--copy-archive` copies upstream raw reports locally after blob verification; CI artifacts contain only references and newly produced logs by default. Do not redistribute modified/linked external binaries without separate license review.

Upstream regularly tests Linux x64/ARM/PPC GCC/Clang. It states Windows/MSVC/clang-cl and Mac are best-effort, not guaranteed current support. Our external smoke workflow targets Linux; Windows command below is a reproducible attempt, not asserted qualification. The MSH portable safety workflow is separate.

## Commands (Bash or PowerShell, from root)

```sh
python qualification/smhasher3.py --source external-smhasher3 --build external-build --out external-evidence --acquire --build-suite --mode smoke --ncpu 2 --timeout 300
python qualification/smhasher3.py --source external-smhasher3 --build external-build --out external-full-m32 --mode full --hash MurmurHash3-32 --seed 0 --randseed 20261129 --ncpu 2 --timeout 21600
python qualification/smhasher3.py --source external-smhasher3 --build external-build --out external-extended-m128 --mode extended --hash MurmurHash3-128 --seed 1 --randseed 20261130 --ncpu 2 --timeout 21600
```

On Windows use VS developer PowerShell or CMake-supported compiler environment. For a failed build inspect configure/build logs, preserve failure and select an independently documented compiler; never silently switch suite revision. For offline replay, provide previously acquired verified checkout and executable build dir. To retain exact archived files locally, add `--copy-archive` with a new output dir. Use distinct output dirs per run/seed. Seed range intentionally constrained to 0..2^31-1 for portability of upstream's signed strtol CLI; the corpus driver separately covers full u32. An out-of-range CLI argument is unsupported, not failure of an algorithm.

Smoke selects Sanity only; full selects upstream default All minus Speed and Hashmap; extended adds --extra. Neither includes all opt-in suites (BadSeeds is not default); execute and record additional suites manually before final admission. A 128-bit full run can take hours. No claim that a full run fits CI timeouts. Raw stdout/stderr, return code, binary digest, CMakeCache, suite version/list/tests, commands, seeds and archive references are retained. --exit-code-on-failure maps upstream quality failure to 99; wrapper distinguishes quality FAIL, timeout, unavailable hash, unexpected error and complete PASS, and does not convert expected failures to clean passes. Exit 0 of the wrapper means the selected processes completed with recorded quality outcomes, not all quality tests passed. Inspect individual raw logs for skipped/unsupported tests and warnings; marker counts are diagnostic, not test counts. Use `--force-summary` and retain verification footer. Do not rank by pass count.

Suite baselines: MurmurHash3-32, MurmurHash3-128 (x64), MurmurHash3-128.int32 (x86), FNV-1a-64 (upstream seeded adapter), XXH3-64 and XXH3-128. These are SMHasher3's implementations at the pin, **not** the unchanged Appleby files or necessarily the implementations used by #1. Verification constants for Murmur LE are B0F57EE3, B3ECE62A (x86-128), 6384BA69 (x64-128). The separate portable harness checks the pinned suite's verification recipe and constants and compares against the original aligned source.

## Future candidate adapter (local experimental build, not an admitted implementation)

SMHasher3's HashFn ABI is `void(const void* in, size_t len, seed_t seed, void* out)`; `seed_t` is at least 64 bits. Testable widths include 32, 64, 128. Upstream builds C++11; compile a C++20 MSH candidate library separately and expose an exact C ABI wrapper with explicit width, byte order and seed semantics, never allow exceptions across the C ABI. Copy no upstream framework into MSH. In a disposable external checkout, add `hashes/msh_local.cpp` containing a small adapter like the following, and append its path within the HASH_SRC_FILES list in `hashes/Hashsrc.cmake`. Replace ID, width and verification values with actual reviewed ones; the placeholder is not executable as a candidate.

```cpp
#include "Platform.h"
#include "Hashlib.h"
extern "C" void msh_candidate_64(const void*, size_t, uint64_t, void*);
static void run_candidate(const void* p, size_t n, seed_t s, void* out) {
    msh_candidate_64(p,n,uint64_t(s),out);
}
REGISTER_FAMILY(msh_local,
    $.src_status = HashFamilyInfo::SRC_UNKNOWN
);
REGISTER_HASH(MSH_local_64,
    $.desc = "Local candidate; explicit canonical little-endian output",
    $.bits = 64,
    $.hash_flags = FLAG_HASH_ENDIAN_INDEPENDENT,
    $.impl_flags = FLAG_IMPL_CANONICAL_BOTH,
    $.verification_LE = 0, // replace with independently generated nonzero value
    $.verification_BE = 0, // same canonical bytes for both modes, verify
    $.hashfn_native = run_candidate,
    $.hashfn_bswap = run_candidate
);
```

For 32- or 128-bit output use exact matching C ABI and $.bits; if only 32 seed bits, cast explicitly and add FLAG_HASH_SMALL_SEED. For unseeded algorithm mark FLAG_HASH_NO_SEED; do not invent seed behavior. Use explicit LE byte stores in the candidate; canonical-both flag is appropriate only when native and bswap entry points genuinely produce identical bytes on all supported hosts. For separate swapped semantics register correctly and supply independent verification values. Do not use zero verification as a passing vector. Never silently add padding/truncate output, force invalid hardware or mask unsupported lengths. A fixed-domain candidate cannot pass arbitrary suite keys by silently routing to another algorithm; use separately documented restricted corpus and unsupported status.

For the local external build, link the separately built C++20 static library at the end of the external CMakeLists (e.g. target_link_libraries(SMHasher3 PRIVATE /absolute/path/to/candidate-library); platform-specific .lib or .a), record exact compiler/ABI, source and binary digest, external patch, adapter and candidate version, and verify listing/known vectors. This is a documented adapter path, not an executed linked candidate. The clean-baseline wrapper deliberately refuses modified upstream trees; maintain a separate candidate campaign manifest capturing the exact patch and dirty-tree identity. Do not distribute linked artifacts until licensing is resolved.

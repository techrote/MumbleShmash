# SPATIAL-003 qualification receipt — synthetic only

Disposition: **Draft/HOLD**. Qualified application 03e4e60c7dabbc8defc222df9200f5fc0f1d4c7b; Git tree 9de9fba418353536eb076fa4025f9e828562faaa. This document is a receipt-only successor, not the application CI source.

## Exact application gates

[Run 46347823864](https://github.com/techrote/MumbleShmash/actions/runs/46347823864): completed SUCCESS, four jobs.

| Job | Job ID | Result |
|---|---:|---|
| Windows synthetic | 141614191978 | PASS, 10 unittest methods |
| Linux synthetic | 141614192362 | PASS, 10 unittest methods |
| Standalone scalar ASan/UBSan | 141614192319 | PASS, 10 raw-byte checks and 2 refusals |
| Linux/Windows parity | 141614302141 | PASS, exact receipt comparison |

[Reference smoke 46347823880](https://github.com/techrote/MumbleShmash/actions/runs/46347823880): success.

## Downloaded artifact custody

All three ZIPs independently downloaded; SHA-256 computed over ZIP bytes and matched API metadata. All embedded source.txt and tree.txt match qualified application and tree. Linux and Windows synthetic-trace.json and receipt.json are byte-identical; scalar trace.json is byte-identical with those traces. Scalar oracle receipts equal all 10 checkpoint records; the binary hash matches executable-sha256.txt. Independent recomputation over each observed raw_hex (FNV offset 1469598103934665603, prime 1099511628211, modulo 2^64; SHA-256) matches all ten checkpoint observations, including initial.

| Artifact ID | ZIP SHA-256 |
|---:|---|
| [15345355836](https://github.com/techrote/MumbleShmash/actions/runs/46347823864/artifacts/15345355836) | f658bb63443f6669e3411a6bf244c9b72ccd229efacad79cb130dc3664d372e3 |
| [15344573490](https://github.com/techrote/MumbleShmash/actions/runs/46347823864/artifacts/15344573490) | 629d6a5daafb5e11dc8f75de84d9ed157ca5a4c04a0733c5eb981219482225d5 |
| [15344483904](https://github.com/techrote/MumbleShmash/actions/runs/46347823864/artifacts/15344483904) | c68d38b91a5299f6f7c70207b137ee9c598d3bacee7e1687b98faf3874efab97 |

- receipt.json SHA-256: aead28e7a5c2efc4f1a16c2622c6c598c14379eb4532994684501151210256ea
- synthetic-trace.json SHA-256: 9b906d44f0686c4c412b16c4b2e9fe94ccba01bddd8e7d969826878871c03e26
- canonical trace SHA-256: c9ddb84652cbe5a08db982297ed588606eab81d44a8255c24f3f21aba1047dd8
- oracle-receipt.json SHA-256: 7d3188aab6855819a545407456830d74a82cb04e1c87ce3d8435da1a900229c8
- standalone scalar executable SHA-256: 1fdc2d944749d7fcb5acc50093962d9dd10fce12610f8f4e1dc0038faf9f8ea4

Initial run [46347474703](https://github.com/techrote/MumbleShmash/actions/runs/46347474703) remains failed; Linux/Windows synthetic jobs passed, receipt parity failed because the replay-source hash differed. Same canonical trace and same checkpoint data. Scoped LF attributes and replay hardening qualified on the subsequent application. See ADVERSARIAL-REVIEW.md.

## Interpretation and continuation

All evidence is SYNTHETIC. The C++ program independently checks supplied raw bytes; it is not the native writer, not the original native per-byte oracle, and not a source-matched engine evaluator. The replay independently serializes structured synthetic state; it does not establish that a native capture contains every authoritative field, mutation or fence. Source inventory is a candidate reference map, not closed source-complete transitive mutation proof. Policy identity, native eligibility, capture, native byte comparison, native mutation completeness, actual telemetry, Windows owner capture, Wave-v6 and other mode expansion: **HOLD / NOT_RUN**. No engine writes, admission, digest replacement, cache reuse, guard bypass, shadow, merge or implementation-physical-qualification execution. Native capture needs separate explicit owner authorization and qualification before SPATIAL-004. Same-session adversarial review, not an independent reviewer.

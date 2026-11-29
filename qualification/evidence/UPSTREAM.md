# Inspected upstream archived results — not a new run

Observed at SMHasher3 commit `45f870d737f54254656d8968125aa1aa796c14c1`. The files below were inspected via GitHub, including their final overall summaries. Raw reports stay at immutable upstream URLs with Git blob IDs; the optional external acquisition verifies and can retain exact bytes locally. They are historical artifacts present in the pin, **not evidence that the campaign was run from that precise executable revision in this session**. Their historical machine/compiler configuration and seed provenance are not fully established here. The raw reports show native or canonical endianness, ncpu=1 thread-safety skips, and verification codes. Do not infer a complete current reproduction or compare counts across widths.

| Upstream suite implementation | Archived overall result | Raw report blob |
|---|---|---|
| [MurmurHash3-32](https://github.com/fwojcik/smhasher3/blob/45f870d737f54254656d8968125aa1aa796c14c1/results/raw/MurmurHash3-32.txt) | FAIL 168/250 | 1d1e051dbeac0a7f252abb7fc10387702feadbca |
| [MurmurHash3-128 (x64)](https://github.com/fwojcik/smhasher3/blob/45f870d737f54254656d8968125aa1aa796c14c1/results/raw/MurmurHash3-128.txt) | FAIL 163/250 | 24348eca1906457f575d0291cef037988911c464 |
| [MurmurHash3-128.int32](https://github.com/fwojcik/smhasher3/blob/45f870d737f54254656d8968125aa1aa796c14c1/results/raw/MurmurHash3-128.int32.txt) | FAIL 154/250 | 8bed96145824dc608d09725b929fb10671a6119a |
| [FNV-1a-64](https://github.com/fwojcik/smhasher3/blob/45f870d737f54254656d8968125aa1aa796c14c1/results/raw/FNV-1a-64.txt) | FAIL 5/235 | 026321af2a6dc6ed4d3a0c347b221df418d16c40 |
| [XXH3-64](https://github.com/fwojcik/smhasher3/blob/45f870d737f54254656d8968125aa1aa796c14c1/results/raw/XXH3-64.txt) | FAIL 223/250 | cde1e53e6c698c40ca4151884b5e41144190dbb4 |
| [XXH3-128](https://github.com/fwojcik/smhasher3/blob/45f870d737f54254656d8968125aa1aa796c14c1/results/raw/XXH3-128.txt) | FAIL 214/250 | 5d08e987c565c03203d4394d379f8d2bdbc6451f |

All six archived reports show a passing initial verification value, but their full campaigns report failures. SeedBlockLen/SeedBlockOffset and seed-related suites appear in the Murmur failure summaries; BIC, sparse/perlin and seed-related failures appear in XXH3 reports. FNV has extensive reported failures. Preserve negative findings as expected historical behavior, not automatic exemptions for future candidates. The archived SMHasher3 FNV adapter has distinct seed semantics from the local unseeded FNV baseline. Raw reports, including any warnings and skips, are authoritative for historical details. New execution results must be labelled separately by exact SHA and command.

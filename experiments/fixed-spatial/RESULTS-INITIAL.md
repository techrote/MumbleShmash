# Initial exact-head research results — 29 Nov 2026

Disposition: **HOLD; reject Fixed64-v1 general-purpose advancement; retain spatial hierarchy research.** Frozen research application f991f3257bd3712bcc94cbf52757f72047fdd78f, tree 44fd03de652d83f76ba3fbf83c8b47c3ece8ad10. This evidence refers only to this application, not the subsequent second-pass implementation commit. No engine/owner acceptance. https://github.com/techrote/MumbleShmash/actions/runs/46315860304: Linux, Windows, portable clang ASan+UBSan and canonical parity all PASS (jobs 141512456482, 141512456177, 141512456453, 141512816556).

Both artifact ZIP digests independently rehashed; each of 163 contained evidence-file SHA-256 witnesses independently verified (Windows path separators normalized only). Artifacts expire 2027-02-27. Keep ZIPs; do not commit generated binaries or large archives.

| OS | Artifact | ZIP SHA-256 | Executable SHA-256 |
|---|---:|---|---|
| Linux EPYC 9V45 | 15331058677 | 515906e504cfabe68c5647184442fa9d37fd1ac83957b621732942d9d148ed9f | 1cf73dde7618536fa1d1da98cf1c2e7cef105ff38db1983f1dd89218914c9453 |
| Windows EPYC 9V74 | 15331683764 | 56501fdfaa236ea0f4bd5c26d8c8972e7cc24f1231f25200267649bc8220ac44 | 18de1a400278efdbeb3267bac82da588a650955ce1c5dd35aeeb5cb5f87eb80e |

Each: 40 bridge cases + proposal40, 2830 raw fixed/stage rows, 756 spatial rows (252 scenario/mixer groups x 3 trials), 20 table rows, 49152 distinct paired inputs across six domains and two cohorts. All synthetic, never captured. Raw fixture and quality CSV, summary, provenance and compiler cache in ZIP. Both binaries separate: 200664 bytes Linux, 155136 Windows (whole laboratory, not isolated mixer code size). No verified physical cache residency, allocation count, or owner-machine timings.

## A: fixed hypothesis negative

Median of per-pattern medians, ns/record; original Murmur result truncated to low64 but computes 128 bits (context only). FNV rows are per-record, not legacy whole-stream equivalence. No claimed throughput across unequal guarantees.

| Width | Linux fixed inline | Linux checked | Linux XXH3 | Linux rapid | Linux FNV | Linux original Murmur low64 | Windows fixed | Windows XXH3 | Windows rapid |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
|8|1.190|2.576|1.364|.682|1.452|4.584|1.990|1.639|1.756|
|16|1.689|3.090|1.233|.698|3.926|4.178|2.888|1.358|1.553|
|23|2.554|4.300|1.874|1.104|12.791|5.803|4.884|1.685|2.245|
|32|2.613|4.080|1.835|1.088|16.297|5.491|4.521|1.696|2.245|
|38|3.260|4.926|2.755|1.405|19.594|6.770|8.571|3.424|2.573|
|40|3.115|4.593|2.791|1.386|20.847|7.012|5.554|3.223|2.571|

Only 8B Linux is marginally faster than XXH3 (~1.15x); no 1.2–2x goal met. All Linux and Windows widths lose to rapidhash; all Windows widths lose to XXH3. The checked function has substantial call/dispatch cost. Legacy FNV mixing improves, but original guard includes traversal/encoding, and no equal whole-World result is promised. Coordinate table medians (engine-shaped vs fixed hit/miss): Linux 4.311/4.705 vs 5.391/5.477 ns; Windows 3.666/3.164 vs 30.547/26.429 ns. Both have exact key equality; no engine table win.

Quality screen: 49,152 pairs per platform, max bit deviation 0.024414, zero observed distinct-key collisions or flagged bits under the preregistered family. This is a narrow test, NOT full quality. Separate second-pass independent integer inversion reveals exact chosen collision in coordinate domain (0,0) and (1,3597898736150174833); second input LE hex 010000000000000071dc0e8ad64dee31; numerical digest 9b1bb2a193629d82. The second key is outside bounded model but within fixed signed i64 domain. Because each full-word lane step is invertible (odd multiplies and rotation), choose changed first word and solve second lane to preserve the pre-fmix modular sum. The 8B domain has only one varying word and no same-domain collisions by bijective construction; other domains with two full independent lanes are not justified. Reject general-purpose advancement, do not tune after looking at these cohorts or hide the witness. Exact equality before any reuse remains required. Second-pass compiled regression separate from first run.

## B: spatial hypothesis positive but bounded

Selected scattered dirty fractions, 2048^2, 32 leaves (4096 leaves, 256 chunks), 75% initial record occupancy, XXH3-128. ms, medians of 3 trials. inc+update conservative ratio uses full-only numerator (baseline logical mutation unmeasured separately). Not engine speed, not guard replacement.

| Dirty leaf % | Linux full | Linux inc | Linux update | Linux full/(inc+update) | Windows full | Windows inc | Windows update | Windows ratio |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
|0|29.309|.0094|~0|3119.96|61.911|.0173|.0001|3558.09|
|.1|29.476|.0390|.0039|687.34|62.375|.0751|.0062|767.22|
|1|29.319|.2961|.0326|89.21|66.444|.5881|.0594|102.62|
|5|29.424|1.4781|.1638|17.92|61.924|2.9187|.2869|19.32|
|25|29.071|7.2116|.5385|3.75|62.373|14.1173|.8827|4.16|
|50|29.996|15.1368|.4783|1.92|61.917|28.0029|.9204|2.14|
|100|28.779|28.7088|.6254|.981|61.984|55.7709|1.2431|1.087|

At 1% dirty, 0.98% records scanned, not a runtime metric. Oracle-on total (update+inc+full, sample medians): Linux 29.652 ms, Windows 67.086 ms. At 100% Linux oracle-on 57.970ms vs full 28.779; Windows 119.123 vs 61.984. Verification is not free. Murmur128 hierarchy exhibits same direction (Linux full/(inc+update) at 1% ~90.2x, 100% ~.981x): architectural work reduction rather than novel mixer victory. Linux 8192^2 sparse-initial allocation (4096 chunks): XXH3 ratio 1% 10.31x, 25% 1.19x, 50% .755x, 100% .434x; Windows 19.50x, 2.19x, 1.36x, .77x. The sparse scenario densifies across trials, so crossover is illustrative and not an optimized production threshold. Dense 2048 capacity bytes: leaf object capacity 229376, entry capacity 75497472 (model state, not all additional cache overhead). Sparse 8192 initial 3670016 leaf capacity plus 73728 entry capacity; map allocator, control blocks, temporary vectors, RSS not measured. Separate phase clocks/equality cost added in follow-up.

Decision: carry forward spatial work as standalone research, only shadow after explicit owner authority, complete coverage and independent review. Full native capture, engine mutation sites, physical Windows/owner timing, complete statistical qualification, allocation overhead, fully matched crossover benchmark, and independent external review remain HOLD. No CyberSand writes, merge or release. All reported acceleration ratios are synthetic hosted results only.

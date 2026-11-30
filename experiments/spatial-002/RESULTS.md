# SPATIAL-002 replicated qualification

Application `3e9cfc40f11680eac276b98bf7c955e19f8f6fe4`, tree `2f70feb95f359ebf5cff9a405204315c07c0f70d`. Initial negative crossover results retained in RESULTS-INITIAL.md. This second campaign uses the preregistered TRACE-CONTRACT-v2.json, new deterministic seeds and three repetitions per held-out case. Hosted CI, not physical owner hardware.

## Gates and evidence

- [Research qualification 46326878899](https://github.com/techrote/MumbleShmash/actions/runs/46326878899): Linux, Windows, sanitizer, cross-platform parity/transfer: 4/4 PASS.
- [Reference smoke 46326878915](https://github.com/techrote/MumbleShmash/actions/runs/46326878915): Linux, Windows, macOS: 3/3 PASS.
- Each OS: 4168 raw rows (216 train, 3888 holdout, 24 cold, 24 restore, 16 intrusive phase); 648 matched held-out groups with 6 arms each. Independently reduced all groups: root agrees across all arms, and all 4168 deterministic row fields (scenario, trace, ops, method, root, leaf/parent/record counts, wire bytes, entries) agree across OS. Canonical output, trace manifests and 8 bridge parity outputs agree after CRLF normalization. Each platform ZIP contains 105 independently verified internal SHA-256 entries. No independent executable bytes available, executable digest is producer metadata.
- All eight original ZIPs verified against GitHub artifact SHA-256 metadata. Initial and final artifacts retained separately; expiry 2027-02-28. See EVIDENCE.md.

## Representative wall time

Unprofiled median ms (three fresh matched repetitions), 2048² dense initial state, scattered dirty leaves; full = optimized canonical packed full, old = former byte serialization full, inc = update+incremental, adaptive = trained selector, bounded = adaptive with mandatory full at actual 100% dirty, oracle_on = incremental plus independent full verification. Mutation generation/base clone excluded; actual mutation application/invalidation, packing, hashing, aggregation, global projection and verification where enabled included.

| OS / dirty | old | full | inc | adaptive | bounded | oracle_on |
|---|---:|---:|---:|---:|---:|---:|
| Linux 1% |75.50531|35.41573|0.52082|0.51914|0.51741|126.22989|
| Linux 50% |83.24192|42.92510|25.37446|25.46702|25.81769|150.98581|
| Linux 100% |89.67884|49.15518|49.83823|49.74915|48.97107|176.77664|
| Windows 1% |238.67040|33.49640|0.39620|0.42960|0.42540|295.97260|
| Windows 50% |244.90860|39.16630|22.45370|22.60460|22.82910|315.06060|
| Windows 100% |253.20600|48.02940|48.38550|48.28250|47.82420|341.98130|

Uncertainty: three-repetition observed min–max, not confidence intervals. At 1% Linux full 35.32787–36.05968 ms, inc 0.52011–0.53352; Windows full 33.4559–33.5784, inc 0.3871–0.5001. At 100% Linux full 48.8679–49.20259, inc 49.68698–50.10749; Windows full 47.6594–48.054, inc 47.778–50.3599. Retain all raw cases, not only these examples. Hosted OS ratios are not directly comparable hardware. No extrapolation to FPS.

Across 648 paired held-out rows per OS, median old/full 2.469x Linux (1.528–4.072x), 6.634x Windows (2.763–24.147x); old slower in all 648 on each. Median inc/full 0.23245 and 0.23487; inc slower in 46/648 and 26/648, max 1.079x and 1.504x respectively. Oracle-on slower than packed full in all 648 each, median 3.894x and 7.875x. No oracle-off claim constitutes production safety evidence.

Train selected threshold 1.01 for every occupancy on both hosts in both campaigns. Transfer replay agrees, but the selector is effectively always incremental in ordinary density range: no general learned crossover established. Explicit 100% fallback is retained as a conservative policy, NOT a statistically demonstrated overhead bound: bounded slower than matched full in 43/648 Linux and 41/648 Windows (max 1.516x/1.536x). At 100% actual-density target, 72 rows/OS; median bounded/full 1.002x both OS, max 1.104x and 1.536x. Earlier negative retained. No tuning on holdout. Future independent training needs a different feature/policy and robust paired cost evidence.

8192² sparse initial state, scattered 1%: Linux packed 3.80174 ms, inc 0.25251 ms; Windows 5.6259/0.3238 ms. At 100%: Linux 8.04378/8.08664; Windows 11.9626/12.0168. Dense 8192² NOT_RUN (explicit bounded resource choice). Peak cumulative process RSS Linux 174735360 bytes; Windows 185884672; maximum reported retained capacity 79537784 and 68209016; journal 278528 and 390260; scratch 262080 both. Capacities exclude allocator metadata and other uncounted allocations, RSS includes process history, not isolated per arm. 24 cold and 24 restore rows/OS, heterogeneous case medians cold 1.236/1.228 ms, restore 1.957/2.213 ms; use raw scenario-matched values for comparisons. Intrusive phase rows separate, not subtracted from totals.

## Disposition

Retain canonical packing and incremental hierarchy for further isolated study. Do not select the trained crossover as a general policy. Full at 100% is a transparent fallback, not proof of bounded time. The independent logical replay and oracle establish tested synthetic correctness only. ASan/UBSan pass; no coverage-guided fuzz, TSan, physical owner run, exhaustive native mutation-journal proof or native capture. No XXH3 result (original Murmur x64-128 selected as allowed unchanged control). No engine pilot, authoritative digest replacement or safety-guard skipping. See SHADOW-CONTRACT.md and HANDOVER.md.

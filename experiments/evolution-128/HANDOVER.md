# CANDIDATE-EVOLUTION-002 — frozen handover

Disposition: **NO WINNER / DRAFT / HOLD**. Reject both novel v1 IDs for general full-width advancement. Retain direct-load AVX2 x86-128 as an implementation control, not a new digest or production admission. No main, engine, release or licensing changes.

## Immutable evidence identities
- Selection PR #15; application `171639b4056fca0ea5d766f0f21831bad32bb83e`; tree `938dd5d16e07c076425d5e74af11a3657025166c`; documentation `a45920a5723ff002e6fc1977e14f3a4f71752d8e`.
- Preregistration `6ca0b00a74e61edebcbc74fa1db738b645bab709`, before holdout.
- Tested application `d71db3f8c5cc4ef70c3625136ab28330ce1216f5`; tree `55258146d9037c5bb78156bd20023288f80cc7db`. This handover is documentation only, not a new qualified binary.
- [Evolution run 46326615068](https://github.com/techrote/MumbleShmash/actions/runs/46326615068): six completed successful jobs (Linux/Windows quality and timing, portable sanitizer/fallback, cross-OS canonical parity); pinned SMHasher3 job 141546771277 in progress at evidence cutoff, result UNVERIFIED/HOLD. Extended/multi-seed NOT_RUN.
- [Reference run 46326615049](https://github.com/techrote/MumbleShmash/actions/runs/46326615049): success.

Original ZIP SHA-256 and producer-reported executable SHA-256 (hosted executable bytes not archived; binary hashes not independently recomputed):

| Artifact ID | ZIP SHA-256 | Binary SHA-256 |
|---|---|---|
|15336561177|e579aa1d9844cf55d1dc0df4d3fc7591aa9130f4e1ceba3ce3b0b9df6b453ef0|c868abc0f960266c0ed03c24cafb2611669976e8d9d4523d94e3c3867e23fb79|
|15336526722|8286b880bad679fdb8787345216571eb4af6ea9a1c3d79823b47d921abc718da|680f1d5de373e12d6d3891615008dfe65fd81d29e02b829057301b1509ebb477|
|15336422107|1d23f7a057ac8ac1025eee906a99efe2247b4af850c97d2e8cc74d38143afc07|87c7e414a0f58e394bfcd30503c17be836839ae4a25206c577bf94a635b4f807|
|15335584720|f0b8f6955ea0f9f66165ae189b593b82d479a9f9315c9cee521536d762443643|02e68d65830f8fa9fc924ce1cdbfbe7ffb87ff2115361e50bc86abd3dc48916b|
|15336447026|6f6c0d1267a2faed2a341a501f2dec27ecfbc09febdda27ebedfc581f5724fc5|a1434350df1ade305835f1aa51eab2c95136ecccb3ae541a5fdb62b7f52b1171|

Original ZIPs retrieved and digest-verified. 92 canonical CSV files equal across OSes, 182 algorithm-strata independently recomputed, 348 timing summary groups per OS recomputed from 1740 rows each. All historical timing guards match. No owner performance claims. Predecessor raw artifacts 15334353062 (integrated external logs, SHA256 02e27a631069cfdc39dd3b4ee6304c1ebc3bcceda7a47c0758290d09939d01f8) and 15331454140 (Classic quality, SHA256 84d7595eee9280e413c238798adb88dd02f634644707a36d35f959a7ad217527) were retrieved. Independent128 Zeroes and conditional <=64 width, Stripe32 failures and Lite XOR64 Cyclic failure remain negative; all nine replayed old witnesses distinguished by new candidates, which does not establish full width.

## New negative results: post-holdout adversarial review
Separate same-session adversarial pass; no external independent reviewer. No tuning. Exact source header blob e4a2414fe173458843c56a9453f50b6cc863faae, SHA256 7df7efa150f1f0b6cadac0a435bdaf3fe554f779ef8f3d46e8727bf4dca34b4f. The header was independently materialized and checked with git hash-object. Fresh local GCC 14.2 -O3 witness executable SHA256 87211e336f0efc0c2f8a3ec3e33391e51d488d7e95288bb8a6a32f77503f3661, Clang 17 -O2 ASan/UBSan witness SHA256 481feca1668f8a726aec516ac6e989643f0b71ca171f78d9482565aec0024fac. Both confirmed all six exact collision pairs below; these are not the hosted lab binaries. Each pair is a 32-byte hex message; seed fixed within pair.

Cross64: choose fixed first word k0 such that p+0x52dce729=0. Then first round a1=rotl(q,17), b1=(q XOR rotl(q,40))+0x38495ab5. Rotation difference has 8-dimensional kernel, rank 56. Fix last word k3=0 and vary k1,k2 (128 bits); next round depends only on b1 and a1 XOR M1(k2), hence image <=2^120. Select k2=M1^-1(a1) to cancel. This domain differs from the fixed corresponding-lane two-block domains for which injectivity was shown.

Ring32: fix first-block k0..2 so p0..2=0. With p3=q, ring outputs p0=rotl(q,7), p1=rotl(q,18), p2=rotl(q,31), p3=q XOR rotl(q,48). Last projection rank 16. Fix k7=0, vary k3..6 (128 bits); second round depends on 16-bit projection h3 and at most 96 other mixed bits, image <=2^112. Select second-block k4..6 as inverse mixes of first states. Finalization cannot restore lost width.

| ID | Seed | Message A | Message B | Equal digest |
|---|---:|---|---|---|
|Cross64-v1|0|4304080c9b1b4e3adeac060704a607c600000000000000000000000000000000|4304080c9b1b4e3a5fc33ef1c8873854b197379d7883e6f10000000000000000|57873e8fa0d261ecb85c7456de5fdf9a|
|Cross64-v1|1|55c83653979610b74da6c2b7e39980ab00000000000000000000000000000000|55c83653979610b7ebf72b738e596b71b197379d7883e6f10000000000000000|57873e8fa0d261ecb85c7456de5fdf9a|
|Cross64-v1|4294967295|5979e89669b2509bee5058485745853000000000000000000000000000000000|5979e89669b2509b417a10c6ebf6b06bb197379d7883e6f10000000000000000|57873e8fa0d261ecb85c7456de5fdf9a|
|Ring32-v1|0|62128be4582a3651bba504c0c457057c2c7ac7062ab581d6dd9b92f300000000|62128be4582a3651bba504c028daf6bf498b7fefd77b4d57788e540c00000000|fd2ef51e95b1985165cd27e0435d7d66|
|Ring32-v1|1|bb4d8f72a6903188c84c3c4c2112450b2c7ac7062ab581d6dd9b92f300000000|bb4d8f72a6903188c84c3c4cb979b295498b7fefd77b4d57788e540c00000000|fd2ef51e95b1985165cd27e0435d7d66|
|Ring32-v1|4294967295|17c4aa269d898da0c5a583e0b44279392c7ac7062ab581d6dd9b92f300000000|17c4aa269d898da0c5a583e0b15f106b498b7fefd77b4d57788e540c00000000|fd2ef51e95b1985165cd27e0435d7d66|

These engineered fixed-field domains expose structural conditional width losses, not a claim that arbitrary random-input distributions fail. Equal digests across rows use seed-dependent inputs and are not a same-message seed collapse. Generic noncryptographic collisions alone would not justify the width finding.

## Bounded performance and decision
Linux/Windows hosted, group8 for batch; 32B dependent and independent ns, 4KiB batch and 8MiB single GB/s.

| ID | Dep | Indep | Batch | Single | Complexity / disposition |
|---|---|---|---|---|---|
|original x86-128|25.17/44.21|16.91/25.60|5.24/3.35|5.31/3.40|legacy control|
|original x64-128|14.03/31.11|9.88/14.68|8.04/6.55|8.18/6.73|legacy control|
|portable x64-128|13.29/29.39|8.03/13.24|7.51/7.16|7.61/7.41|low, reference|
|direct AVX2 x86-128|N/A|9.56/20.06|16.28/9.98|4.28/3.43|high, retain HOLD|
|Cross64-v1|22.64/39.54|11.96/22.92|6.04/5.85|6.24/5.73|moderate, reject|
|Ring32-v1|28.21/79.77|29.04/68.46|2.86/1.29|2.83/1.31|moderate-high, reject|
|XXH3-128|16.65/28.82|12.61/13.69|45.78/18.37|58.56/23.39|external control|

Direct batch gain 3.11x/2.98x vs original x86-128 at 4KiB; geometric mean over 8–40 B 1.83x/1.30x. No single-buffer gain. Staged transposition 3.68/3.24 GB/s at 4KiB, worse than original. Both novel IDs fail speed and conditional width. No promotion. Bounded screens initially passed (1440 oracle cases, 36 avalanche strata/55 structured+seed strata per ID, max bias 2.76/2.59 pp vs 4.20 pp; zero observed structured collision pairs), but post-screen evidence supersedes admission.

## Reproduction and limits
Use immutable application SHA above, lane README commands and unique workflow; repeat on owner Ryzen 5600X and Broadwell if available; do not infer owner results from hosted CPU. Linux disassembly confirmed vector integer ops; Windows disassembly not examined. Sanitized portable fallback and canonical parity passed; no coverage-guided fuzz, specialized inline contract, new SHA run or standalone no-hash control. Mixed-length contiguous runs of four do not exercise group8 vectorization; regroup overhead NOT_RUN. No cache/DRAM residency claim. Real CyberSand data not used, only admitted synthetic fixture bridge. External full suite result pending at cutoff; missing tests remain HOLD. Historical ABI length bound is INT_MAX; longer novel length range not exhaustively qualified. The local shell did not clone authenticated repo; CI exercised exact frozen source and local witness used checked header blob. Full independent review and owner physical timing NOT_RUN. Keep PR draft. Any subsequent novel design requires new version/registration and disjoint holdout, explicitly check projection rank and mixed-lane two-block domains before benchmarking. Do not repair these v1 IDs in place.

# Independently reduced second-wave evidence

Downloaded 14 nonexpired historical ZIPs and independently rehashed against GitHub metadata. [Custody manifest](SECOND-WAVE-001-ARTIFACTS.json). Initial and replicated spatial archives preserve distinct trace populations and initial failures. ZIP bytes, source identities, raw observations, derived ratios and interpretation are separate. No independent executable-byte verification.

## Spatial
Within each holdout archive group by side, occupancy, dirty_per_mille, shape, rep, seed, trace_id, ops; reject duplicate methods; compare root equality and ratio per group before median. Initial five arms (no bounded fallback) 1328 rows and 216 groups per host; replicated six arms 4168 rows and 648 groups per host. All matched group roots agree. Four complete 105-entry internal inventories independently checked. Normalized canonical.txt, bridge-parity.json and trace-manifests.json agree across Linux and Windows within each campaign.

| Campaign | Host | old/full median | inc/full median | oracle_on/full median | inc slower / max |
|---|---|---:|---:|---:|---|
| Initial | Linux | 4.035327 | .214290 | 5.207890 | 14 / 1.192228 |
| Initial | Windows | 3.993802 | .338202 | 5.353740 | 18 / 1.157007 |
| Replicated | Linux | 2.469022 | .232445 | 3.894479 | 46 / 1.078719 |
| Replicated | Windows | 6.633965 | .234870 | 7.874690 | 26 / 1.503945 |

Replicated adaptive/full .230693/.231757; bounded/full .232461/.231961. Bounded slower 43/41 groups, max 1.516051/1.536131. Old and oracle-on slower in every replicated group. All occupancy thresholds in both campaigns and hosts are 1.01: no crossover discovery. Complete invalidation fallback remains explicit; no absolute overhead bound. Independently reduced actual complete invalidation (72 matched groups each): bounded/full median 1.001951 Linux and 1.001741 Windows; maxima 1.104117/1.536131. Dense 8192 NOT_RUN. Retained-capacity, journal and scratch exclude allocator overhead; cumulative RSS is not incremental per-arm allocation. Independently reduced maxima over raw rows Linux/Windows: RSS 174735360/185884672 bytes, retained capacity 79537784/68209016, journal 278528/390260, scratch 262080. Do not sum disjoint maxima or infer engine memory.

Lane tests cover independent byte reference, predecessor root parity, independent logical replay, journal missed invalidation, rollback and synchronization. This establishes synthetic schema correctness only. See original spatial handover/contract/results. Oracle-on cost is real and separate, not an optional production guard.

## Evolution
Final #17 application only. For each of nine timing samples per OS, verify raw CSV and stderr SHA256; group by case, algorithm, bits and require five unique trials. 2660 rows per OS. Compare median ns_per_record for murmur3-x86-128-original / historical-x86-128-avx2-direct8, both 128 bits, matched case/trial guards. No guard disagreements. Geometric mean over six short equal-length cases (8,16,23,32,38,40 bytes) or eight fixture cases; 4 KiB and mixed use individual case ratios.

| Workload | Linux | Windows |
|---|---:|---:|
| Short group8 | 1.586462 | 1.302285 |
| Synthetic source-shaped fixture | 1.590141 | 1.282393 |
| 4096 B group8 | 2.608510 | 2.573772 |
| Mixed contiguous groups of four | .794718 | .635795 |

Mixed is a regression, not a throughput win. Independent equal-length batching is not single-buffer hashing, dependent latency or arbitrary native workload acceleration. Hosted EPYC x86 Linux and Windows compilers differ; producer records YMM/vpmulld path and portable fallback. No owner timing. Original Murmur32 direct8 first-wave producer numbers 12.185/2.992 Linux and 12.044/3.179 Windows GB/s at 4 KiB batch8 (approximately 4.07x/3.79x), no single-buffer or dependent win; not newly timed here.

Both quality archives: all 92 canonical CSV files byte-identical, all 182 recorded stratum SHA256 references per host plus safety CSV verified, 1440 safety cases recorded. Independent recomputation of all 182 strata from the Linux raw CSVs: 72 holdout bit-count/Hamming/low-byte distributions, simultaneous bound and flagged bits, max absolute BIC covariance and zero differences; 110 structured/seed duplicate-pair strata. All match their recorded results; Windows canonical raw CSVs byte-identical. Statistical PASS remains bounded, not structural admission. Cross64-v1 and Ring32-v1 remain structurally rejected: fixed-field 32-byte conditional projection losses bound respective image rank to 120 and 112 bits, three collision pairs per ID. Preserve witnesses; expected digests 57873e8fa0d261ecb85c7456de5fdf9a and fd2ef51e95b1985165cd27e0435d7d66. Integrated replay is a rejection test, not promotion. SMHasher3 targeted six outcomes PASS, two broader extended 180-second TIMEOUT outcomes INCOMPLETE. Outer hash verified for SMHasher archive; all 18 campaign step/result log hashes independently verified.

## Reproduction
Download exact artifact IDs using authenticated GitHub Actions access. Verify SHA256 of the entire ZIP before interpreting members. For spatial verify that sha256.json keys equal ZIP member names minus sha256.json and hash every member; read raw.csv and policy.csv; apply group-key/method ratios above. For evolution read evo-timing/metadata.json, iterate samples and validate each name.csv/name.stderr hash; median per case/algorithm/bits, compare original/direct ratios and geometric means as above. For quality read evo-quality/quality.json, hash each stratum CSV and safety.csv; compare all canonical CSV bytes across OS. Holdout pairs are adjacent rows; XOR the two 128-bit digest integers per pair, count flips by LSB bit index, count Hamming weights and zero differences, count low-byte using the first wire byte. For each pair of bit columns compute absolute covariance from co-flip counts divided by n minus product of individual rates; preserve first maximum in lexicographic bit-pair order. Compare counts, distributions, maximum covariance, flags at sqrt(log(2*9216/.01)/(2*4096)), and status. For structured/seed cases require unique (seed,key), then sum c*(c-1)/2 by digest frequency. For SMHasher3 read campaign.json and rehash each steps/results key + .log. The targeted PASS and timed-out extended outcomes remain separate. Keep raw material; never replace historical evidence with a summary. See pinned lane harnesses for original full campaigns.

Prior lane-local evolution receipt is for d71dbf8c5cc4ef70c3625136ab28330ce1216f5 and run 46326615068; final PR conversation handover supersedes its application identity. Earlier ZIPs not re-retrieved in this consolidation. All historical jobs recorded in manifest succeeded as workflow outcomes, which does not turn the timed-out external campaign into PASS.

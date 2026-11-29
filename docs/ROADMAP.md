# Roadmap

| Stage | Deliverable | Exit gate |
|---|---|---|
| M0 | Pinned lineage, build smoke, research charter and issue queue | Reference byte identity and cross-platform smoke |
| M1 | Competitive baseline runner and CyberSand call-site inventory | Reproducible raw results and measured candidate hotspots |
| M2 | Classic/Lite candidate family | Equal-width comparison, SMHasher3 and workload quality evidence |
| M3 | Fixed/Wide/Silicon prototypes | Scalar equivalence per ID, hardware dispatch safety, end-to-end measurements |
| M4 | Spatial hierarchical fingerprints | Dirty invalidation, canonical order, differential checks versus full recomputation |
| M5 | Shadow-mode CyberSand pilot | Exact historical identity preserved; measured operation and frame/tick cost; rollback path |
| M6 | Independent release and publication | Owner-approved license, independent review, reproducible public benchmark and versioned API |

M1–M3 may overlap after baseline definitions are frozen. M4 may proceed independently of any successful new mixer. Do not promote a failed or inconclusive candidate to satisfy a schedule.

## Aspirational research targets

2–4x improvement over equivalent-width MurmurHash3; 5–10x over existing bytewise FNV where applicable; 1.2–2x versus same-width XXH3 for selected fixed-layout workloads. Competitive generic bulk performance is a stretch objective. These are hypotheses, not claims or unconditional acceptance thresholds. Report regressions, equal-width comparisons and workload-weighted results. Reject if actual engine cost or quality does not justify adoption.

## Workstream ownership

Algorithm/quality: mixer experiments, differential statistics, candidate registry.
Performance/platform: benchmark harness, CPU capabilities, compiler and SIMD work.
Engine integration: source inventory, workload extraction, spatial invalidation, migration safeguards.
Independent review: confirm exact revision, replay raw evidence and assess claims before adoption.

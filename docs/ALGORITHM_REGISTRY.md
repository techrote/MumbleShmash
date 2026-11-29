# Algorithm registry

No MSH digest format is allocated for production yet. Names are research lanes, not available APIs.

| Lane | Proposed work |
|---|---|
| Classic | Scalar Murmur-derived 64/128-bit mixers |
| Lite | Restricted reduced-mixing candidates, with explicit failure model |
| Wide | Parallel accumulators and vectorised implementations |
| Fixed | Canonical coordinate, cell and descriptor lengths |
| Silicon | Hardware-assisted distinct algorithms or bit-identical implementations |
| Spatial | Incremental coordinate-bound fingerprints |
| Auto | Dispatch within a version, not algorithm switching |

Every candidate must record a unique algorithm/version ID, width, seed semantics, byte order, input domain and canonical encoding, pseudocode, parent lineage, reference implementation, golden vectors, dispatch/fallback rules, known limitations, quality evidence, benchmark evidence and promotion status.

Reference IDs: murmur3-x86-32, murmur3-x86-128, murmur3-x64-128 refer to the pinned original algorithms. No compatibility promise for proposed MSH variants.

## First-generation portfolio (research only)

The machine-readable [candidate portfolio](../experiments/candidate-portfolio.json) indexes every first-wave lane registration without changing its historical disposition, digest contract or benchmark identity. The portfolio's `ids` are research direction dispositions, not runtime registration or production acceptance. Rejected IDs are reserved and must not be recycled. See the lane manifests for full contracts.

| Registration | Disposition |
|---|---|
| Wide original Murmur32 serial/interleaved/direct AVX2 | Implementation research; same digest, explicit opt-in direct path |
| Wide staged AVX2 | HOLD, MSVC regression retained |
| Wide masked fallback | Exploratory control |
| Classic Independent128, Stripe32, Lite XOR64 | Rejected current versions |
| Classic Single64 | Exploratory control |
| Fixed64 all six domain IDs | Rejected current versions |
| Spatial Murmur128 and XXH128 | Architectural research; not novel mixers |

Next-wave lane-local registrations must have new versioned IDs for changed digest semantics, distinguish implementation IDs from algorithm IDs, use the fixture bridge for synthetic inputs, and be independently assessable. No shared registry edits without integration owner approval. No production dispatch, persisted digest or equality changes.

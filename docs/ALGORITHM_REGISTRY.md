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

# CyberSand integration research

Principal engine: https://github.com/techrote/cybersand

Initial inspected snapshot: 2e8d81dd9510657e537e52a6e9e493e9576bf89c. Re-discover live main and active work before implementing anything.

- [Native Sha256](https://github.com/techrote/cybersand/blob/2e8d81dd9510657e537e52a6e9e493e9576bf89c/native/include/cybersand/sha256.hpp): explicitly documented as off tick paths.
- [Persistent area storage](https://github.com/techrote/cybersand/blob/2e8d81dd9510657e537e52a6e9e493e9576bf89c/godot/native_extension/persistent_area_storage.cpp): Godot SHA-256 and hash_us counter; expected stage/target identities are authoritative publication checks, not disposable cache keys.
- [State/content semantics](https://github.com/techrote/cybersand/blob/2e8d81dd9510657e537e52a6e9e493e9576bf89c/docs/architecture/determinism-and-boundary-transfers.md): FNV-style byte mixer, distinct state/content coverage. The existing seed is not necessarily the standard FNV-1a basis.

## First study

Inventory call sites, frequency, bytes, width, serialization, threat model, correctness contracts and provenance. Profile actual workloads, including dirty/settled worlds, Workbench, save/publication, replay, object and actor updates; derive representative data from authorised engine fixtures. No personal user data in corpora.

Classify each call site: retain cryptographic identity; exact equality filter; internal versioned state/content fingerprint; random/spatial mixer with behaviour contract; incremental candidate; no measured opportunity. Prioritise FNV-style full scans and expensive speculative fingerprints. Preserve authoritative persistence and external provenance SHA-256 by default; investigate redundant hashing or accelerated implementations first. A change of random mixer may change worldgen/simulation behaviour even when hash statistics improve.

Pilot only as separate opt-in shadow comparison on a Draft/HOLD engine PR. Keep original digests and golden fixtures unchanged; check coverage rather than claiming full replay from partial state hash. Quantify total cost including invalidation, serialization, memory and verification. Owner Windows evaluation before merge; rollback switch required.

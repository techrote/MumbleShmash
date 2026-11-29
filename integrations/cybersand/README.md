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

## Foundation fixture bridge

`generate_workloads.py` produces source-shaped synthetic fragments only. `fixture_bridge.py` validates its index against `workloads-v1.json`, rechecks file SHA-256 plus both FNV witnesses, rejects stale/unindexed files and unsafe paths, and emits `MSH-FIXTURE-BRIDGE-V1`. The bridge permanently labels these inputs `synthetic-source-shaped` and `real_stream_capture=false`; candidate lanes must not relabel them as captured engine streams.

Example:

```sh
python integrations/cybersand/generate_workloads.py --out /tmp/msh-fixtures --side 16 --seed 42 --kind coord --kind physical-cell --pattern blank --pattern dense
python integrations/cybersand/fixture_bridge.py build --contract integrations/cybersand/workloads-v1.json --index /tmp/msh-fixtures/index.json --root /tmp/msh-fixtures --out /tmp/msh-fixtures-bridge.json
python integrations/cybersand/fixture_bridge.py verify --manifest /tmp/msh-fixtures-bridge.json --root /tmp/msh-fixtures
```

The shared benchmark and qualification drivers are intentionally not taught an engine-specific schema here. Classic/Lite, Wide/Silicon and Fixed/Spatial experiments should add lane-local adapters that consume the bridge manifest and raw case bytes, preserving generation/validation outside measured intervals. Any future shared ingestion API remains integration-owner controlled.

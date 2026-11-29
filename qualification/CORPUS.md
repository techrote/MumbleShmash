# Synthetic key corpus — msh-synthetic-v1

**Not an authoritative CyberSand format.** All data is generated deterministically by `corpus.py`. No personal, live or production data. The recipe uses SHA-256 of ASCII labels/counters for reproducible pseudorandom bytes, not a benchmark candidate, and Python's explicit little-endian struct formats. All record and key sizes are bytes.

## Interchange

Format ID `msh-keyset-bin-json-v1`: `keys.bin` contains concatenated exact bytes (no padding or implicit length prefix); `manifest.json` is UTF-8 ASCII JSON, sorted keys, compact separators, LF. Top-level fields: format, schema (recipe/domain version), synthetic, recipe_seed, hash_seeds, encoding, key_count, bytes, keys_sha256, records. Each record has id (zero-based consecutive), family, offset, length, relation (nullable group identifier), role (nullable). Empty records have length zero and may share offsets. No implicit host byte order. Hash the byte slice only; framing and domain tags inside a slice are part of the input. Verify SHA-256, record bounds, contiguous offsets, count, schema and metadata before consumption. `manifest.json` SHA-256 is also captured in reports.

Consumers may supply their own versioned recipe/schema using the same interchange, explicit encoding and provenance, distinct from this synthetic recipe. The current statistical evaluator deliberately refuses other schemas because its confirmatory sample design is specific to v1. Implement an explicit adapter/registry entry for new schemas rather than relabeling production data as synthetic. Benchmark consumers should not deduplicate workload repetitions or time encoding/corpus reads as hash execution; report measured versus synthetic populations separately.

## Recipe

| Family | Encoding and intent |
|---|---|
| coordinate-grid / adjacent / boundary | ASCII C, signed i32 x then y (LE two's complement). 64x64 grid; adjacent x pairs; swapped coordinates and signed boundaries. |
| cell-record | ASCII R, one byte payload width 8/16/32; u16 material, i16 temperature, u32 state, zero padding for wider records; one-bit mutations including padding, solid/zero payloads. |
| snapshot | ASCII A, u16 width and height (=8,8), row-major 64 records of u16 material/i16 temperature/u32 state. Gradient, blank, solid, sparse, clustered, dense, mirror, transpose, cyclic shift, reversal. |
| zero-lengths / cyclic / shared-prefix / random-lengths | Raw bytes at lengths 0..64 and 127/128/129, 255/256/257, 511/512/513, 4096. Zero bytes; 00 ff 55 aa pattern; nested pseudorandom prefix; per-length pseudorandom bytes. |
| sparse-bits | Raw lengths 8/16/32; exactly one bit set at each position. |
| repeated | Exact duplicate raw key repeated 128 times; determinism, not distinct collision count. |
| avalanche-bit0 | 4,096 disjoint pairs of 16 bytes, pseudorandom base with bit 0 clear, paired variant sets it. Pair membership and bit difference checked. |

Seeds 0, 1, 0xffffffff are applied to each original Murmur variant separately; standard unseeded FNV uses only 0. Seed comparisons never pool hashes into a single collision population. Repeated raw bytes across families remain explicit. Record field mutation in synthetic padding is intentional; it does not imply any real engine padding belongs in identity.

## Verification

`python qualification/corpus.py <out>` prints count, byte length and binary digest. `python qualification/test_corpus.py` checks byte-for-byte regeneration, tamper refusal, disjoint pairs, duplicate accounting and constant-output negative control. Cross-build CI compares both manifest and key digest. Do not modify a released recipe in place: increment schema and recipe seed, preserve old fixtures and reports.

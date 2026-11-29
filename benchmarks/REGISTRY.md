# Competitive baseline registry — MSH-001

Research-only adapters; no production API or license for new project code is assigned. Digest integer bytes are little endian (XXH3-128 low64 followed by high64); SHA-256 and BLAKE3 are standard digest byte order. Seed zero is fixed for seeded APIs; input generator seed is independent. Cross-width, checksum and crypto comparisons are contextual.

| ID | Width | Revision/license/acquisition | Semantics and limits |
|---|---:|---|---|
| murmur3-x86-32 | 32 | 07bb4de10a63e8cc2e1724865454eba635742383, original public-domain dedication, existing upstream files | u32 seed 0; native little endian, aligned only, legacy aliasing/object-model limitations; no sanitizer claim |
| murmur3-x86-128 | 128 | same | different algorithm, not compatible with x64-128 |
| murmur3-x64-128 | 128 | same | aligned only; u32 seed 0 |
| fnv1a-64 | 64 | standard FNV-1a (offset 14695981039346656037; prime 1099511628211), local benchmark adapter | not engine-equivalent unless independently confirmed |
| cybersand-fnv-style | 64 | CyberSand 2e8d81dd9510657e537e52a6e9e493e9576bf89c, independently verified native/src/world.cpp blob bfb31bea0bc5262a8e77ccbcddd4d2fd3a91047c, benchmark adapter | offset 1469598103934665603 (not standard FNV-1a), same multiplier; byte stream only, not whole-world state/content identity |
| crc32c-table | 32 | Castagnoli reversed polynomial 82f63b78, benchmark adapter | init/final xor ffffffff; software table, checksum |
| crc32c-sse42 | 32 | same | x86 CPUID SSE4.2 gating; explicit CRC intrinsics; bytewise parity check; non-x86 unavailable |
| xxh3-64 / xxh3-128 | 64 / 128 | xxHash v0.8.3 e626a72bc2321cd320e953a0ccf1584cad60f363, BSD-2-Clause, optional Git checkout | default secret, unseeded; header inline; compile-time vector configuration |
| rapidhash-64-fast | 64 | snapshot 1ae7842f59f25929a338e5a76e3fa350673e48e1, MIT, optional Git checkout | FAST default, u64 seed 0, default secret, not Micro/Nano or V1 |
| blake3-256 | 256 | BLAKE3 1.8.2 df610ddc3b93841ffc59a87e3da659a15910eb46, Apache-2.0 OR CC0-1.0, optional Git checkout | unkeyed, 32-byte output, upstream SIMD build and runtime auto; executed dispatch not verified |
| sha256-picosha2 | 256 | PicoSHA2 161cb3fc4170fa7a3eca9e582cebd27cc4d1fe29, MIT, optional Git checkout | portable C++ one-shot; may include buffer allocation/copy; not a tuned scalar SHA baseline |
| sha256-openssl-3.5.0 | 256 | OpenSSL 3.5.0 636dfadc70ce26f2473870570bfd9ec352806b1d, Apache-2.0, external exact version build | unkeyed; generic SHA256; runtime version checked; dispatch not verified |
| sha256-sha-ni-direct | 256 | SHA-Intrinsics d03795497f3e4576083fc2cd8fe0b924f24d0bb2, source header public-domain dedication by Jeffrey Walton (credits Intel and Sean Gulley/miTLS); externally obtained, not redistributed | Direct x86-64 block compressor, SHA+SSSE3+SSE4.1 CPUID required; benchmark padding wrapper; separate ISA object; known-answer and portable parity; Linux disassembly witness required for verification |
| harness-control | 0 | baseline-001 | no hashing, pointer/length return; illustrative loop/function-pointer overhead, not subtractable |

Sources: https://github.com/aappleby/smhasher/tree/07bb4de10a63e8cc2e1724865454eba635742383/src ; https://github.com/Cyan4973/xxHash/tree/e626a72bc2321cd320e953a0ccf1584cad60f363 ; https://github.com/Nicoshev/rapidhash/tree/1ae7842f59f25929a338e5a76e3fa350673e48e1 ; https://github.com/BLAKE3-team/BLAKE3/tree/df610ddc3b93841ffc59a87e3da659a15910eb46/c ; https://github.com/okdshin/PicoSHA2/tree/161cb3fc4170fa7a3eca9e582cebd27cc4d1fe29 ; https://github.com/openssl/openssl/tree/636dfadc70ce26f2473870570bfd9ec352806b1d ; https://github.com/noloader/SHA-Intrinsics/blob/d03795497f3e4576083fc2cd8fe0b924f24d0bb2/sha256-x86.c (blob 7f2c3bc9372b4f19f8167e9659fe2561f1d523c9).

No vendoring of third-party additions. deps.py explicitly fetches exact commit objects and verifies checkout identity and cleanliness. External OpenSSL requires owner-built pinned source; CMake and the runner check version but cannot prove external library origin, so capture build recipe, commit and library SHA-256 separately. Do not use this historical version as a security recommendation.

## Known-answer provenance

Murmur x86-32/x64-128 hello/empty from existing reference smoke; x86-128 hello recomputed from the pinned tail/fmix steps with unsigned modular arithmetic. FNV-1a hello/empty standard known vectors. CyberSand FNV byte-stream empty/hello and LE encoded sample independently computed from verified source constants in vectors.py; source evidence in evidence/2026-11-29-engine-fnv-and-shani.md. CRC32C empty and standard 123456789 check value e3069283. XXH3 empty/hello cross-checked via a separate installed xxHash 0.8.3 library (system build, not performance evidence). Rapid snapshot empty/hello independently derived using the published default secret and unsigned 128-bit multiplication; see vectors.py. BLAKE3 empty/abc published digest vectors; SHA-256 empty/abc standard digest vectors; added 56-byte standard abcdbc... and 64/1000 repeated-a independently verified with Python hashlib, plus direct SHA-NI/portable parity across lengths 0..512 and offsets. Byte order conversion explicit. KAT failures are fatal; missing optional baselines remain unavailable and have blank timing fields.

Pinned original blobs: MurmurHash3.cpp aa7982d3eef2d891098d46afb191be87f31a5a29 and MurmurHash3.h e1c6d34976c6a6bed2040fa10375d8603a916a12, checked against both live repository and upstream commit. 

The initial pinned-profile CI failed because the hand-transcribed XXH3-128 hello expected string did not encode the independently established integer words. See evidence/2026-11-29-kat-transcription.md for both failed artifacts, exact mismatch, independent verification and mechanical byte conversion. This is a correction to an incorrect test literal, not acceptance of the implementation under test as its own oracle.

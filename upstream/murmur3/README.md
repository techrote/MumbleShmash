# Pinned MurmurHash3 reference

Original author: Austin Appleby. The two source files contain the original public-domain dedication and are retained byte-for-byte.

Upstream: https://github.com/aappleby/smhasher/tree/07bb4de10a63e8cc2e1724865454eba635742383/src
Commit: 07bb4de10a63e8cc2e1724865454eba635742383

| File | Original Git blob SHA-1 |
|---|---|
| MurmurHash3.h | e1c6d34976c6a6bed2040fa10375d8603a916a12 |
| MurmurHash3.cpp | aa7982d3eef2d891098d46afb191be87f31a5a29 |

These are research baselines, not production APIs. The x86 and x64 variants are distinct algorithms. Original block loads assume native endianness/alignment and may have aliasing or other portability hazards; keep the original untouched, and separately qualify any portable adaptation. Do not silently patch the reference or claim sanitiser cleanliness of upstream code. The initial smoke test is little-endian only and exercises aligned storage and short inputs.

Derived algorithms belong outside this directory. Record parent algorithm, parent commit, changed mixing stages, digest version, and quality/performance trade-offs. Original attribution does not determine licensing of new project code.

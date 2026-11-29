# Independent engine mixer inspection and SHA-NI predecessor witness

## CyberSand source inspection (read-only)
Current live main at inspection: 2e8d81dd9510657e537e52a6e9e493e9576bf89c.
native/src/world.cpp Git blob bfb31bea0bc5262a8e77ccbcddd4d2fd3a91047c.
- https://github.com/techrote/cybersand/blob/2e8d81dd9510657e537e52a6e9e493e9576bf89c/native/src/world.cpp#L90-L104 : hash_byte XORs byte then multiplies by 1099511628211ULL; hash_integer converts to unsigned and emits low byte first for sizeof(Integer) bytes.
- https://github.com/techrote/cybersand/blob/2e8d81dd9510657e537e52a6e9e493e9576bf89c/native/src/world.cpp#L5259-L5266 : state_hash initializes 1469598103934665603ULL.
- https://github.com/techrote/cybersand/blob/2e8d81dd9510657e537e52a6e9e493e9576bf89c/native/src/world.cpp#L5357-L5365 : content_hash uses same initial basis.
Standard offset basis is 14695981039346656037; they are not interchangeable. The benchmark adapter reproduces the scalar mixer on supplied bytes only. It does not claim to reproduce world serialization, integer widths, sorting, allocation, traversal or semantic identity. No changes to engine or the archaeology branch. #6 PR #10 appeared during this mission; its source inventory and future fixtures remain independent, not consumed from an unfinished branch.
Independent Python modular arithmetic outputs (LE bytes): empty 83039d73b00f6514; hello a1c71e13150d5a00; sample 78563412ff0000 -> 04d34ab9431b75ef. KAT includes the sample bytes, including zeros. This is an engine-byte-mixer baseline, not an engine benchmark.

## Direct SHA-NI predecessor qualification
Application 7f8c84e4097bf67ff43e5d9caf278784e1d63e1e.
Run https://github.com/techrote/MumbleShmash/actions/runs/46280392041 — 5/5 PASS.
Linux pinned artifact https://github.com/techrote/MumbleShmash/actions/runs/46280392041/artifacts/15317671763
SHA-256 8d813e446a9e2587ad4958a3a104049031394db894d578e03c9966c730e76cee (downloaded and verified).
Windows pinned artifact https://github.com/techrote/MumbleShmash/actions/runs/46280392041/artifacts/15318076085
SHA-256 3e7b0cd878ab92d0469b28c58c7bdc9cb8cbb8ccb81017c04c8452e48b9e699c (downloaded and verified).
Linux hosted Intel Xeon Platinum 8573C and Windows hosted AMD EPYC 9V74 both reported required CPUID flags, passed SHA KAT and portable parity, and produced instruction evidence. Linux objdump disassembled the exact executable's sha256_process_x86 function; Windows llvm-objdump disassembled the linked sha256-x86.obj. Both found SHA256RNDS2, SHA256MSG1, SHA256MSG2. Every invocation reaches the direct compressor (even empty input via padding), not generic library dispatch. This is not proof of owner support or an OpenSSL acceleration claim.
Linux quick raw and regenerated summary in bench-quick-evidence/ inside artifact. Illustrative 4,096-byte sequential 8 MiB working set: PicoSHA2 median 21,492.073 ns/hash (0.191 GB/s); direct SHA-NI 2,486.767 ns/hash (1.647 GB/s). These are one hosted machine, two different implementation designs, not isolated hardware speedup nor an engine prediction. 128 MiB full profile remains for owner evaluation.

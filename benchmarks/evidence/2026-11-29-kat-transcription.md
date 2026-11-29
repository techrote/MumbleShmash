# Retained negative result — XXH3-128 hello KAT transcription

Head: 618bf0b7b656c3195e9214314ee0c12ad6d51d53.
Run: https://github.com/techrote/MumbleShmash/actions/runs/46279780032
Linux, Windows, macOS offline smoke passed. Both Linux and Windows pinned-dependency builds passed compilation and acquisition, but failed KAT before any raw timing.
The exact stderr in both artifacts:

    xxh3-128 KAT hello: 1838525eaacf79c77f3e1b07adc1e9b5 != 1838525eaacf79c77f3e1bd01a1c9eb5

Failure artifact links and ZIP SHA-256 (downloaded and verified):
- https://github.com/techrote/MumbleShmash/actions/runs/46279780032/artifacts/15317462549 — acacbc77aaf2d5946484f8f4ec26e1cecd88cf0fa017041ef0e1ff873c6f369a
- https://github.com/techrote/MumbleShmash/actions/runs/46279780032/artifacts/15316834516 — 748209cb949635f2987f71e18548433993f7481c96e997826433f44ea61b0ca2

Independent oracle: chat's separate Debian container installed libxxhash.so.0 (XXH_versionNumber = 803), not the CI adapter or its output. Its installed /usr/include/xxhash.h Git blob = 78fc2e8dbf6db809650fbb59762c5566a71677ca, identical to pinned upstream v0.8.3 header. The independently returned integer words were already inspected before the failed run, but the high word was incorrectly transcribed into the expected LE bytes. Replayed independently after the failure:

    import ctypes, struct
    x = ctypes.CDLL("libxxhash.so.0")
    class H(ctypes.Structure):
        _fields_=[("lo",ctypes.c_uint64),("hi",ctypes.c_uint64)]
    x.XXH_versionNumber.restype=ctypes.c_uint
    x.XXH3_128bits.argtypes=[ctypes.c_void_p,ctypes.c_size_t]
    x.XXH3_128bits.restype=H
    h=x.XXH3_128bits(b"hello",5)
    print(x.XXH_versionNumber(),hex(h.lo),hex(h.hi),struct.pack("<QQ",h.lo,h.hi).hex())

Output: 803 0xc779cfaa5e523818 0xb5e9c1ad071b3e7f 1838525eaacf79c77f3e1b07adc1e9b5

Correcting the encoding of a separately measured known value is justified by that witness; not changing a test to accept arbitrary output. Original failure retained; no timing from either failed case. vectors.py now encodes the known integer words mechanically. Re-run the entire exact-head matrix and retain subsequent failures.

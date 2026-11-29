#!/usr/bin/env python3
"""MSH-CS-WORKLOAD-V1: synthetic fragments, never CyberSand saves or digests."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

SOURCE = '2e8d81dd9510657e537e52a6e9e493e9576bf89c'
SCHEMA = 'MSH-CS-WORKLOAD-V1'
MASK = (1 << 64) - 1
LEGACY = 1469598103934665603
STANDARD = 14695981039346656037
PRIME = 1099511628211
FORMATS = {
    'coord': '<qq', 'state-cell': '<HHBBh', 'content-cell': '<qqHHBh',
    'physical-cell': '<qqHHBBhHhI', 'quiescent-cell': '<qqHHBhHhI',
    'inertial-cell': '<qqHHBBhHhIhhbb', 'setup-cell': '<qqBHBh',
    'material-i32': '<i', 'generated-material': '<B',
}
WIDTHS = {'coord': 16, 'state-cell': 8, 'content-cell': 23, 'physical-cell': 32,
          'quiescent-cell': 31, 'inertial-cell': 38, 'setup-cell': 22,
          'material-i32': 4, 'generated-material': 1}
PATTERNS = ('blank', 'solid', 'striped', 'sparse', 'dense', 'mirror', 'thermal', 'swap')


def words(seed):
    # Explicit reproducible unsigned arithmetic, not engine RNG.
    state = seed & MASK
    while True:
        state = (state * 6364136223846793005 + 1442695040888963407) & MASK
        yield state ^ (state >> 32)


def fnv(data, seed=LEGACY):
    for byte in data:
        seed = ((seed ^ byte) * PRIME) & MASK
    return seed


def records(kind, pattern, side, seed):
    rng = words(seed)
    for y in range(side):
        for x in range(side):
            i = y * side + x
            w = next(rng)
            px, py = x - side // 2, y - side // 2
            if pattern == 'blank':
                m = 0
            elif pattern == 'solid':
                m = 1
            elif pattern == 'striped':
                m = 1 + ((x // 8) % 2)
            elif pattern == 'sparse':
                m = 1 if w % 100 == 0 else 0
            elif pattern == 'dense':
                m = 1 + w % 2 if w % 10 else 0
            elif pattern == 'mirror':
                m = 1 + (min(x, side - 1 - x) // 8 + y // 8) % 2
            elif pattern == 'thermal':
                m = 0
            elif pattern == 'swap':
                m = 1 if i == 1 else 2 if i == 0 else 0
            else:
                raise ValueError(pattern)
            a = (w >> 12) & 255 if m and pattern == 'dense' else 0
            b = (w >> 20) & 255 if m and pattern == 'dense' else 0
            e = (w >> 28) & 255 if m and pattern == 'dense' else 0
            t = 200 + (1 if pattern == 'thermal' and i % 17 == 0 else 0)
            # All records are fragment-shaped synthetic keys. Default omission
            # is intentionally NOT applied: blank keys are useful stress cases.
            fields = {
                'coord': (px, py), 'state-cell': (m, a, b, e, t),
                'content-cell': (px, py, m, a, b, t),
                'physical-cell': (px, py, m, a, b, e, t, 0, 0, 0),
                'quiescent-cell': (px, py, m, a, b, t, 0, 0, 0),
                'inertial-cell': (px, py, m, a, b, e, t, 0, 0, 0, 0, 0, 0, 0),
                'setup-cell': (px, py, m, a, b, t),
                'material-i32': (m,), 'generated-material': (m,),
            }
            yield struct.pack(FORMATS[kind], *fields[kind])


def write_case(out, kind, pattern, side, seed):
    name = f'{kind}-{pattern}.bin'
    sha = hashlib.sha256()
    old = LEGACY
    standard = STANDARD
    size = 0
    with (out / name).open('wb') as file:
        for record in records(kind, pattern, side, seed):
            file.write(record)
            sha.update(record)
            old = fnv(record, old)
            standard = fnv(record, standard)
            size += len(record)
    return {'file': name, 'kind': kind, 'pattern': pattern, 'side': side,
            'record_bytes': WIDTHS[kind], 'records': side * side, 'bytes': size,
            'sha256': sha.hexdigest(), 'legacy_fnv64_hex': f'{old:016x}',
            'standard_fnv64_hex': f'{standard:016x}'}


def generate(out, side, seed, kinds, patterns):
    out.mkdir(parents=True, exist_ok=True)
    entries = [write_case(out, k, p, side, seed) for k in kinds for p in patterns]
    result = {'schema': SCHEMA, 'source': SOURCE, 'synthetic': True,
              'seed': seed, 'cases': entries}
    (out / 'index.json').write_bytes((json.dumps(result, sort_keys=True, indent=2) + '\n').encode('ascii'))
    return result


def selftest():
    from tempfile import TemporaryDirectory
    for k, fmt in FORMATS.items():
        assert struct.calcsize(fmt) == WIDTHS[k], k
    assert fnv(b'', LEGACY) == 1469598103934665603
    assert fnv(b'hello', STANDARD) == 0xa430d84680aabd0b
    assert fnv(b'hello', LEGACY) == 0x005a0d15131ec7a1
    assert next(records('coord', 'blank', 16, 1)).hex() == 'f8fffffffffffffff8ffffffffffffff'
    with TemporaryDirectory() as tmp:
        a, b = Path(tmp) / 'a', Path(tmp) / 'b'
        ia = generate(a, 16, 42, FORMATS, PATTERNS)
        ib = generate(b, 16, 42, FORMATS, PATTERNS)
        assert ia == ib and (a / 'index.json').read_bytes() == (b / 'index.json').read_bytes()
        for entry in ia['cases']:
            data = (a / entry['file']).read_bytes()
            assert data == (b / entry['file']).read_bytes()
            assert len(data) == entry['bytes'] == entry['records'] * entry['record_bytes']
            assert hashlib.sha256(data).hexdigest() == entry['sha256']
            assert f'{fnv(data):016x}' == entry['legacy_fnv64_hex']
            assert f'{fnv(data, STANDARD):016x}' == entry['standard_fnv64_hex']
        assert list(records('state-cell', 'dense', 16, 42)) != list(records('state-cell', 'dense', 16, 43))
        assert list(records('content-cell', 'thermal', 16, 42)) != list(records('content-cell', 'blank', 16, 42))
    print('PASS: 72 synthetic cases regenerated, widths and digest controls checked')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path)
    parser.add_argument('--side', type=int, default=128, choices=(16, 32, 64, 128, 256, 512, 1024, 2048))
    parser.add_argument('--seed', type=int, default=42)
    parser.add_argument('--kind', choices=tuple(FORMATS), action='append')
    parser.add_argument('--pattern', choices=PATTERNS, action='append')
    parser.add_argument('--selftest', action='store_true')
    args = parser.parse_args()
    if args.selftest:
        selftest()
    if args.out:
        if not 0 <= args.seed <= MASK:
            parser.error('seed must fit u64')
        generate(args.out, args.side, args.seed, list(dict.fromkeys(args.kind or FORMATS)),
                 list(dict.fromkeys(args.pattern or PATTERNS)))
    if not args.selftest and not args.out:
        parser.error('choose --out or --selftest')


if __name__ == '__main__':
    main()

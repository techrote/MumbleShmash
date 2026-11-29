#!/usr/bin/env python3
"""Validate MSH-CS-WORKLOAD-V1 generated fixtures and emit a lane-neutral manifest."""
import argparse
import hashlib
import json
from pathlib import Path

CONTRACT_SCHEMA = "MSH-CS-WORKLOAD-V1"
BRIDGE_SCHEMA = "MSH-FIXTURE-BRIDGE-V1"
LEGACY = 1469598103934665603
STANDARD = 14695981039346656037
PRIME = 1099511628211
MASK = (1 << 64) - 1

def read_json(path):
    return json.loads(Path(path).read_text(encoding="utf-8"))

def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()

def fnv(data, seed):
    h = seed
    for byte in data:
        h = ((h ^ byte) * PRIME) & MASK
    return h

def _safe_case_path(root, name):
    rel = Path(name)
    if rel.is_absolute() or len(rel.parts) != 1 or rel.name != name or name in ("", ".", ".."):
        raise ValueError(f"unsafe fixture path: {name!r}")
    return Path(root) / rel

def validate(contract_path, index_path, root):
    contract_path, index_path, root = map(Path, (contract_path, index_path, root))
    contract_bytes = contract_path.read_bytes()
    index_bytes = index_path.read_bytes()
    contract = json.loads(contract_bytes)
    index = json.loads(index_bytes)

    if contract.get("schema") != CONTRACT_SCHEMA:
        raise ValueError("unsupported workload contract schema")
    if index.get("schema") != CONTRACT_SCHEMA:
        raise ValueError("unsupported generated fixture schema")
    if index.get("source") != contract.get("source"):
        raise ValueError("generated fixture source does not match contract")
    if index.get("synthetic") is not True:
        raise ValueError("only explicitly synthetic source-shaped fixtures are admitted")

    widths = {r["kind"]: r["width"] for r in contract.get("records", [])}
    patterns = set(contract.get("synthetic", {}).get("patterns", []))
    sides = set(contract.get("synthetic", {}).get("side_options", []))
    if not widths or not patterns or not sides:
        raise ValueError("incomplete workload contract")

    cases = []
    seen_ids, seen_files = set(), set()
    for case in index.get("cases", []):
        kind, pattern = case.get("kind"), case.get("pattern")
        ident = f"{kind}/{pattern}"
        if ident in seen_ids:
            raise ValueError(f"duplicate fixture identity: {ident}")
        seen_ids.add(ident)
        if kind not in widths or pattern not in patterns:
            raise ValueError(f"fixture outside contract: {ident}")
        if case.get("side") not in sides:
            raise ValueError(f"unsupported side for {ident}")
        if case.get("record_bytes") != widths[kind]:
            raise ValueError(f"record width mismatch for {ident}")
        if case.get("records") != case["side"] * case["side"]:
            raise ValueError(f"record count mismatch for {ident}")
        if case.get("bytes") != case["records"] * case["record_bytes"]:
            raise ValueError(f"byte count mismatch for {ident}")

        name = case.get("file")
        path = _safe_case_path(root, name)
        if name in seen_files:
            raise ValueError(f"duplicate fixture file: {name}")
        seen_files.add(name)
        if not path.is_file():
            raise ValueError(f"missing fixture file: {name}")
        data = path.read_bytes()
        if len(data) != case["bytes"]:
            raise ValueError(f"fixture size mismatch: {name}")
        if sha256_bytes(data) != case.get("sha256"):
            raise ValueError(f"fixture SHA-256 mismatch: {name}")
        if f"{fnv(data, LEGACY):016x}" != case.get("legacy_fnv64_hex"):
            raise ValueError(f"legacy FNV witness mismatch: {name}")
        if f"{fnv(data, STANDARD):016x}" != case.get("standard_fnv64_hex"):
            raise ValueError(f"standard FNV witness mismatch: {name}")
        cases.append({
            "id": ident,
            "file": name,
            "kind": kind,
            "pattern": pattern,
            "record_bytes": case["record_bytes"],
            "records": case["records"],
            "bytes": case["bytes"],
            "sha256": case["sha256"],
            "legacy_fnv64_hex": case["legacy_fnv64_hex"],
            "standard_fnv64_hex": case["standard_fnv64_hex"],
        })

    if not cases:
        raise ValueError("fixture index contains no cases")
    extras = sorted(p.name for p in root.glob("*.bin") if p.name not in seen_files)
    if extras:
        raise ValueError("unindexed fixture files present: " + ", ".join(extras))

    return {
        "schema": BRIDGE_SCHEMA,
        "source_label": "synthetic-source-shaped",
        "real_stream_capture": False,
        "source": contract["source"],
        "workload_contract_schema": contract["schema"],
        "workload_contract_sha256": sha256_bytes(contract_bytes),
        "fixture_index_sha256": sha256_bytes(index_bytes),
        "generator_seed": index.get("seed"),
        "timing_boundary": "fixture generation/validation is outside candidate timing",
        "cases": cases,
    }

def write_manifest(manifest, out):
    Path(out).write_text(json.dumps(manifest, sort_keys=True, indent=2) + "\n", encoding="utf-8")

def verify_manifest(manifest_path, root):
    root = Path(root)
    manifest = read_json(manifest_path)
    if manifest.get("schema") != BRIDGE_SCHEMA:
        raise ValueError("unsupported bridge manifest schema")
    if manifest.get("source_label") != "synthetic-source-shaped" or manifest.get("real_stream_capture") is not False:
        raise ValueError("fixture provenance label changed")
    seen = set()
    for case in manifest.get("cases", []):
        ident = case.get("id")
        if ident in seen:
            raise ValueError(f"duplicate bridge case: {ident}")
        seen.add(ident)
        path = _safe_case_path(root, case.get("file"))
        if not path.is_file():
            raise ValueError(f"missing bridge fixture: {case.get('file')}")
        data = path.read_bytes()
        if len(data) != case.get("bytes") or sha256_bytes(data) != case.get("sha256"):
            raise ValueError(f"bridge fixture integrity mismatch: {case.get('file')}")
    if not seen:
        raise ValueError("bridge manifest contains no cases")
    return manifest

def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="command", required=True)
    b = sub.add_parser("build")
    b.add_argument("--contract", required=True, type=Path)
    b.add_argument("--index", required=True, type=Path)
    b.add_argument("--root", required=True, type=Path)
    b.add_argument("--out", required=True, type=Path)
    v = sub.add_parser("verify")
    v.add_argument("--manifest", required=True, type=Path)
    v.add_argument("--root", required=True, type=Path)
    a = p.parse_args()
    if a.command == "build":
        manifest = validate(a.contract, a.index, a.root)
        write_manifest(manifest, a.out)
        print(a.out)
    else:
        manifest = verify_manifest(a.manifest, a.root)
        print(f"PASS: {len(manifest['cases'])} fixture cases")
if __name__ == "__main__":
    main()

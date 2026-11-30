"""Offline SPATIAL-003 research replay. Synthetic evidence ONLY.
No native producer, no engine import, no cache, no authority or admission.
"""
import argparse
import copy
import hashlib
import json
import os
import re
import tempfile
from pathlib import Path

SCHEMA = "msh-cs-physical-v2-synthetic-capture-v1"
ENGINE = "87fe0b7aa5d79bf5ed9c74c05d07816faf578bf1"
TREE = "ccc9e4e6508948ca52d28d409bf61fd58b17a127"
DOMAIN = b"cybersand-physical-state"
OFFSET = 1469598103934665603
PRIME = 1099511628211
MASK = (1 << 64) - 1
MAX_TRACE = 16 * 1024 * 1024
MAX_STREAM = 4 * 1024 * 1024
MAX_CHECKPOINTS = 32
MAX_CHUNKS = 64
MAX_CELLS = 65536
MAX_EVENTS = 8192
MODE_KEYS = ("pressure", "wave", "inertial", "signed_vertical", "ballistic",
             "effective_audition", "external_body", "external_actor",
             "projected", "unknown_extension", "clipped_halo")
CONFIG_FIELDS = (
    ("chunk_size", 4, True), ("backend", 1, False),
    ("sleep_after_quiet_ticks", 4, False), ("ambient_temperature", 2, True),
    ("activity_block_size", 4, True), ("scheduling_core_size", 4, True),
    ("maximum_rule_radius", 4, True), ("maximum_explosion_radius", 4, True),
    ("disable_powder_exchange_targets", 1, False), ("mercury_viscosity", 2, True),
    ("downward_support_cells", 1, False), ("side_support_cells", 1, False),
    ("mercury_exchange_period", 4, False), ("water_version", 1, False),
    ("mass_bits", 1, False), ("coherence_ticks", 1, False), ("rest_policy", 1, False),
    ("transport_configured", 1, False), ("surface_adhesion", 1, False),
)
Q_COUNTS = (("kinds", 6, True), ("pair_rules", 56, True), ("pair_events", 56, False),
            ("kernel_rules", 19, True), ("material_cells", 256, False),
            ("prepared_material_cells", 256, False))
SEED_DIGESTS = ("original_setup_identity", "prepared_setup_identity",
                "original_payload_digest", "prepared_payload_digest")
SEED_COUNTS = ("baseline_water", "normalization_produced", "normalization_consumed",
               "expected_final_water")
CELL_FIELDS = (("material", 2, False), ("state_a", 2, False), ("state_b", 1, False),
               ("epoch", 1, False), ("temperature", 2, True),
               ("overfill", 2, False), ("flow", 2, True), ("gas", 4, False))

class Refusal(ValueError):
    pass

def require(condition, reason):
    if not condition:
        raise Refusal(reason)

def fields(obj, names):
    require(type(obj) is dict and set(obj) == set(names), "unknown/missing fields")
    return obj

def integer(n, size, signed=False):
    require(type(n) is int, "integer required")
    low = -(1 << (size * 8 - 1)) if signed else 0
    high = (1 << (size * 8 - int(signed))) - 1
    require(low <= n <= high, "integer width")
    return n.to_bytes(size, "little", signed=signed)

def flag(v):
    require(type(v) is bool, "boolean required")
    return bytes([int(v)])

def hex_bytes(value, length=None, limit=MAX_STREAM):
    require(type(value) is str and len(value) <= 2 * limit
            and len(value) % 2 == 0 and re.fullmatch(r"[0-9a-f]*", value) is not None,
            "invalid hex bytes")
    result = bytes.fromhex(value)
    require(length is None or len(result) == length, "hex width")
    return result

def fnv(data):
    h = OFFSET
    for byte in data:
        h = ((h ^ byte) * PRIME) & MASK
    return h

def digest(data):
    return hashlib.sha256(data).hexdigest()

def canon(value):
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=True,
                      allow_nan=False).encode("ascii")

def quantity_bytes(q):
    fields(q, ("schema_version", "mass_bits", "baseline_water", "water_visible",
               "water_overfill", "water_ballistic", "construction") +
           tuple(k for k, _, _ in Q_COUNTS))
    require(type(q["schema_version"]) is int and q["schema_version"] == 1
            and type(q["water_ballistic"]) is int and q["water_ballistic"] == 0,
            "unsupported quantity schema")
    out = bytearray(integer(q["schema_version"], 2) + integer(q["mass_bits"], 1))
    require(3 <= q["mass_bits"] <= 8, "mass bits")
    for k in ("baseline_water", "water_visible", "water_overfill"):
        out += integer(q[k], 8)
    for name, count, flow in Q_COUNTS:
        seq = q[name]
        require(type(seq) is list and len(seq) == count, "quantity array shape")
        for item in seq:
            if flow:
                fields(item, ("produced", "consumed"))
                out += integer(item["produced"], 8) + integer(item["consumed"], 8)
            else:
                out += integer(item, 8)
    s = q["construction"]
    out += flag(s is not None)
    if s is not None:
        fields(s, ("mass_bits", "normalization_receipt_digest") + SEED_COUNTS + SEED_DIGESTS)
        out += integer(s["mass_bits"], 1)
        require(s["mass_bits"] == q["mass_bits"], "construction mass bits")
        for k in SEED_COUNTS:
            out += integer(s[k], 8)
        for k in SEED_DIGESTS:
            out += hex_bytes(s[k], 32)
        receipt = s["normalization_receipt_digest"]
        out += flag(receipt is not None)
        if receipt is not None:
            out += hex_bytes(receipt, 32)
        else:
            require(s["normalization_produced"] == s["normalization_consumed"] == 0
                    and s["original_setup_identity"] == s["prepared_setup_identity"]
                    and s["original_payload_digest"] == s["prepared_payload_digest"],
                    "unbound normalization")
        lhs = s["baseline_water"] + s["normalization_produced"]
        rhs = s["expected_final_water"] + s["normalization_consumed"]
        require(lhs == rhs and lhs <= MASK, "normalization does not close")
    return out

def coordinate(key):
    require(type(key) is str and len(key) <= 42
            and re.fullmatch(r"-?(0|[1-9]\d*),-?(0|[1-9]\d*)", key) is not None, "chunk coordinate syntax")
    x, y = map(int, key.split(","))
    require(key == f"{x},{y}", "noncanonical coordinate")
    integer(x, 8, True)
    integer(y, 8, True)
    return x, y

def index(key, bound):
    require(type(key) is str and len(key) <= 5 and re.fullmatch(r"0|[1-9]\d*", key) is not None,
            "index syntax")
    i = int(key)
    require(i < bound, "index out of range")
    return i

def extent_value(v):
    require(type(v) is list and len(v) == 4, "extent shape")
    for n in v:
        integer(n, 8, True)
    x0, y0, x1, y1 = v
    require(x0 <= x1 and y0 <= y1 and (x1-x0+1)*(y1-y0+1) <= MAX_CHUNKS, "extent limit")
    for n in v:
        integer(n * 128, 8, True)
        integer(n * 128 + 127, 8, True)
    return x0, y0, x1, y1

def encode(s):
    fields(s, ("modes", "quantity", "clock", "regions", "config", "extent",
               "pending_explosions", "occupied_masks", "chunks"))
    flags = fields(s["modes"], MODE_KEYS)
    require(all(v is False for v in flags.values()), "unsupported mode")
    require(s["pending_explosions"] == [] and s["occupied_masks"] == [], "unsupported events/masks")
    x0, y0, x1, y1 = extent_value(s["extent"])
    q, clock, cfg = s["quantity"], s["clock"], s["config"]
    fields(clock, ("tick_index", "completed_tick_index", "tick_failed", "update_epoch", "in_progress"))
    require(clock["tick_failed"] is False and clock["in_progress"] is False
            and clock["tick_index"] == clock["completed_tick_index"], "not a healthy completed boundary")
    out = bytearray(DOMAIN + integer(2, 4))
    out += quantity_bytes(q)
    out += integer(clock["tick_index"], 8) + integer(clock["completed_tick_index"], 8)
    out += flag(clock["tick_failed"]) + integer(clock["update_epoch"], 1)
    regions = fields(s["regions"], ("selected", "applied"))
    for key in ("selected", "applied"):
        r = regions[key]
        out += flag(r is not None)
        if r is not None:
            require(type(r) is list and len(r) == 4, "region shape")
            for n in r:
                out += integer(n, 8, True)
            require(r[0] <= r[2] and r[1] <= r[3], "region order")
    fields(cfg, tuple(k for k, _, _ in CONFIG_FIELDS) + ("policy_hash", "policy_profile"))
    require(cfg["policy_profile"] == "SYNTHETIC_UNVERIFIED" and
            cfg["chunk_size"] == 128 and cfg["activity_block_size"] == 32 and
            cfg["scheduling_core_size"] == 64 and cfg["backend"] in (0, 1) and
            cfg["transport_configured"] == 0 and cfg["water_version"] == 1 and
            cfg["rest_policy"] == 0 and cfg["mass_bits"] == q["mass_bits"] and
            0 <= cfg["coherence_ticks"] <= 12 and
            cfg["surface_adhesion"] in (0, 1) and cfg["disable_powder_exchange_targets"] in (0, 1),
            "unsupported config")
    for name, size, signed in CONFIG_FIELDS:
        out += integer(cfg[name], size, signed)
    out += hex_bytes(cfg["policy_hash"], 32)
    # Source emits the pressure-presence flag and both u64 counts even when excluded.
    out += b"\x00" + integer(0, 8) + integer(0, 8)
    chunks = s["chunks"]
    require(type(chunks) is dict and len(chunks) <= MAX_CHUNKS, "chunk limit")
    cell_count = 0
    for xy, key in sorted((coordinate(key), key) for key in chunks):
        x, y = xy
        require(x0 <= x <= x1 and y0 <= y <= y1, "chunk outside extent")
        chunk = fields(chunks[key], ("activity", "cells"))
        activity, cells = chunk["activity"], chunk["cells"]
        require(type(activity) is dict and len(activity) <= 16, "activity shape")
        require(type(cells) is dict and len(cells) <= 16384, "cell shape")
        cell_count += len(cells)
        require(cell_count <= MAX_CELLS, "cell limit")
        coords = integer(x, 8, True) + integer(y, 8, True)
        for i, k in sorted((index(k, 16), k) for k in activity):
            a = fields(activity[k], ("active", "quiet_ticks", "next_interaction_tick"))
            active = flag(a["active"])
            quiet = integer(a["quiet_ticks"], 4)
            deadline = integer(a["next_interaction_tick"], 8)
            if a["active"] or a["next_interaction_tick"]:
                out += coords + integer(i, 8) + active + (quiet if a["active"] else b"\0"*4) + deadline
        for i, k in sorted((index(k, 16384), k) for k in cells):
            c = fields(cells[k], tuple(f for f, _, _ in CELL_FIELDS))
            encoded = {f: integer(c[f], size, signed) for f, size, signed in CELL_FIELDS}
            require(0 <= c["material"] <= 131 and c["material"] != 10
                    and c["overfill"] == c["flow"] == c["gas"] == 0, "invalid material/sidecar")
            if c["material"] == 0 and c["temperature"] == cfg["ambient_temperature"]:
                continue
            out += integer(x * 128 + i % 128, 8, True)
            out += integer(y * 128 + i // 128, 8, True)
            for name, _, _ in CELL_FIELDS:
                out += b"\0" if name == "epoch" and c["material"] == 0 else encoded[name]
        require(len(out) <= MAX_STREAM, "stream limit")
    return bytes(out)

def observation(s, witness):
    fields(witness, ("raw_hex", "observed_fnv", "per_byte_oracle_fnv", "raw_sha256"))
    raw = hex_bytes(witness["raw_hex"])
    actual = encode(s)
    require(actual == raw, "exact byte mismatch")
    original = integer(witness["observed_fnv"], 8)
    oracle = integer(witness["per_byte_oracle_fnv"], 8)
    computed = integer(fnv(actual), 8)
    require(computed == original == oracle and digest(raw) == witness["raw_sha256"],
            "digest/oracle/custody mismatch")
    return {"bytes": len(actual), "fnv": int.from_bytes(computed, "little"), "sha256": digest(actual)}

def wrapped(value):
    require(type(value) is dict and type(value.get("present")) is bool, "presence wrapper")
    fields(value, ("present", "value") if value["present"] else ("present",))
    return value["present"], value.get("value")

def apply_event(state, event):
    path = event["path"]
    require(type(path) is list and 1 <= len(path) <= 8
            and all(type(p) is str and 1 <= len(p) <= 64 for p in path), "event path")
    parent = state
    for p in path[:-1]:
        require(type(parent) is dict and p in parent, "missing parent")
        parent = parent[p]
    require(type(parent) is dict, "only named map updates, arrays replaced whole")
    key = path[-1]
    old_present, old = wrapped(event["old"])
    new_present, new = wrapped(event["new"])
    require((key in parent) == old_present and
            (not old_present or canon(parent[key]) == canon(old)), "stale old value")
    require(old_present != new_present or (old_present and canon(old) != canon(new)), "no-op/duplicate event")
    if new_present:
        parent[key] = copy.deepcopy(new)
    else:
        del parent[key]

def verify(trace):
    fields(trace, ("schema", "evidence_kind", "engine_commit", "engine_tree", "scope",
                   "initial", "checkpoints"))
    require(trace["schema"] == SCHEMA and trace["evidence_kind"] == "SYNTHETIC"
            and trace["engine_commit"] == ENGINE and trace["engine_tree"] == TREE
            and trace["scope"] == "unprojected-v2-no-host-no-sidecars",
            "native or unsupported evidence refused")
    first = fields(trace["initial"], ("owner", "generation", "state", "witness"))
    owner = first["owner"]
    require(type(owner) is str and 1 <= len(owner) <= 64 and first["generation"] == 1
            and type(first["generation"]) is int, "initial owner")
    state = copy.deepcopy(first["state"])
    receipts = [observation(state, first["witness"])]
    generation = 1
    seen_owners = {owner}
    sequence = 0
    checkpoints = trace["checkpoints"]
    require(type(checkpoints) is list and len(checkpoints) <= MAX_CHECKPOINTS, "checkpoint limit")
    total_events = 0
    for tx, cp in enumerate(checkpoints, 1):
        fields(cp, ("fence", "events", "independent_order", "after", "witness"))
        fence = fields(cp["fence"], ("owner", "generation", "transaction", "begin_seq",
                                    "end_seq", "completed_tick", "complete", "outcome"))
        for name in ("generation", "transaction", "begin_seq", "end_seq", "completed_tick"):
            integer(fence[name], 8)
        require(fence["complete"] is True and fence["transaction"] == tx
                and fence["begin_seq"] == sequence, "incomplete/stale fence")
        events = cp["events"]
        require(type(events) is list and total_events + len(events) <= MAX_EVENTS, "event limit")
        total_events += len(events)
        require(fence["end_seq"] == sequence + len(events), "event count/fence mismatch")
        outcome = fence["outcome"]
        after = cp["after"]
        # Validate the independent observation before applying any event; never publish partial state.
        row = observation(after, cp["witness"])
        require(fence["completed_tick"] == after["clock"]["completed_tick_index"], "completed tick mismatch")
        if outcome == "replace":
            require(not events and cp["independent_order"] == [] and
                    type(fence["owner"]) is str and 1 <= len(fence["owner"]) <= 64
                    and fence["owner"] not in seen_owners and fence["generation"] == generation+1,
                    "owner replacement must invalidate fully")
            owner, generation = fence["owner"], fence["generation"]
            seen_owners.add(owner)
            state = copy.deepcopy(after)
        else:
            require(fence["owner"] == owner and fence["generation"] == generation,
                    "stale owner/generation")
            require(after["clock"]["completed_tick_index"] >= state["clock"]["completed_tick_index"],
                    "clock regressed")
            require(outcome in ("commit", "refuse", "abort", "rollback"), "unknown outcome")
            if outcome != "commit":
                require(not events and cp["independent_order"] == [] and canon(after) == canon(state),
                        "noncommit changed state")
            else:
                require(type(cp["independent_order"]) is list and
                        len(cp["independent_order"]) == len(events), "missing order witness")
                trial = copy.deepcopy(state)
                for ordinal, event in enumerate(events):
                    fields(event, ("owner", "generation", "transaction", "seq", "path", "old", "new"))
                    for name in ("generation", "transaction", "seq"):
                        integer(event[name], 8)
                    require(event["owner"] == owner and event["generation"] == generation
                            and event["transaction"] == tx and event["seq"] == sequence+ordinal,
                            "missing/duplicate/reordered/stale event")
                    require(cp["independent_order"][ordinal] == event["path"], "order witness mismatch")
                    apply_event(trial, event)
                require(canon(trial) == canon(after), "logical replay mismatch")
                # Re-encode from replay, not a cached digest and not the witness state.
                require(observation(trial, cp["witness"]) == row, "replay stream mismatch")
                state = trial
        sequence = fence["end_seq"]
        receipts.append(row)
    return {"schema": SCHEMA, "evidence_kind": "SYNTHETIC", "native_capture": "NOT_RUN",
            "native_mutation_completeness": "NOT_RUN", "checkpoints": receipts,
            "events": total_events, "trace_canonical_sha256": digest(canon(trace))}

def reject_duplicates(items):
    result = {}
    for key, value in items:
        require(key not in result, "duplicate JSON key")
        result[key] = value
    return result

def load(path):
    with Path(path).open("rb") as f:
        data = f.read(MAX_TRACE+1)
    require(len(data) <= MAX_TRACE, "trace byte limit")
    return json.loads(data.decode("utf-8"), object_pairs_hook=reject_duplicates,
                      parse_constant=lambda _: (_ for _ in ()).throw(Refusal("nonfinite number")))

def publish_receipt(path, receipt):
    # Create-only, atomic publication on the same filesystem. No stale PASS
    # overwritten and no partial receipt at the requested destination.
    path = Path(path)
    temp = None
    try:
        with tempfile.NamedTemporaryFile(mode="wb", dir=path.parent, delete=False) as stream:
            temp = Path(stream.name)
            stream.write(canon(receipt) + b"\n")
            stream.flush()
            os.fsync(stream.fileno())
        os.link(temp, path)
    finally:
        if temp is not None:
            temp.unlink(missing_ok=True)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("trace")
    parser.add_argument("--receipt", required=True)
    args = parser.parse_args()
    try:
        receipt = verify(load(args.trace))
        directory = Path(__file__).resolve().parent
        custody = ("replay.py", "fixture.py", "schema.json", "source-index.json",
                   "host-and-pressure-reference-index.json")
        receipt["source_custody_sha256"] = {name: digest((directory/name).read_bytes()) for name in custody}
        receipt["replay_source_sha256"] = receipt["source_custody_sha256"]["replay.py"]
        # Exact working source bytes, LF-enforced by scoped Git attributes.
        # No machine or wall-clock time enters the canonical receipt.
        publish_receipt(args.receipt, receipt)
    except (ValueError, TypeError, KeyError, OverflowError, RecursionError, OSError) as exc:
        parser.exit(2, f"REFUSED: {exc}\n")

if __name__ == "__main__":
    main()

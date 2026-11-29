#!/usr/bin/env python3
"""Validate first-wave registry coverage and immutable source subtrees."""
import json
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]
def git(*args):
    return subprocess.check_output(["git", "-C", str(root), *args], text=True).strip()
p = json.loads((root / "experiments/candidate-portfolio.json").read_text())
assert p["schema"] == "msh-research-portfolio-v1"
assert git("rev-parse", p["foundation"]["application"] + "^{tree}") == p["foundation"]["tree"]
all_ids = set()
for lane in p["lanes"]:
    subprocess.check_call(["git","-C",str(root),"merge-base","--is-ancestor",lane["head"],"HEAD"])
    assert git("rev-parse", lane["head"] + "^{tree}") == lane["tree"]
    assert git("rev-parse", "HEAD:" + lane["root"]) == lane["subtree"]
    data = json.loads((root / lane["root"] / lane["registry"]).read_text())
    if isinstance(data, dict) and "implementations" in data:
        assert data["algorithm_id"] == lane["digest"]
        ids = {x["id"] for x in data["implementations"]}
    elif isinstance(data, dict):
        ids = {x["algorithm_id"] for x in data["candidates"]}
    else:
        ids = {x["algorithm_id"] for x in data}
    assert ids == set(lane["ids"]), (ids, lane["ids"])
    assert not all_ids.intersection(ids)
    all_ids.update(ids)
assert len(all_ids) == 17, all_ids
assert p["fixture_provenance"] == "synthetic-source-shaped; real_stream_capture=false"
print("Portfolio coverage and retained candidate subtree identities PASS", len(all_ids))

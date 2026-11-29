#!/usr/bin/env python3
"""Regenerate summary exclusively from raw CSV. No timing thresholds."""
import argparse
import csv
import statistics
from collections import defaultdict

KEYS = ("profile", "algorithm", "bits", "mode", "length", "offset", "stride",
        "slots", "working_set_bytes", "calls", "input_seed", "order_seed", "worker_count", "status")

def summarize(raw, output):
    groups = defaultdict(list)
    with open(raw, newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            key = tuple(row[k] for k in KEYS)
            groups[key].append(row)
    if not groups:
        raise ValueError("no raw measurements")
    fields = list(KEYS) + ["trials", "median_ns_per_hash", "mad_ns_per_hash",
                            "min_ns_per_hash", "max_ns_per_hash", "median_bytes_per_s"]
    with open(output, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=fields)
        w.writeheader()
        for key, rows in sorted(groups.items()):
            out = dict(zip(KEYS, key))
            out["trials"] = len(rows)
            if len({r["trial"] for r in rows}) != len(rows):
                raise ValueError(f"duplicate trial: {key}")
            if out["status"] == "ok":
                values = [int(r["elapsed_ns"]) / int(r["calls"]) for r in rows]
                if min(values) <= 0:
                    raise ValueError(f"nonpositive duration: {key}")
                med = statistics.median(values)
                out.update(median_ns_per_hash=med,
                           mad_ns_per_hash=statistics.median(abs(x-med) for x in values),
                           min_ns_per_hash=min(values), max_ns_per_hash=max(values))
                if int(out["length"]) and int(out["bits"]):
                    out["median_bytes_per_s"] = statistics.median(int(out["length"])*1e9/x for x in values)
            w.writerow(out)
if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("raw")
    p.add_argument("output")
    a = p.parse_args()
    summarize(a.raw, a.output)

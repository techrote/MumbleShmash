import csv,statistics,sys,collections
from pathlib import Path
root=Path(sys.argv[1]);groups=collections.defaultdict(list)
with (root/"filter.raw.csv").open(newline="") as f:
    for r in csv.DictReader(f):groups[(r["operation"],r["scenario"],int(r["length"]))].append(int(r["elapsed_ns"])/int(r["calls"]))
with (root/"filter.summary.csv").open("w",newline="") as f:
    w=csv.writer(f);w.writerow(["operation","scenario","length","trials","median_ns","mad_ns"])
    for k,v in sorted(groups.items()):
        if len(v)!=5:raise ValueError("missing filter trials")
        m=statistics.median(v);w.writerow([*k,len(v),m,statistics.median(abs(x-m) for x in v)])
        if k[2] in (32,4096):print(*k,f"{m:.3f} ns",flush=True)

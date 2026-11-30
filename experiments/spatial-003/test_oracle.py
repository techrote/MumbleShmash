"""Separate sanitized native-code *synthetic raw-byte* arithmetic witness."""
import hashlib
import json
import subprocess
import sys
import tempfile
from pathlib import Path

def main():
    executable = Path(sys.argv[1]).resolve()
    trace = json.loads(Path(sys.argv[2]).read_text(encoding="utf-8"))
    assert trace["evidence_kind"] == "SYNTHETIC"
    observations = [trace["initial"]["witness"]] + [c["witness"] for c in trace["checkpoints"]]
    assert len(observations) == 10
    results=[]
    with tempfile.TemporaryDirectory() as tmp:
        p = Path(tmp)/"raw.bin"
        for obs in observations:
            raw=bytes.fromhex(obs["raw_hex"])
            assert hashlib.sha256(raw).hexdigest() == obs["raw_sha256"]
            p.write_bytes(raw)
            run=subprocess.run([str(executable),str(p)],capture_output=True,check=True,timeout=10)
            assert not run.stderr, run.stderr
            n,h=map(int,run.stdout.split())
            assert n==len(raw) and h==obs["observed_fnv"]==obs["per_byte_oracle_fnv"]
            results.append({"bytes":n,"fnv":h,"sha256":obs["raw_sha256"]})
        p.unlink()
        run=subprocess.run([str(executable),str(p)],capture_output=True,timeout=10)
        assert run.returncode==2 and not run.stdout and not run.stderr
        with p.open("wb") as f:f.truncate(4*1024*1024+1)
        run=subprocess.run([str(executable),str(p)],capture_output=True,timeout=10)
        assert run.returncode==2 and not run.stdout and not run.stderr
    out={"evidence_kind":"SYNTHETIC","native_engine_capture":"NOT_RUN","synthetic_raw_oracle":results,
         "negative_controls":["missing-file","oversize"]}
    Path(sys.argv[3]).write_bytes((json.dumps(out,sort_keys=True,separators=(",",":"))+"\n").encode("ascii"))
    print("10 independent C++ raw-byte checks and 2 refusal checks PASS")

if __name__=="__main__":
    main()

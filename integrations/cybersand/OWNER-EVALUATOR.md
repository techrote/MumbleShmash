# Bounded owner evaluator (unexecuted)
All outputs outside engine repository. Do not push or launch Actions. Commands below use WSL/Linux bash for native GCC; Windows physical Godot uses PowerShell. Record actual CPU, binary SHA, compiler, flags, OS, RAM, clock/power settings, affinity, feature flags and complete raw stdout/stderr. No assumed SHA/AES/AVX support. Source pins from initial discovery; if evaluating newer main, first repeat source inventory and record different ID.

## Synthetic selftest and generation (Python 3 standard library)
From MumbleShmash checkout at this PR head:
```sh
python3 integrations/cybersand/generate_workloads.py --selftest
python3 integrations/cybersand/generate_workloads.py --side 128 --seed 42 --out /tmp/msh-cs-fragments-128
python3 integrations/cybersand/generate_workloads.py --side 512 --kind physical-cell --pattern dense --out /tmp/msh-cs-physical512
```
Windows: replace python3 with py -3 and output paths with local scratch. Default 72 cases. For 2048, select one kind/pattern to limit disk/CPU; a single physical-cell dense case 128 MiB. Generator Python CPU time is not a hash benchmark. Avoid using assert-disabled Python (-O) for selftest.

## Read-only pinned archaeological closure
```sh
git clone --no-checkout https://github.com/techrote/cybersand.git /tmp/msh-engine
git -C /tmp/msh-engine checkout --detach 2e8d81dd9510657e537e52a6e9e493e9576bf89c
git -C /tmp/msh-engine rev-parse HEAD
git -C /tmp/msh-engine status --porcelain
git -C /tmp/msh-engine grep -nI -E 'Sha256|SHA256|sha256|HashingContext|state_hash|content_hash|fingerprint|hash_us|hash_xy|mix64|unordered_map|hash\(|dirty|definition_hash' 2e8d81dd9510657e537e52a6e9e493e9576bf89c -- native godot tools .github/workflows > /tmp/msh-hash-source-discovery.txt
```
Local grep outputs source; do not publish copied code, only line links and metadata. Repeat with explicit fetched PR refs using git fetch origin refs/pull/800/head:refs/remotes/origin/msh-readonly-800, etc.; verify SHA before comparing. Review callers, not just hits. #797 body/actor descriptors and all Fleet/hash-table key families are still incomplete.

## Native probe (original code, uncompiled in this mission)
The included native_hash_probe.cpp uses public World APIs observed in pinned native/bench/benchmark.cpp. It times whole methods, not pure mixer, and times ticks separately. It constructs research synthetic worlds, not existing Mixed2048 scene. Use unmodified engine sources. Commands from scratch engine root, with absolute MSH set to checkout path:
```sh
MSH=/absolute/path/to/MumbleShmash
cd /tmp/msh-engine
git rev-parse HEAD
mkdir -p /tmp/msh-probe
uname -a > /tmp/msh-probe/environment.txt
lscpu >> /tmp/msh-probe/environment.txt
free -h >> /tmp/msh-probe/environment.txt
g++ --version >> /tmp/msh-probe/environment.txt
g++ -std=c++20 -O3 -DNDEBUG -flto -pthread -I native/include native/src/world.cpp native/src/material_rules.cpp native/src/scheduler_geometry.cpp native/src/settled_world_discovery.cpp "$MSH/integrations/cybersand/native_hash_probe.cpp" -o /tmp/msh-probe/native_hash_probe
sha256sum /tmp/msh-probe/native_hash_probe "$MSH/integrations/cybersand/native_hash_probe.cpp" >> /tmp/msh-probe/environment.txt
set -e
for mode in settled sparse dense; do
  for workers in 1 4; do
    timeout 180 /tmp/msh-probe/native_hash_probe 512 "$mode" 12 "$workers" > "/tmp/msh-probe/512-$mode-$workers.csv"
  done
done
git status --porcelain
```
Then optionally a single 2048 dense run (12 ticks, 1 worker, 180-second bound). Do not call a world settled unless reported activity is zero. If not settled, record it and make a separate bounded settling fixture. Preserve individual CSV rows, do not sum median across different worlds; validate digest stable at unchanged completed boundary, actual versions and worker parity only where same declared inputs/semantics. Native method time includes traversal, sorting, encoding. To obtain real byte counts, use a separate local-only instrumented checkout: insert a per-call thread-local count in hash_byte and a visited/selected record count at the loops in world.cpp/world_pressure.inc; capture histogram of widths, count header/sidecars separately, disable count outside hash boundary. Record git diff and SHA, compare uninstrumented/ instrumented exact digest every test; never use counting build timing as baseline. Add exact byte-emission sink for canonical streams only in disposable checkout; save locally or publish only approved synthetic recipe/aggregate metadata. Profile sort/scan/encoding/mix separately by diagnostic build and report perturbation. For actual per-tick frequency, observe existing call sites rather than add hashes to ordinary tick. Capture dirty membership per authoritative cell/sidecar mutation including deletion and restore; compare render dirty separately.

## Physical Windows Workbench witness, only if source-matched runtime exists
Review #800 audit and use the source-bound existing runtime/host, no CI trigger. Its local DLLs have known godot-cpp custody gap; do not bypass reader. On pinned #800 source, only after runtime obtained from existing qualified artifact:
```powershell
$Source = '8d0c53bc2d96f72d5d936b55e656af58be865402'
$Root = 'C:\scratch\msh-engine-pr800'
$Runtime = 'C:\scratch\source-matched-runtime'
$Godot = 'C:\Godot_v4.7-stable_win64_console.exe'
$Output = 'C:\scratch\msh-admission-evidence'
git -C $Root rev-parse HEAD
Get-CimInstance Win32_Processor | Format-List Name,NumberOfCores,NumberOfLogicalProcessors
Get-FileHash $Godot -Algorithm SHA256
py -3 "$Root\tools\pubpres_mainline\run_spawn.py" --source-root $Root --runtime $Runtime --engine $Godot --output $Output --source $Source --scene mixed2048 --recording on --timeout 480
```
Paths are placeholders; verify exact source, runtime provenance and SHA before run. First bounded one scene, one recording mode; no broad campaign. Do not rerun if runtime guard refuses; record blocker. Then optional Wave512 matching controls. Read native timing marks for prepare/commit, compare individual phase samples and actual selected cells. Separate frame callback/draw freshness from FPS; no scanout claim. Existing #800 owns changes.

## Storage/actor/replay next bounded stage
At source-matched current main use a copied test profile, never owner durable profile. Choose existing persistent area test scripts (e.g. res://tests/test_persistent_area_ramcache.gd and res://tests/test_persistent_area_writeback.gd), verify script dependencies/import and runtime provenance. Run one headless test at a time with the same Godot executable, fresh disposable user-data and evidence directory (existing harness semantics must be inspected before launching):
```powershell
$Root = 'C:\scratch\msh-engine'
$Godot = 'C:\Godot_v4.7-stable_win64_console.exe'
& $Godot --headless --path "$Root\godot" --script res://tests/test_persistent_area_ramcache.gd
```
Capture owner filesystem_counters before/after each isolated read, Save, publish, reopen; instrument call count and actual bytes in native hash() and GDScript digest/unwrap separately. Do not infer hashes from read_bytes. Record stage/target mismatch and exact byte comparisons. Native storage mutex hold and lock wait separate; no timer sum. Use one existing actor/rig fixture only after exact runtime and authoritative state semantics verified; record physics ticks, actor/Rapier witness and both hash versions separately; no hardware acceptance inferred. Remaining source/actor/fixture inspection required before running more tests. No automatic schedule or expensive qualification requested.

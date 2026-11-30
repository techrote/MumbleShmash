# IMPLEMENTATION-PHYSICAL-QUALIFICATION-001 — definitive handover

Disposition: **Draft/HOLD — hosted delivery qualified; physical and callsite admission not established.**

## Custody

Application `033ac41a5b021952c116ede1be062e26f806c741`, tree `2deb8cbfa0bd7b0c2818db1d7a69bb713c426463`. This handover is a documentation-only successor, not the tested application. PR [#19](https://github.com/techrote/MumbleShmash/pull/19), based on the verified PR #18 documentation successor, no main merge. Predecessor exact application dd59ea6cd3b62a8df4f09c7f9079959a0a8b73f4, tree 9ad8d383e56a3d13dac37dca68f0d3e584416865; four successful jobs in run 46341337496. Preregistration commit f892a74387ee1913e9d7058f2c18fe3f37b20275 precedes implementation and timing. Frozen first/second-wave experiment trees are unchanged. Source archive independently reconstructed the wide-silicon, fixed-spatial, evolution-128, spatial-002 and upstream Git subtree identities; the integrated portfolio gate also verifies the remaining frozen subtrees. No engine writes, new digest, licensing or production decision; no SPATIAL-003 execution.

## Qualification and owner delivery

[Exact application run 46347678055](https://github.com/techrote/MumbleShmash/actions/runs/46347678055): Linux native, Windows native, portable ASan/UBSan and independent Windows extracted evaluation all PASS. Native and portable correctness each exercised 119,232 cases. Guarded direct invocation and AVX2 instruction-object witness pass; the forced portable build on an AVX2-capable host disables dispatch, not evidence of execution on actual non-AVX2 hardware. Independent raw re-reduction matched 231 strata across three hosted executions (66 hash + 10 component + 1 canonical each); canonical and hash witnesses and fixture manifests agree across platforms. These are two-trial hosted smoke observations, not owner qualification. All six final artifact ZIP digests and all 37 package manifest entries independently verified; staged and qualified outer ZIP ordering differs, but the inner package and checksum text are identical. Windows executable identity checked on actual bytes; Linux/portable executable hashes are producer receipts.

[Qualified evaluator artifact](https://github.com/techrote/MumbleShmash/actions/runs/46347678055/artifacts/15344468962). Extract the inner MumbleShmash-Physical-Windows-x64-033ac41a5b02.zip, then run from that directory:

```powershell
.\Run-Evaluator.cmd -Out "C:\MSH-results\ryzen5600x-run01"
```

The independent Windows consumer exercised the PowerShell launcher directly; the CMD wrapper forwards arguments. Equivalent direct command: `powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Run-Evaluator.ps1 -Out "C:\MSH-results\ryzen5600x-run01"`. Return the entire new output directory as ZIP. No Python or compiler prerequisite for owner execution. Do not distribute staging or previous failed package.

Inner ZIP SHA256 `f9d6bc4e238716d714011953152614b2b888c6c7d931a74e5aec0ffdf6cddea2`.
Executable SHA256 `1f6c9143eaf2d95dea33069bdbe316d8d848385dc52617185be7b8d1edff437a`.
Manifest SHA256 `ab575685efafcb4b7090a6ba92ef273763a052f3ff0e622835381fdc815f4a8d`.
Detailed provenance and artifact identity: [receipt](IMPLEMENTATION-PHYSICAL-001-RECEIPT.json).

## Preserved failed attempt

Run [46347359411](https://github.com/techrote/MumbleShmash/actions/runs/46347359411), application 5a51cce40a2341342ef3b247088949b360a04926, passed native Linux, native Windows, sanitizer and extracted byte verification, but failed the actual extracted launcher probe due to null exit-code handling. Failed evidence artifact 15344976169 is retained. Explicit .NET process handling with concurrent stream drains fixed the launcher; canonical preregistration Git blob hashing distinguishes LF identity from Windows CRLF checkout bytes. No C++ changes in recovery. Full hosted qualification repeated before distribution.

## Workload disposition

| Workload | Recommendation |
| --- | --- |
| Fixed equal-length, offsets, boundary lengths, full independent groups of eight | Continue physical comparison; direct AVX2 historically compatible candidates HOLD until repeatable same-case owner gain and real call shape |
| Partial groups 1–7 | Portable/control paths; do not infer full-lane acceleration |
| Mixed runs of four | No eligible SIMD groups in contiguous smoke; preserve negative cases |
| Group/reorder mixed lengths | HOLD; include grouping, scratch, restoration and dispatch; hosted Murmur32 mixed-group regression retained |
| Bounded working sets and cold/warm | HOLD; actual cache/DRAM residency unverified |
| Synthetic source-shaped fixtures | HOLD; not evidence of actual engine callsite supply |
| Single buffer and dependent latency | Separate controls; no inferred independent-record speedup |
| Packed canonical full | Independent old-vs-packed byte-equivalent research only; no combined accelerator |
| Other-width controls | Separate; no cross-width gain claims |

For context only, paired portable/direct fixed smoke ratios were 1.841/1.543 for 32/128 on Linux and 2.295/1.403 on Windows. Mixed regroup 32-bit ratios were 0.700 and 0.381 respectively, both regressions. Mixed regroup 128-bit ratios were 1.368 and 1.010; no generalization or policy change. Canonical old/full smoke ratios 4.083 and 6.792 are host-local, two-trial observations only. The 164-case seven-pair owner matrix remains NOT_RUN. Actual owner hardware unavailable, older/non-AVX2 host NOT_RUN; hardware counters and temperature not instrumented; cache residency unverified; nominal clocks/CIM snapshots do not establish sustained frequency. Scratch is a lower bound, old transient allocations not fully accounted. Original aligned-copy comparator includes the copy. No host-to-host absolute timing comparison. No independent external model/person review; same-session adversarial source pass, independent consumer and independent raw reduction performed.

Next gate is receipt of the full owner campaign, paired reduction and callsite shape evidence. Nothing admitted to production, no FPS or engine gain claim. 

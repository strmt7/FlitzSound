# Inheritance form-2 codebook probe protocol (pre-registered wave 40)

Coordinator methodological pin. This document authorises
nothing by itself: no compile, calibration, or gate run
while the held-out e8 runner is alive or before its 33/33
conclusion is recorded; one heavy job at a time thereafter.
Form 2 stays reserved/refused in the format until a
whole-file trial passes and integration is separately
decided. Queue context: `docs/PLAN.md` ranked queue item 2;
probe `tools/inherit_extended_probe.cpp` (never compiled,
not in CMake) + `tools/inherit_extended_analyze.py`.

## What is being measured (unchanged from prior pins)

Per scored usable kind-3 leaf: exact bits for base (own
coeffs, current cascade) vs inherit (form 0, age 1) vs
codebook (ring age 2..32, cap 32/stream, header
`11+ue(age-2)` pre-NLMS). Frame scope (ring reset/frame,
seek-safe) is the gate; track scope reported only.
Candidates deduped, ranked by coefficient distance, top-K
(default 3) exact-scored, so the measured gain is a lower
bound. Gate: frame incremental
`sum[min(base,inherit) - min(base,inherit,codebook)] /
sum[base over ALL scored usable kind-3 leaves] >= 0.03%`
(leaf-bit denominator, not whole-file). Prior screening
figures (-0.179% all-leaf, obsolete dumps34 bound
<= ~0.022% frame) are not gate quantities and must not be
quoted as expected gain.

## Execution pins

- Pin = `main` HEAD at execution; record full SHA before
  compiling. Compile only if MemAvailable >= 2 GiB:
  single TU `g++ -O3 -fopenmp -std=c++20 -I core/include
  tools/inherit_extended_probe.cpp` (RSS est. 0.3-0.8 GB
  unmeasured; measure it, do not assume).
- Inputs: absolute splits/dumpdir paths resolved and
  recorded in meta with SHA-256 of the splits file and of
  the sorted dumpdir filename+size listing. Population:
  dumps_all held-out, stride 1, 105 dumps present (6 of
  111 heldout entries have no dumps); abort if held-out
  dumps present != 105. Expected `split_entries=105`,
  `tracks_done=105` on the gate run. The probe's
  `gate_labelled` flag is overbroad: trust counts, not it.
- Outputs, never overwritten (abort if any exists; the
  probe truncates its per-leaf output):
  `docs/corpus/inherit-form2-<stage>-<pinned7>.{stdout.jsonl,per-leaf.jsonl,analyzer.json,meta.json}`,
  stage in `calib3|gate-topk3|gate-topk8`; commit all four.
  Meta (schema 1): stage, created_utc, pinned_commit,
  binary_sha256, compiler+flags, exact argv, input
  paths+hashes, exit_code, wall_s, peak_rss_kib.
- RSS/wall: every invocation (compile, calib, gate,
  analyzer) under a Python wrapper (`subprocess` +
  `time.monotonic` + `resource.getrusage(RUSAGE_CHILDREN)
  .ru_maxrss`, KiB on Linux) writing meta and propagating
  the child exit code. No `/usr/bin/time` dependency.
- Calibration first: `--max-tracks 3`, stride 1, topk 3,
  `OMP_NUM_THREADS=2` (threads hard-capped at 2 in code).
  Proceed to gate only if calib exit 0,
  `tracks_to_run=tracks_done=3`,
  `split_entries=dumps_present=105`, and MemAvailable >=
  max(1 GiB, 4x calib peak RSS). Extrapolated gate wall =
  calib wall x (194.6/9.40) is a planning figure only;
  RSS is threads x largest-track, not extrapolated, and
  alphabetical first-3 may miss peak RSS.
- Gate: stride 1, topk 3, no `--max-tracks`.
  `OMP_NUM_THREADS=2`, `--inherit-only` as pinned in
  WAVE18.

## Verdict (integers, never rounded percent)

Per-leaf admission strict: codebook admitted iff
`codebook_bits < min(base_bits, inherit_bits)`; ties
admit nothing. Pass iff `incremental_bits*10000 >=
3*denom_bits` (>= 0.03%). Near-miss iff
`2*denom <= incremental*10000 < 3*denom` (0.02-0.03%):
exactly one `--topk 8` rerun, whose integer verdict is
final. Below 0.02% = kill, no topk rerun, no topk > 8.

Invalid run (no gate reading; diagnose; any rerun is a
new stage file): exit != 0; `tracks_done`/`split_entries`/
`dumps_present != 105`; stride != 1; topk mismatch;
`header_version_bad > 0`; `primary_mismatch > 0`;
`dump_order_violations > 0`; per-leaf rows !=
`scored_usable`; analyzer exit != 0 or analyzer frame/
track aggregates != probe aggregates exactly (integers).
`replay_mismatch` (dumps predate cascade),
`excluded_guard`, `candidate_skips` are reported, not
aborts.

## Consequences

A pass authorises only pre-registering the whole-file
20 s trial (population, effort, exact admission vs final
incumbent, 0.02% whole-file kill per PLAN discipline) --
not integration, not a syntax change. A kill closes
form-2 at this incumbent; revisit only on a new
incumbent/frame-size with re-registration.

# Inheritance form-2 codebook probe protocol (pre-registered wave 40)

> Status (wave-115 audit, not a protocol amendment): held-out
> e8 re-measure 26/33 verified (pin 2c671d4 pre-h48, partial,
> runner stopped, remaining 7 blocked,
> docs/BENCHMARKS.md). Still blocked after 33/33 by the owner
> fix-vs-freeze+scope decision, a filled pre-registered
> amendment, G1-G6 enforcement and RAM floors (PLAN.md queue
> item 2; docs/WAVE115_AUDIT.md).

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
(default 3) attempted (guard-skipped not exact-scored/backfilled), so the measured gain is a lower
bound within this frozen-incumbent leaf accounting only
(stream-0 cross-context knock-on to stream 1 ignored;
stream 1 conditioned on dump coded residuals, stale when
replay_mismatch>0; ring = incumbent coefficients). It is
not a bound on whole-file integration gain; the whole-file
exact trial remains the arbiter. Entropy scoring is
probe-hardcoded entropy_effort=5, try_bundled=true,
identical in all arms; dump effort is recorded in meta `dump_effort`. Gate: frame incremental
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

## Wave-41 execution amendments (supersede above where in conflict)

Audited wave 41 before any execution; gate/verdict
arithmetic unchanged. `split_entries=105` (not 111)
because the probe splits parser matches `.flac` keys
only; the 6 `.wav`-keyed heldout entries are invisible
to it (verified in probe source). Any parser/splits
change voids this protocol and requires
re-registration. Admission formula reads
`min(base, inherit if applicable else base)` in both
places. Amendments:

- Stage names take an attempt suffix (`calib3-a1`,
  `gate-topk3-a1`, `gate-topk8-a1`, then `-a2`, ...);
  never-overwrite stands. All attempts, valid or
  invalid (incl. killed/timed-out partials), are
  committed and disclosed; the first valid gate run at
  the pinned commit is the binding verdict. No repeat
  valid run without re-registration.
- Calib, gate, and any topk8 rerun use the identical
  pinned commit, binary SHA-256, and input hashes; only
  `--topk`/`--max-tracks` differ. A topk8 result below
  0.03% (including a repeated near-miss) is a kill.
- Compile from repo root, clean tree
  (`git status --porcelain` empty, recorded in meta):
  `g++ -O3 -fopenmp -std=c++20 -I core/include tools/inherit_extended_probe.cpp -o /tmp/inherit-form2-<pinned7>`;
  abort if that binary path exists; compile once, reuse
  for calib/gate/topk8, hash in every stage meta;
  record `g++ --version` first line.
- Meta (schema 1) holds one sub-object per invocation
  (`compile` [calib meta only], `probe`, `analyzer`),
  each with exact argv/exit_code/wall_s/peak_rss_kib,
  plus stage/created_utc/pinned_commit/binary_sha256/
  compiler+flags/input hashes. Each invocation under
  its own fresh Python wrapper (exactly one child;
  `RUSAGE_CHILDREN` peaks otherwise carry over).
  Compile peak RSS is measured over the whole process
  tree (e.g. /proc polling or cgroup peak), not the
  g++ driver alone; driver-only RSS is labelled a
  lower bound and does not satisfy the floor check.
  Analyzer stdout is the stage analyzer.json.
- Meta records repo-relative or redacted paths only
  (absolute paths stay in the local run log; repo rules
  forbid committing personal paths). Input identity =
  SHA-256 of splits file plus SHA-256 over the sorted
  `filename:size:sha256(contents)` lines for the 105
  held-out dumps. Dumps are the existing artefacts;
  regenerating dumps voids the protocol.
- Exact argv: `OMP_NUM_THREADS=2 <binary> <abs splits>
  <abs dumpdir> heldout 1 <stage per-leaf.jsonl>
  --inherit-only --topk 3` plus `--max-tracks 3` for
  calib only; gate omits `--max-tracks`; near-miss
  rerun identical except `--topk 8` and gate-topk8
  stage files.
- Invalid-run additions (gate stages; calib3 expects
  tracks_done=3 with split_entries=dumps_present=105):
  `split != heldout`; `threads != 2`;
  `denom_bits == 0`; analyzer `leaves !=
  scored_usable`. The probe `pass` field,
  `incremental_pct`, and analyzer
  `gate_pass_ge_0.03pct` are ignored; the integer
  comparison on frame incremental/denom bits is the
  only verdict. `excluded_guard`/`candidate_skips`
  counts and `scored_usable`/`denom_bits` are reported
  in the verdict record.
- Analyzer runs on calib3 too; calib must satisfy the
  invalid-run criteria (counts scaled to 3 tracks)
  before gate. MemAvailable floor is rechecked
  immediately before every invocation (gate floor
  applies to topk8 and analyzer as well). If
  extrapolated gate wall exceeds 4 h, stop and re-plan
  rather than starting.

## Wave-42 reproducibility amendments (not run)

- Input-hash line format is exact: one
  `<filename>:<size>:<sha256>` line per dump, sorted
  by filename, each line LF-terminated, no extra
  trailing newline beyond the last line's. Expected
  splits/dump-set hashes must be pre-registered in a
  dated amendment before compile once the artefact
  location is fixed; recording hashes only in meta
  after choice does not satisfy this.
- Analyzer exact argv and `python3 --version` first
  line are recorded in meta; "exact argv" covers
  compile, probe, and analyzer.
- Compile process-tree peak RSS uses one named
  method recorded in meta (cgroup peak preferred;
  /proc polling only with its interval recorded);
  method is identical across stages.
- Verdict record reports usable/scored/
  excluded_guard/primary_mismatch counts and
  declares kind-3 coverage (usable vs total kind-3)
  unknown from probe output; no coverage floor is
  claimed until the probe emits a total.
- Any probe/analyzer code change after an invalid
  attempt is a new pin: all stages rerun, prior
  attempts disclosed; a valid pass/kill at any pin
  binds and bars re-pin shopping.
- Extrapolation constants must carry provenance in
  calib meta; unsourced constants do not satisfy
  the 4 h stop check.

## Wave-43 pre-compile amendment template (blanks = not authorised)

Values must be filled and dated before compile;
blanks authorise nothing and execution remains gated
on recorded held-out 33/33. Splits label/SHA-256
`___`; dumpdir label `___`, dump-set SHA-256 over the
wave-42 line format `___`, dump count 105 (to
re-verify at fill time); total dump bytes `___`;
calib-3 filenames/exact byte sizes `___`; uniform
dump-header `effort` `___` (read from each dump
header; absent/non-uniform = invalid attempt, no
substitution; probe currently parses only
version/frame_samples, so this read is owed code).
Artefacts are existing dumps, not regenerated; any
mismatch aborts before compile and is disclosed;
different artefacts require a new dated amendment.
Extrapolated gate wall = calib wall x (total dump
bytes / calib-3 dump bytes) from exact byte counts;
rounded MB figures must not be used for the 4 h stop.
Analyzer argv is exactly
`python3 tools/inherit_extended_analyze.py <stage per-leaf.jsonl>`
(one path argument; stdout is stage analyzer.json).
Aggregate equality is checked on exactly these
integer fields for frame and track: denom_bits,
form0_bits, union_bits, incremental_bits, leaves,
inherit_applicable, codebook_applicable,
codebook_admitted, codebook_wins_base, age_hist,
best_age_hist; percentage floats ignored. A fifth
committed output `<stage>.stderr.txt` captures stderr
verbatim, superseding the four-file list. No silent
timeout: an operator kill is an invalid attempt,
partial outputs committed under that attempt suffix.

## Wave-44 template clarifications (blanks still = not authorised)

Verified wave 44: analyzer argv one-arg and the
aggregate-equality integer field set match the code;
the residual-dump header writer emits `effort`
(core/src/codec.cpp) but the probe parses only
version/frame_samples, so the uniform dump-header
effort read remains owed code and its value remains
unverified (requires the 105 dump headers at fill
time, after recorded held-out 33/33). Clarifications,
execution still gated as above:

- Meta schema 1 gains `dump_effort` (value from the
  pre-compile header read); "dump effort is recorded
  in meta" previously named no meta field. The filled
  template blank and meta `dump_effort` must agree.
- Absent/non-uniform dump-header effort is a
  pre-compile abort (disclosed, new dated amendment
  required), not an "invalid attempt": attempt
  suffixes are for executions, and the read happens
  before compile, like hash mismatch.
- The wave-43 exact-byte extrapolation formula
  supersedes the original `calib wall x (194.6/9.40)`
  constants for the 4 h stop; rounded/unsourced
  constants must not be used (wave-42 provenance rule
  stands for any other constant).
- Calib-3 blanks must be exactly the probe's
  alphabetical first-3 heldout jobs (what
  `--max-tracks 3` will run), so byte sizes correspond
  to the actual calibration run.
- The fifth output is
  `inherit-form2-<stage>-<pinned7>.stderr.txt`,
  containing probe stderr then analyzer stderr,
  verbatim, separated by a line
  `--- analyzer stderr ---`; compile stderr, if any,
  precedes both under `--- probe stderr ---` after a
  `--- compile stderr ---` section. Empty sections
  keep their separator line.
- Template gains `filled_date ___` and
  `pinned_commit ___` blanks; filling does not pin
  execution to that commit -- execution-time HEAD
  governs and all hashes are re-verified then, or a
  new dated amendment is required.
- "Splits label"/"dumpdir label" are repo-relative or
  redacted labels (no personal paths, wave-41 rule);
  "total dump bytes" is the sum of the 105 dump sizes
  in the hash listing.

## Wave-45 template clarifications (blanks still = not authorised)

Clarifications only; no blank filled, no compile/run
authorised, recorded held-out 33/33 gate unchanged.
Where these conflict with the wave-44 stderr wording,
this section governs.

- Every stage stderr file contains exactly three
  sections in order, each introduced by its separator
  line on its own line, even when empty:
  `--- compile stderr ---`, `--- probe stderr ---`,
  `--- analyzer stderr ---`. The compile section holds
  the verbatim compile stderr in the calib3 attempt
  that compiled; in gate/topk8 attempts it holds
  exactly the single line `(compile stderr recorded
  in the calib3 attempt file; not repeated)`. No other
  text is added; a section's verbatim bytes follow its
  separator line immediately.
- `<stage>.stdout.jsonl` is the probe's stdout
  verbatim (header line, frame/track aggregate lines,
  counts line), captured by the wrapper without
  addition or reordering. The wrapper writes nothing
  to the probe's or analyzer's stdout/stderr; analyzer
  stdout goes only to analyzer.json, and both stderrs
  go only to the stage stderr file. A stdout.jsonl
  missing any of the three line groups is an invalid
  attempt.
- `<pinned7>` is the first 7 hexadecimal characters of
  the execution-time HEAD full SHA; `<stage>` in every
  filename includes the attempt suffix (e.g.
  `inherit-form2-calib3-a1-<pinned7>.stdout.jsonl`).
  Meta `pinned_commit` is the execution-time HEAD. If
  the filled template `pinned_commit` differs from
  execution-time HEAD, execution must not proceed on
  the old template: a new dated amendment recording
  the execution commit (hashes re-verified) is
  required before compile, even if all input hashes
  still match.
- MemAvailable floors, rechecked immediately before
  each invocation: compile >=2 GiB; calib probe
  >=2 GiB; calib analyzer >=1 GiB; gate probe, topk8
  probe, and their analyzers >=max(1 GiB, 4x calib
  probe peak RSS). Falling below the floor before an
  invocation is a pre-invocation abort of that stage
  (disclosed, no attempt suffix consumed for an
  invocation that never started); it is not an invalid
  attempt.
- Extrapolated gate wall = calib probe `wall_s` (meta
  probe sub-object only, excluding analyzer and
  compile) x (total dump bytes / calib-3 dump bytes).
  The 4 h stop compares this figure alone. Calib is
  valid iff: probe and analyzer exit 0;
  `split=heldout`, `stride=1`, `topk=3`, `threads=2`;
  `split_entries=dumps_present=105`;
  `tracks_to_run=tracks_done=3`;
  `header_version_bad=primary_mismatch=dump_order_violations=0`;
  `denom_bits>0`; per-leaf rows = `scored_usable` =
  analyzer `leaves`; frame/track aggregate equality on
  the wave-43 field list (integer fields and histogram
  arrays), with `age_hist`/`best_age_hist` compared
  elementwise as 31-element arrays.
- Meta schema 1 top-level keys are exactly: `schema`
  (=1), `stage`, `created_utc` (RFC 3339 UTC, seconds
  precision, `Z` suffix), `pinned_commit`,
  `binary_sha256`, `compiler_version`, `compile_flags`,
  `python_version`, `splits_label`, `splits_sha256`,
  `dumpdir_label`, `dump_set_sha256`, `dump_count`,
  `dump_effort`, `git_status_porcelain` (empty string),
  and invocation sub-objects `compile` (calib only),
  `probe`, `analyzer`, each with exactly `argv`,
  `exit_code`, `wall_s`, `peak_rss_kib`,
  `peak_rss_method`. No additional keys. (Key names
  coined wave 45 as a naming pin; no numeric or
  authorising content.)

## Wave-46 template clarifications (blanks still = not authorised)

Clarifications only; no blank filled, no compile/run
authorised, recorded held-out 33/33 gate unchanged.
Where these conflict with the wave-45 stdout wording,
this section governs.

- `<stage>.stdout.jsonl` line order is the probe's
  actual print order: header line, counts line, frame
  aggregate line, track aggregate line, gate line --
  five lines on a completed run. The gate line's
  `pass`/`frame_incremental_pct` fields are ignored
  (wave-41 rule); its presence is required on a
  completed run and its absence marks truncation.
  A stdout.jsonl missing any of the five lines, or
  with extra lines, is an invalid attempt (calib
  included; calib gate-line values carry no verdict).
- Stderr sections: if a section's verbatim bytes do
  not end with a newline, the wrapper appends exactly
  one newline before the next separator (the appended
  newline is framing, disclosed here, not verbatim
  content); empty sections are separator line only.
  If the analyzer never ran (probe failure/kill), the
  analyzer section is present and empty; wrapper
  errors go to the operator log, never into the
  stderr file.
- Meta types: `argv` is a JSON array of strings with
  absolute splits/dumpdir/binary paths replaced by
  their recorded labels (`splits_label`,
  `dumpdir_label`, binary basename); all other
  elements verbatim, `OMP_NUM_THREADS=2` recorded as
  a leading `env:` element. `wall_s` is a JSON number
  (seconds, monotonic, >=3 decimal places retained);
  `peak_rss_kib`, `dump_count`, `dump_effort` are
  JSON integers; `exit_code` is the child return code,
  negative signal number if signal-killed (Python
  `returncode` convention); `compiler_version` and
  `python_version` are the exact first lines of
  `g++ --version` / `python3 --version`;
  `compile_flags` is the exact flag string from the
  wave-41 compile line; `peak_rss_method` is one of
  `rusage_children`, `cgroup_peak`, `proc_poll:<ms>`.
- MemAvailable is read from `/proc/meminfo`
  `MemAvailable` (KiB) immediately before each
  invocation; GiB = 2^30 bytes; the 4x term is
  4 x calib probe `peak_rss_kib` x 1024 bytes. A
  pre-invocation or pre-compile abort commits no
  stage files and consumes no attempt suffix; the
  abort (stage, floor/hash/effort reason, observed
  value) is recorded in the wave audit that reports
  the execution, and the retry reuses the same
  attempt number.
- Gate/topk8 validity is the calib checklist scaled:
  exit 0 both; header `split=heldout`, `stride=1`,
  `threads=2`, `topk` 3 (gate) or 8 (topk8);
  `split_entries=dumps_present=tracks_to_run=
  tracks_done=105`; counts-line
  `header_version_bad=primary_mismatch=
  dump_order_violations=0`; frame `denom_bits>0`;
  per-leaf rows = `scored_usable` = analyzer
  `leaves`; frame/track aggregate equality on the
  wave-43 field list. The 4 h stop compares
  extrapolated wall > 14400 s in exact rational
  arithmetic (calib `wall_s` x total bytes / calib-3
  bytes, no float rounding at the boundary).

## Wave-47 clarifications (blanks/gate unchanged)

- Meta argv redaction covers every path element:
  splits/dumpdir by recorded labels, binary and compile
  `-o` output by basename, per-leaf/analyzer paths
  repo-relative. No absolute/personal path in committed meta.
- `wall_s` serialised as a JSON number with exactly six
  decimal places (custom serialisation; plain float dump
  does not satisfy this).
- Stderr framing appended-newline rule also applies at end
  of file: non-empty analyzer bytes not ending in newline
  get exactly one appended. Empty section = separator line
  plus its newline only.
- A probe failing before printing still commits stdout.jsonl
  verbatim, including an empty file; omission is itself an
  invalid attempt. Missing/extra lines remain invalid.
Execution still gated on recorded held-out 33/33; blanks
still not authorised.

## Wave-48 clarifications (blanks/gate unchanged)

- `git_status_porcelain` is snapshotted once
  immediately before compile (empty string required
  then); later stages record that same snapshot, since
  stage outputs land in-repo and a later status cannot
  be empty.
- Once any stage file is written the attempt is
  consumed (partials committed; retry takes next
  suffix); "no suffix consumed" applies only to an
  invocation that never started and wrote nothing.
- Template/meta agreement is required for
  `splits_sha256`, `dump_set_sha256`, `dump_count`
  and labels, as already for `dump_effort`; mismatch
  is a pre-compile abort. Meta `stage` includes the
  attempt suffix; `created_utc` is meta-write time
  after the last invocation.
- The 4 h exact-rational check uses the serialised
  six-decimal `wall_s` value exactly (integer
  microseconds), not an unrounded float.
- Dump-set hash listing: bytewise filename sort,
  basename only, regular files only (no
  subdirectories/symlinks), decimal size unpadded.
- Per-leaf rows = non-empty lines, each
  JSON-parseable; `analyzer.json` is byte-verbatim
  analyzer stdout including final newline.
Execution still gated on recorded held-out 33/33; blanks
still not authorised.

## Wave-49 clarifications (blanks/gate unchanged)

- Analyzer naming: validity requires rows =
  frame.leaves = track.leaves = scored_usable =
  per-leaf rows (analyzer emits top-level `rows`
  plus frame/track `leaves`; protocol `leaves`
  means all of these, not a top-level field).
- Dumpdir population is exact: any extra regular
  file, subdirectory or symlink is a pre-compile
  abort (not ignored); splits SHA-256 is over raw
  file bytes; dump-set hash hex is lowercase.
- Near-miss topk8: exactly one *valid* `--topk 8`
  rerun; an invalid topk8 attempt may retry with
  next suffix. Attempt numbering is per-stage.
- Sequencing: no blank-filling or dump-effort
  header read before recorded held-out 33/33
  (named in a committed audit); filled amendment
  must be committed before the clean-tree porcelain
  snapshot, so execution HEAD includes it.
- Serialisation: wall_s formatter/rounding, created_utc
  truncation, meta key order/indent/final newline,
  and peak_rss_kib conversion rounding must be
  pinned in the filled amendment before compile
  (they feed exact checks); stdout five lines each
  JSON-parseable, final newline, no trailing blank
  line; per-leaf blank lines are invalid.
Execution still gated on recorded held-out 33/33; blanks
still not authorised.

## Wave-50 clarifications (blanks/gate unchanged)

- Failure paths: analyzer runs unless floor-abort/
  operator-kill of stage (including probe exit !=0);
  analyzer failure commits empty analyzer.json;
  never-ran invocation sub-object is null in meta;
  attempt suffix consumed once any stage file written.
- Environment: LC_ALL=C compile/probe; LC_ALL=C +
  PYTHONUTF8=1 + PYTHONHASHSEED=0 analyzer; probe
  OMP_NUM_THREADS=2, other OMP_*/GOMP_* scrubbed;
  recorded in meta env in pinned order (probe %.6f
  and analyzer encoding are locale-dependent).
- Paths: cwd=repo root all invocations; probe
  out-path and analyzer argv repo-relative; stderr
  verbatim except disclosed redaction of absolute
  splits/dumpdir paths (no personal paths committed).
- Stability: HEAD==pinned_commit re-verified before
  gate/topk8 (intervening docs commit aborts);
  binary SHA re-hashed before each stage; splits/
  dump-set hashes re-verified after last invocation;
  binary loss = pre-invocation abort, restart calib
  under next suffix, no silent recompile-continue.
- Serialisation forms: wall_s Python f"{wall:.6f}";
  created_utc floored to seconds; meta json.dumps
  indent=2 ensure_ascii=False, wave-45 key order,
  UTF-8 LF one final newline, written last
  (completion marker); peak_rss_kib rusage as-is,
  byte sources ceil(bytes/1024).
- Validity additions: header gate_labelled false
  calib / true gate+topk8; usable_leaves==
  scored_usable at stride 1; all SHA-256 hex
  lowercase; dumpdir other-type entries (fifo/
  socket/device/hidden) abort; dump basename with
  ':', CR, LF or non-UTF-8 aborts pre-compile.
- Dump-effort read: reader committed in filled
  amendment; exactly one type:header line, first
  line of each dump, effort JSON integer; multiple/
  non-first headers pre-compile abort.
- Non-validity: per-leaf order beyond sort key is
  not a validity claim (unstable ties); analyzer
  extra fields ignored except rows/aggregates;
  per-stage checklist + MemAvailable recorded in
  reporting wave audit.
Execution still gated on recorded held-out 33/33; blanks
still not authorised.

## Wave-51 clarifications (blanks/gate unchanged)

- Meta env: schema 1 gains top-level `env` object
  (keys LC_ALL, OMP_NUM_THREADS, PYTHONUTF8,
  PYTHONHASHSEED in order, absent omitted per
  invocation class); wave-45 exact-key list amended
  (resolves contradiction with wave-50 recording).
  Wrapper SHA also recorded (`wrapper_sha256`).
- Compile failure: probe/analyzer do not run; empty
  stdout.jsonl + empty analyzer.json, no
  per-leaf.jsonl, meta probe/analyzer null;
  gate/topk8 meta omits `compile` entirely (not
  null). Analyzer floor-abort after probe:
  analyzer.json absent, analyzer null, attempt used.
- Environment whitelist only: PATH=/usr/bin:/bin,
  LC_ALL=C plus pinned per-invocation variables;
  PYTHONPATH/PYTHONHOME/LD_*/CPATH etc scrubbed.
  Whitelist recorded in meta env.
- Stability: splits SHA, dump-set SHA, dumpdir
  exact population re-verified immediately before
  every stage and after last invocation; mismatch
  before = pre-invocation abort, after = invalid.
- Peak RSS: probe/analyzer `rusage_children` only;
  compile single named tree method; proc_poll not
  permitted for calib probe (drives gate floor).
- Usable/guard/candidate-skip semantics and
  allow_arith=true exactly as
  tools/inherit_extended_probe.cpp at pinned commit
  (kind 3, len(primary)>=1024 [wave-62; was primary>=1024], guards/hole-exclusion as
  coded); any change is a new pin.
- Wrapper committed in filled amendment before
  porcelain snapshot, SHA in meta; operator kill
  signals child only, wrapper survives to write
  meta; no wall timeout (kill is only stop); stage
  files + binary path O_EXCL, symlinks abort.
- Input validation pre-compile (committed validator
  in filled amendment): splits JSON parses, keys
  unique, performer/split strings; every dump line
  JSON, type header first line only or leaf with
  required typed fields. Failure = pre-compile abort.
Execution still gated on recorded held-out 33/33;
blanks still not authorised.

## Wave-52 clarifications (blanks/gate unchanged)

- Meta env moves into each invocation sub-object
  (compile/probe/analyzer each exactly one `env`;
  wave-51 top-level `env` superseded). Env keys in
  order PATH, LC_ALL, OMP_NUM_THREADS, PYTHONUTF8,
  PYTHONHASHSEED, absent omitted; values wave-50/51
  (PATH=/usr/bin:/bin, LC_ALL=C, probe
  OMP_NUM_THREADS=2, analyzer PYTHONUTF8=1/
  PYTHONHASHSEED=0). Top-level key order wave-45
  list with `wrapper_sha256` after `dump_effort`;
  no other keys. [COINED env placement/PATH/key]
- No commit between compile and final stage (calib,
  gate, any topk8 uncommitted at pinned HEAD; all
  attempt files committed together after verdict/
  kill/abort). Reboot/crash mid-sequence disclosed
  in reporting audit with uncommitted hashes.
  [COINED commit timing; resolves HEAD-stability
  vs stage-commit contradiction]
- Validator equivalence: committed validator
  replicates probe substring extraction (load_splits;
  per-leaf get_int/get_array/nlms) and aborts
  pre-compile unless extracted=JSON-parsed exactly
  every .flac splits entry/dump leaf (probe breaks/
  truncates on spacing miss, defaults missing
  fields, narrows int64->int32/size_t). JSON rejects
  duplicate keys, non-integer numbers, bools in
  numeric fields; coeffs/cross_coeffs int32, frame/
  stream/order/shift/stream_bits/wasted/depth
  int32, segment_offset/len/warmup>=0, residuals
  int64. Required fields exactly residual_dump_header
  fields (header) and residual_dump_line fields
  incl. nlms sub-object (leaves);
  extra fields abort. Splits keys .flac/.wav;
  performer/split strings no quote/backslash/control.
  [COINED equivalence/ranges/extra-field rule]
- Accounting disclosure (no arithmetic change): base
  charges own-coeff header even leaves shipped
  form-0 (dumps no inherit flag; base != shipped
  bits there); ring push/age exactly as coded
  (kinds 3/4/5/7, coeffs.size()==order, order>=1,
  stream 0/1, regardless usable/guard; guard-skipped
  occupy age; inheriting re-push inherited coeffs);
  candidate bits retain leaf NLMS syntax/cascade,
  warmup at candidate order, entropy meta order=
  candidate order.
- Failure matrix: compile failure commits stderr,
  empty stdout.jsonl, empty analyzer.json, meta
  (compile present, probe/analyzer null,
  binary_sha256 null), no per-leaf. Wrapper pre-
  creates per-leaf O_EXCL empty after floor/hash
  checks, before probe start: per-leaf present
  (possibly empty/partial) every probe-started
  attempt. Analyzer floor-abort/compile failure=
  invalid attempts, retryable next suffix, bind no
  verdict. [COINED null/pre-create/retry]
- Wrapper/validator/dump-effort reader one committed
  file; wrapper_sha256 binds all. Floor/hash checks
  precede stage-file creation; creation consumes
  attempt. cgroup_peak only wrapper-created isolated
  cgroup, peak reset pre-compile; else proc_poll
  recorded interval enumerating descendants (shared
  cgroup would include held-out runner). Reporting
  audit records uname -m; no -march/-ffast-math
  beyond pinned flags (candidate ranking is double).
  [COINED single file/cgroup isolation]
- Wrapper performs validity checklist strict types
  (type(x) is int aggregate/count; blank per-leaf,
  duplicate keys, non-integer JSON invalid);
  analyzer acceptance alone never satisfies (it
  skips blanks, last-wins duplicates, accepts
  floats/bools).
Execution gated recorded held-out 33/33; blanks
not authorised.

## Wave-53 clarifications (blanks/gate unchanged)

- Accounting decision owed before blank-filling: probe
  warmup is charged at pre-wasted `stream_bits`, shipped
  warmup at effective width; cross context assumes
  non-swapped frames, stores kind-1 coded values, and
  entropy_effort=5 never tries mlp48. Either fix the
  probe and re-register before filling (code change =
  new pin; gate arithmetic unchanged, bits change), or
  freeze as-coded and disclose all four in the verdict
  record. No silent clarification either way. [COINED
  decision gate]
- Candidate semantics as coded, disclosed: top-K
  attempted, guard-skips not exact-scored/backfilled;
  applicable = payload non-null; candidate_skips counts
  unique candidate keys per leaf; excluded_guard counts
  only preliminary-pass leaves; ring entries may be
  format-illegal (shift/L1) and still occupy age/admit;
  candidate cross/pitch/synth discarded, entropy meta
  from scored leaf except order=candidate order.
- Wrapper: one committed file, stage-parent mode plus
  fresh measurement-child mode (exactly one target
  child; RUSAGE_CHILDREN there only). Filled amendment
  records wrapper path; expected labels/hashes/effort/
  byte totals/pinned commit are constants in the
  wrapper file; absolute splits/dumpdir paths are
  parent argv, local log only. Version/git/uname/hash/
  validator/effort checks run in the parent under the
  env whitelist, never in a measurement child; failure
  before stage-file creation is a pre-invocation abort.
  Wrapper exit: 0 valid stage, 3 invalid attempt,
  4 pre-invocation abort, 2 usage. Operator kill
  signals the target PID only (printed to operator
  log); signal recorded in reporting audit. [COINED
  architecture/interface/exit codes]
- Meta consolidated: top-level order is wave-45 list
  with `wrapper_sha256` after `dump_effort`, before
  `git_status_porcelain`, then `compile` (when
  present), `probe`, `analyzer`; no other keys.
  Invocation sub-object order exactly `argv`, `env`,
  `exit_code`, `wall_s`, `peak_rss_kib`,
  `peak_rss_method`. Env: compile PATH+LC_ALL; probe
  PATH+LC_ALL+OMP_NUM_THREADS=2; analyzer PATH+LC_ALL+
  PYTHONUTF8=1+PYTHONHASHSEED=0. Argv exactly:
  compile `["g++","-O3","-fopenmp","-std=c++20","-I",
  "core/include","tools/inherit_extended_probe.cpp",
  "-o","inherit-form2-<pinned7>"]`, compile_flags
  `-O3 -fopenmp -std=c++20 -I core/include`; probe
  `["env:OMP_NUM_THREADS=2","inherit-form2-<pinned7>",
  splits_label,dumpdir_label,"heldout","1",<per-leaf
  repo-relative>,"--inherit-only","--topk","3"|"8"]`
  plus `"--max-tracks","3"` appended, calib only;
  analyzer `["python3",
  "tools/inherit_extended_analyze.py",<per-leaf
  repo-relative>]`. Labels match
  `[A-Za-z0-9._/-]+`, no leading slash, `..`, colon,
  space or control. `binary_sha256` is 64 lowercase
  hex or null (compile failure/kill only); stage,
  pinned_commit (40 lowercase hex), hashes, counts,
  effort, versions, flags, env values are typed as
  named; wall_s >= 0, peak_rss_kib > 0. [COINED
  argv/env/label/type pins]
- Stability: before every stage and after the final
  invocation, HEAD == pinned_commit and tracked tree
  clean except untracked stage files created in this
  sequence (no modified/deleted tracked file, no other
  untracked file); mismatch before = pre-invocation
  abort, after = invalid. Cross-stage meta equality
  required for every top-level field except stage,
  created_utc and invocation sub-objects. Calib
  per-leaf rows are an exact multiset subset of gate
  rows; gate/topk8 denom/form0/leaves/
  inherit_applicable and per-row base/inherit are
  identical, codebook/incremental monotone; mismatch
  invalidates the later stage, no verdict. [COINED
  stability/consistency checks]
- Retry/failure: retry reruns the whole stage at the
  next suffix. Calib retry reusing the binary omits
  `compile` and uses the gate compile-stderr pointer
  line; recompile (compile failure/kill, binary loss)
  includes `compile`. Wrapper may delete only the
  pinned binary path, only if lstat shows a regular
  non-symlink file whose SHA-256 matches the recorded
  binary (or no binary was recorded, compile failure);
  symlink/other-type/SHA mismatch aborts the sequence,
  no deletion. Kill compile = compile-failure file
  set; kill probe = analyzer not run, analyzer.json
  absent, analyzer null; kill/fail analyzer =
  analyzer.json byte-verbatim partial stdout (empty
  only if no bytes; supersedes wave-50 empty-on-
  failure), analyzer present. Wrapper crash/reboot/
  disk-full after any stage file: attempt consumed,
  partials committed as-is, missing meta = invalid
  attempt, no reconstructed meta. Pre-existing stage
  file/symlink aborts before any invocation, no suffix
  consumed. Operator may terminate the sequence after
  any abort/invalid/4 h stop by committing attempt
  files + audit; that ends the pin, resume needs a
  new filled amendment. Topk8 only on a valid
  near-miss, decided by wrapper integer checklist.
  [COINED retry/failure/termination matrix]
- Validator: streaming, line by line, in the parent,
  after HEAD/status/version checks and a >=1 GiB
  MemAvailable check, before stage-file creation;
  floor rechecked before compile/probe/analyzer as
  pinned. Splits entries exactly performer+split;
  heldout .flac entries = 105, heldout .wav = 6, dump
  basenames exactly `<base>.jsonl` for the 105 .flac
  bases, calib-3 = bytewise first 3; base has no
  slash/quote/backslash/control/colon or leading dot.
  Dumpdir is a staged directory of exactly those 105
  regular files; byte-identical copies of existing
  dumps are allowed and staging provenance is recorded
  in the filled amendment, regeneration is not.
  Header/leaf/nlms field sets and types exactly
  residual_dump_header/residual_dump_line at the
  pinned commit (type/format exact strings,
  total_samples int-or-null, nlms bools only for
  enabled flags, constant_value int64, extra fields
  abort incl. nlms); conditional legality exactly
  codec validate_spec for kinds 3/4/5/7 and
  NLMS/signsign implications/tables, frame/stream/
  depth/decorr in format ranges, stream < channels,
  wasted < stream_bits, segment/array-length relations
  by kind, segment_offset+len overflow-free. Older
  dumps missing current fields abort pre-compile.
  Validator counts (total kind-3, usable, wasted>0)
  go in the reporting audit. [COINED validator/
  staging/count pins]
- Strict schemas: wrapper checks exact field sets and
  types (type(x) is int/bool/str/float as coded, null
  only where probe emits null) for all five stdout
  lines, per-leaf rows, and analyzer top-level/frame/
  track objects; analyzer extra fields invalidate
  (supersedes wave-50 ignore rule). Stderr redaction
  replaces exactly the absolute splits path with
  splits_label, dumpdir path with dumpdir_label, repo
  root with `.`, binary path with its basename; no
  other alteration. [COINED schema/redaction pins]
- Filled amendment is a dated section appended to
  this document recording filled_date (YYYY-MM-DD),
  wrapper path, staging provenance, and the committed
  audit path/commit recording held-out 33/33;
  execution HEAD is the commit containing filled
  amendment + wrapper, any later commit needs a new
  amendment. Reporting audit verdict record lists:
  attempt history, per-stage checklist + observed
  MemAvailable/floors, uname -m, validator counts,
  usable/scored/excluded_guard/candidate_skips/
  primary_mismatch/replay_mismatch/header_version_bad/
  dump_order_violations, frame/track aggregates,
  integer verdict arithmetic, kind-3 coverage, and
  the accounting disclosures above. [COINED
  amendment/audit pins]
- Compile RSS method is chosen in the filled
  amendment, no fallback after failure: cgroup_peak =
  wrapper-created child-only cgroup, peak reset
  pre-compile, parent outside; proc_poll:<ms> = sum
  of descendant RSS sampled at that interval from
  before exec to after wait, missed-peak disclosed.
  Meta validity: compile method is one of those two,
  probe/analyzer exactly rusage_children. [COINED
  RSS semantics]
Execution gated recorded held-out 33/33; blanks
not authorised.

## Wave-54 accounting decision analysis (owner decision
OPEN; blanks/gate unchanged)

Evidence (coordinator cross-checked): probe charges
warmup at pre-wasted width in both arms
(tools/inherit_extended_probe.cpp base
`warmup * lf.stream_bits`, candidate
`warm * lf.stream_bits`); shipped write_leaf warmup
uses effective width `frame.stream_bits[s] - wasted`
(core/src/codec.cpp). Probe overcharges
`warm * wasted` bits per arm, only where warmup is
nonzero (frame-start leaves; warmup_count returns 0
once segment_offset >= order, kind-7 section-history
excepted). Cross non-swapped assumption, kind-1
cross store, entropy_effort=5 never trying mlp48
(needs >=8) verified as coded wave 53/54.

Bias (derived, NOT measured; magnitude needs dumps):
equal warmup counts cancel in the numerator but
inflate the base denominator, diluting the gate
ratio (conservative); candidate order above base at
frame start is penalised extra (conservative),
below base flattered (anti-conservative). Net sign
unverifiable without dumps. Cross/kind-1/mlp48 have
no signed bound from source.

Option (i) fix + re-register: change both charging
sites to `(lf.stream_bits - lf.wasted)`; dated
re-registration amendment before blank-filling
(probe code change = new pin), gate arithmetic
unchanged, all bits change. Nothing measured is
invalidated (probe never compiled/run). Fix-scope
for cross/kind-1/mlp48 is part of the decision:
kind-1 exclusion is one filter; swap-aware cross
needs dump decode-order fields (presence
unverified); mlp48 needs entropy_effort>=8 in both
arms, changing the incumbent definition/runtime.
Option (ii) freeze as-coded + disclose all four:
zero churn, but the verdict gates on mis-priced
bits; a kill in the 0.02-0.03% band could be a
dilution/order artefact and a kill is binding,
whereas a pass only authorises the whole-file
trial where exact shipped accounting arbitrates.
Asymmetry: mispricing can wrongly kill, cannot
wrongly ship.
RECOMMENDATION (not authorisation): (i) warmup fix
at minimum, cross/kind-1/mlp48 disclosed rather
than fixed unless owner directs otherwise. Owner
must choose (i)/(ii) and fix-scope before
blank-filling. Execution gated recorded held-out
33/33; blanks not authorised.

Wave-55 verification/refinements (owner decision
still OPEN; blanks not filled): warmup overcharge
is warm*wasted per arm, zero when wasted=0;
nonzero warmup requires segment_offset < order
(core/src/codec.cpp:2821-2836), i.e. leaves near
frame start, not only offset 0; shipped effective
width is passed by callers (frame.stream_bits[s]
- wasted, codec.cpp:9373,9684,9770), write_leaf
writes its parameter verbatim (:4251-4252);
kind-7 section-history exception inapplicable to
scored arms (base/candidate kind=3,
section_history=false, tools/
inherit_extended_probe.cpp:740-752). Gate
numerator min(base,inherit) -
min(base,inherit,codebook) (probe:888-900) makes
codebook-vs-min(base,inherit) the operative warmup
comparison (wave56 correction: when base<inherit
it is codebook-vs-base, not codebook-vs-inherit);
differing warm counts can switch the
min() arm; cancellation is exact only when the two
min() terms share the same warm count; net sign
unverifiable without dumps (wave-54 conclusion
stands, pairwise framing understated mechanism).
Swap-aware cross fix is impossible from existing
dumps: residual_dump_line emits no swap/decode-
order field (codec.cpp:2755-2805) and
decorrelation_mode is frame.mode, not swap flag
(:9318,9761; swap is frame mode 7 :9262-9289);
fixing cross properly needs a new dump field +
regenerated dumps, which this protocol forbids
(regeneration voids it; staging byte-identical
copies only) — option (i) cross scope is
disclose-or-re-register-from-scratch, not a probe
patch. Kind-1 exclusion remains one filter from
already-loaded predictor_kind. Remaining gaps
pinned, not filled: G1 wrapper/validator/dump-
effort reader do not exist in tools/ (owed inside
filled amendment); G2 validator "exactly
validate_spec" not literally implementable
(kind-7 lag bound needs spec.section_history,
absent from dumps; legality/format ranges and
NLMS tables code-only, unenumerated); G3
validator usable-count scope undefined (probe
hole/guard/primary-replay logic); G4 strict-schema
field sets unenumerated (analyzer strata_by_*/
top_tracks[] unenumerated in this protocol --
named in tools/inherit_extended_analyze.py:112-119); G5 calib-retry compile-
stderr pointer ambiguous for calib3-a2; G6 no
consolidated meta/validity enumeration (scattered
waves 41-53). Owner must still choose fix-vs-
freeze + fix-scope before blank-filling; execution
gated recorded held-out 33/33.

## Wave-57 clarifications/corrections (owner decision
still OPEN; blanks/gate unchanged)

The wave-55 paragraph and inline wave-56 correction
above sit under the wave-54 heading; this section
governs where they conflict. Corrections verified
against code at 2b21c8a; no blank filled, no compile
or run authorised, execution gated recorded
held-out 33/33.

- Swap correction (supersedes wave-55 "impossible"):
  no explicit swap/decode-order field exists
  (residual_dump_line core/src/codec.cpp:2755-2804;
  decorrelation_mode is frame.mode :9318,9761), but
  the HEAD writer appends dump records in decode
  order (mode_records insert :9392-9394; cross
  stored from first-decoded stream, di==0,
  :9382-9389): plain frames list stream 0 first,
  swapped frames stream 1 first (decode_order
  :9285-9291), and the DP path never swaps
  (s=0 then 1, cross to s=1 only, :9574,9589-9590).
  First-stream-per-frame in dump order therefore
  encodes swap in principle for stereo frames with
  both streams present; the probe retains
  dump_index (tools/inherit_extended_probe.cpp:250)
  but processes sorted with stream-0 cross only
  (:318-323,385-388). This inference must NOT be
  used unless the filled amendment pins dump
  generation provenance (commit/writer order
  invariant; existing dumps predate the cascade and
  their writer version is unverified) and the
  validator checks per-frame record contiguity and
  both-streams-present, aborting/declaring unknown
  otherwise (mono frames carry no swap information
  and no cross). Absent that pin, cross remains
  disclose-or-re-register. Option (i) cross scope
  is reopened accordingly: warmup fix + kind-1
  filter + order-inferred swap (provenance-pinned)
  vs freeze-and-disclose; owner decides.
- Base warmup pin: base charges the dump `warmup`
  field (probe :267,680), candidate arms recompute
  warmup_count (probe :755-756); the probe never
  checks their equality for the base spec. The
  validator must abort pre-compile unless every
  kind-3 leaf satisfies warmup ==
  min(segment_len, max(0, order - segment_offset))
  (kind-3 case of warmup_count, codec.cpp:2821-
  2836; shipped writer :7381-7382), or the verdict
  record must disclose base warmup as
  dump-asserted, not recomputed. [COINED validator
  relation] Warmup bias per leaf is exactly
  (warm_form0 - warm_union) * wasted in the
  numerator; cancellation is exact iff the two
  min() terms share a warm count or wasted=0.
- Kind-1 cross, precise: shipped cross store skips
  entropy_method<0 (codec.cpp:9385,9776) and kinds
  0/1 return -1 (:4168-4175); the probe stores
  stream-0 kind-1 verbatim coded values unfiltered
  (probe :318-323; kind-0 coded is empty, no-op).
  The fix is one predictor_kind filter in the
  probe cross store, but it does not by itself fix
  swapped frames, whose cross source is stream 1.
- G4 narrowed (analyzer schema enumerated from
  tools/inherit_extended_analyze.py:104-123, not
  112-119): top-level exactly rows, frame, track,
  tracks_with_incr_gt0, tracks_total,
  max_track_share_of_incr, top_tracks (<=10 of
  {track, incr_frame_bits, denom_bits,
  share_of_incr}), strata_by_header_frame_samples,
  strata_by_frame_samples (string keys, values are
  finish objects), gate_frame_pct,
  gate_pass_ge_0.03pct; frame/track/strata values
  exactly the finish() fields (:64-77): denom_bits,
  form0_bits, union_bits, incremental_bits,
  incremental_pct, form0_pct, leaves,
  inherit_applicable, codebook_applicable,
  codebook_admitted, codebook_wins_base, age_hist,
  best_age_hist. Strict types per wave-53 (ints,
  pct/share floats, gate_pass bool, hists 31 ints);
  any extra/missing field invalidates. Remaining
  G4 scope: stdout five-line and per-leaf row
  schemas, still unenumerated.
- G5 pinned: the compile-stderr pointer line in
  any stage that did not compile names the exact
  attempt that did, exactly
  `(compile stderr recorded in the <stage> attempt
  file; not repeated)` with <stage> including its
  attempt suffix (e.g. calib3-a2); this supersedes
  the wave-45 fixed wording for calib retries and
  gate/topk8 alike. [COINED pointer text]
- G1/G2/G3/G6 unchanged and still owed. Owner
  must still choose fix-vs-freeze + fix-scope
  (now including provenance-pinned swap inference)
  before blank-filling.

## Wave-58 clarifications/corrections (owner decision
still OPEN; blanks/gate unchanged)

Corrections to wave-57, verified against code at
eaa46fe; no blank filled, no compile or run
authorised, execution gated recorded held-out 33/33.

- Citations: analyzer finish() fields are
  tools/inherit_extended_analyze.py:56-70 (not
  64-77); probe sorted order is
  tools/inherit_extended_probe.cpp:527-542 (cross
  store :318-323, entropy recipient :385-388);
  shipped warmup assignment core/src/codec.cpp:7382.
- Warmup: the equality relation is code-grounded
  (warmup_count kind-3 case, codec.cpp:2821-2836),
  not [COINED]. [COINED] The filled amendment must
  record, before compile, abort (default) or
  disclose for any scored usable kind-3 leaf
  violating it; unscored/non-usable violations are
  counted in the reporting audit only. Dump warmup
  also sets cross-store and entropy offsets
  (probe:321,384), not only the charge. Bias
  correction: (warm_form0-warm_union)*wasted is
  the exact warmup-charge component only, given
  unchanged min() arm selection; denominator
  dilution and arm-switching are separate, and
  warm counts for null inherit/codebook arms are
  the base warm count. (Wave-57/WAVE57_AUDIT
  unqualified "exactly" superseded.)
- Swap inference, if owner selects it, requires
  all of: header channels==2; per (dump file,
  frame) a contiguous dump_index interval forming
  at most two stream blocks, first block =
  first-decoded stream, second block the other
  stream, no interleaving/revisit; provenance
  recorded in the filled amendment (writer commit
  range where decode-order append held, dump
  generation commit/effort) covering plain/swap,
  DP, and sparse-lane inner paths. Any failure =
  swap unknown for that frame: cross disclosed or
  re-registered, never inferred. Mono and
  channels>2 carry no inference. Adoption also
  changes the cross recipient to the
  second-decoded stream (probe:385) and the
  measured-quantity description; both are part of
  the owner fix-scope decision.
- Kind-1 filter predicate is predictor_kind>=2 in
  the cross store of the first-decoded stream
  (equivalence to entropy_method<0 is HEAD-writer
  only; probe does not load entropy_method).
- G4 types pinned: rows/tracks_*/finish counts
  and bits are ints; incremental_pct, form0_pct,
  gate_frame_pct, max_track_share_of_incr,
  share_of_incr are floats (incl. 0.0);
  gate_pass_ge_0.03pct bool; hists 31 ints;
  top_tracks track str, incr/denom ints, ordered
  by decreasing incr_frame_bits, ties by first
  row occurrence; strata keys are decimal integer
  strings ("None"/non-decimal invalidates).
  Field order is not significant; field sets are
  exact. Stdout five lines and per-leaf rows are
  enumerated from probe:936-960,1061-1067,
  1152-1181,1185-1210 (header/counts/frame/track/
  gate field sets and types as coded; per-leaf
  20 fields, inherit/codebook bits and ages
  int-or-null, all other fields int except track
  str); extra/missing fields invalidate.
  [COINED strictness; enumerations code-grounded]
- G5: pointer names the attempt that produced
  the reused binary (SHA-256 matched), full
  attempt name, exactly
  `(compile stderr recorded in the <attempt>
  attempt file; not repeated)` plus one newline,
  no blank line. No pointer exists before a
  binary-producing compile; a stage that compiled
  holds verbatim stderr. [COINED pointer text]
- G1/G2/G3/G6 unchanged and still owed. Owner
  must still choose fix-vs-freeze + fix-scope
  (warmup, kind-1 filter, provenance-pinned swap
  inference, mlp48) before blank-filling.

## Wave-59 clarifications/corrections (owner decision
still open; blanks/gate unchanged)

Docs-only; no probe run, no ratio claim. Corrects
wave-58 note where it conflicts.

- G4 per-leaf field count is exactly 21, not 20:
  emitter `tools/inherit_extended_probe.cpp:
  1152-1181` writes track, frame, stream, seg_off,
  seg_len, frame_samples, header_frame_samples,
  order, shift, n_primary, base_bits,
  inherit_frame_bits, codebook_frame_bits,
  codebook_frame_age, inherit_track_bits,
  codebook_track_bits, codebook_track_age,
  union_frame_bits, union_track_bits,
  incr_frame_bits, incr_track_bits (counted
  wave 59). `inherit_*_bits`, `codebook_*_bits`,
  `codebook_*_age` int-or-null (only codebook has
  ages; no inherit age field); track str; all
  other fields int. A strict validator built on
  "20" rejects every genuine row.
- Warmup scope corrected: dump warmup sets
  cross-store offset (probe:321), base entropy
  offset (probe:680-681 via :384), reconstruction
  positions (probe:566-577) and primary positions
  (probe:404); candidate entropy offset uses
  recomputed warmup (probe:755-756,764-769), not
  dump warmup. Cross store has no kind filter
  (probe:318-323), so abort/disclose scope must
  cover every leaf whose dump warmup can affect a
  scored leaf through cross-store/reconstruction,
  or amendment must prove no such leaf violates
  the equality for its kind — "unscored/non-usable
  counted in audit only" does not bound effect.
- Swap inference restored to both-streams-present:
  per (dump file, frame) exactly two stream
  blocks, streams exactly {0,1} in some order,
  contiguous dump_index interval, no
  interleaving/revisit; one block, empty frame, or
  stream outside {0,1} = swap-unknown (wave-58
  "at most two blocks" admitted the ambiguous
  single-block case). Exactly one header line,
  first in file, channels==2 required; probe must
  load `channels` (currently loads only
  version/frame_samples, probe:241-245). Under
  adoption entropy meta `stream` remains original
  stream index (codec.cpp:9368,9591; probe
  meta_of :365); cross source is first-decoded
  with predictor_kind>=2 filter + dump-warmup
  offset [pin].
- G4 strictness pins [COINED]: JSON true/false is
  not an int (Python bool is int subclass;
  analyzer tools/inherit_extended_analyze.py:
  28-50 would silently sum booleans — validator
  must reject bool explicitly); stdout scope/
  gate/note literal values and %.6f pct textual
  equality pinned; per-leaf row order sorted
  track/frame/stream/seg_off with ties broken by
  seg_len then order [COINED] so analyzer
  top_tracks tie order is deterministic.
- Warmup-bias tie attribution [COINED]: when
  base==inherit or form0==codebook bits but warm
  counts differ (probe:887-891 value-only min),
  bias accounting attributes base, then inherit,
  then codebook.
- G5 attempt-name grammar pinned [COINED]:
  `<stage>-a<n>` (e.g. `calib3-a2`, wave-57
  example); pointer names the attempt, not the
  stderr filename
  (`inherit-form2-<stage>-<pinned7>.stderr.txt`).
- Owner must still choose fix-vs-freeze + fix-scope
  (warmup, kind-1 filter, provenance-pinned swap
  inference, mlp48) before blank-filling; G1/G2/
  G3/G6 unchanged and still owed.

## Wave-60 clarifications/corrections (owner decision
still open)

Wave-59 headline corrections verified against code
(21 fields probe:1152-1181; warmup scope; swap
exactly-two-blocks). Gaps pinned [COINED] where
marked; owner fix-vs-freeze + scope still OPEN,
G1/G2/G3/G6 owed. No execution, no ratio claim.
- G5 naming: `attempt := <stage>-a<n>`, stage in
  {calib3,gate-topk3,gate-topk8}, n>=1, no leading
  zeros [COINED]; all filenames
  `inherit-form2-<attempt>-<pinned7>.*`; pointer
  names `<attempt>` (wave-59 reused `<stage>`
  inconsistently with the filename definition).
- Row order: actual sort is 4 keys, unstable
  (probe:1089-1096); seg_len/order tiebreak is
  unimplemented and cannot determine analyzer
  top_tracks ties (per_track insertion is
  alphabetical, stable sorted breaks ties
  alphabetically). Pin instead: reject duplicate
  (track,frame,stream,seg_off) rows [COINED];
  top_tracks tie = alphabetical.
- Strict JSON beyond bool: reject duplicate keys,
  NaN/Infinity, integral floats via
  object_pairs_hook + parse_constant + exact type
  checks. Codebook age in [2,32] when bits
  non-null (probe:117-118,813).
- Stdout literals enumerated: scope in
  {frame,track}, gate "frame_incremental_pct>=0.03",
  note "pass authorises whole-file 20s trial only"
  (probe:1199-1209); %.6f checked by raw-text regex
  + recomputation in probe division order.
- Swap adoption completed: flip store key to
  first-decoded and recipient predicate to
  second-decoded, not cross source only; header
  must be exactly one, first, format=
  "flitzsound-residual-dump", version=1
  (validator-enforced; append mode/probe accept
  headers anywhere). Swap-unknown (incl. zero-leaf
  stream) => cross disclosed/re-registered, never
  inferred.
- Warmup residuals: cross-store overlap overwrites
  last-wins in dump order — collision scope must
  abort/disclose; candidate cross offset uses
  recomputed warmup against dump-warmup-offset
  residuals (state mismatch, plain and swapped);
  usability guards key on dump warmup; non-kind-3
  leaves contribute reconstruction warmup values.
- Histogram ties as coded (strict <): codebook tie
  counts in best_age_hist only, never
  admitted/wins.

## Wave-61 clarifications/corrections (owner decision
still open; blanks/gate unchanged)

Docs-only; no compile/run authorised, execution gated
recorded held-out 33/33, no ratio claim. Corrects
wave-60 where it conflicts; closes G3 [superseded wave-62/63] (usable-count
scope). G1/G2/G6 still owed; owner fix-vs-freeze +
scope (warmup, kind-1 filter, provenance-pinned swap
inference, mlp48) still OPEN before blank-filling.
- Strict JSON scoped: duplicate keys and
  NaN/Infinity rejected everywhere; integral floats
  rejected only in int-typed fields. Float-typed pct/
  share fields accept integral values (stdout %.6f
  0.000000; analyzer 0.0). [supersedes wave-60]
- Histogram ties precise (probe:450-461): codebook
  == form0 counts best_age_hist, never
  admitted/age_hist; codebook_wins_base counts iff
  codebook < base (so a form0-tie below base wins).
  Codebook age null iff codebook bits null, each
  scope; non-null age in [2,32]. [aggregates excluded, wave-62]
- Row order: validator requires per-leaf rows
  non-decreasing in (track,frame,stream,seg_off)
  and rejects duplicate keys [COINED]; only then is
  analyzer top_tracks tie order alphabetical
  (first-occurrence insertion + stable sort).
- G3 usable scope enumerated as coded
  (probe prepare/prepare_frame): a leaf is usable
  iff it passes, in this exact sequential order:
  (1) preliminary, silently skipped/uncounted:
  kind==3, coeffs non-empty, primary>=1024 [superseded wave-62/63: len(primary)>=1024],
  len(warmup_values)==warmup,
  len(coded)==len(primary) (probe:645-649);
  (2) guard, counted excluded_guard: 1<=order<=32,
  len(coeffs)==order, 0<=shift<=31, stream in
  {0,1}, warmup+len(primary)==seg_len
  (probe:653-659; kMaxLpcOrder=32 codec.cpp:51);
  (3) reconstruction hole check, silently skipped:
  hist=min(64,seg_off) and every position in
  [seg_off-hist, seg_off+seg_len) known
  (probe:591-603,661). Known-ness is built in
  sorted (frame,stream,seg_off,dump_index) order
  (probe:528-542): warmup values verbatim for
  i<min(warmup,seg_len) if present, later writes
  overwrite earlier (probe:566-571); kind-3 leaves
  with order>=1 and len(coeffs)==order (no
  order-max/shift/stream check at this stage)
  reconstruct primary positions whose `order`
  history samples are all known, skipping
  individual unknown-history positions
  (probe:572-585); non-kind-3 leaves contribute
  warmup only [superseded wave-62/63]. (4) primary replay exact:
  primary_const(coeffs)==primary, else counted
  primary_mismatch (probe:662-666). Coded replay
  mismatch is counted, never excludes
  (probe:671-673). usable_leaves counts survivors;
  at stride 1 scored_usable==usable_leaves
  (probe:638-642,673-677).
- Validator coverage accounting [COINED]: report
  total kind-3 leaves partitioned disjointly by
  first failing stage above (preliminary / guard /
  hole / primary_mismatch / usable); the five
  counts must sum to total kind-3. This is the
  kind-3 coverage denominator; no coverage floor
  is claimed. excluded_guard/primary_mismatch
  validator counts must equal probe counts;
  preliminary/hole counts have no probe
  counterpart and are audit-only.

## Wave-62 clarifications/corrections (owner decision
still open; blanks/gate unchanged)

Docs-only; no compile/run authorised, execution gated
recorded held-out 33/33, no ratio claim. Retracts
wave-61 "closes G3": G3 scope is enumerated, not
closed. G1/G2/G6 and G3 residual pins below owed;
owner fix-vs-freeze + scope (warmup, kind-1 filter,
provenance-pinned swap inference, mlp48) OPEN.
- Reconstruction contributors are all dump leaves
  (prepare_frame precedes preliminary/guard checks,
  probe:643-644): every leaf writes warmup values
  for i<min(warmup,seg_len) if present; kind-3
  leaves with order>=1 and len(coeffs)==order
  additionally write pos=seg_off+warmup+i for
  i<len(primary), breaking at pos>=x.size(), only
  where pos>=order and all order history samples
  are known; later writes overwrite earlier.
  x extent per (frame,stream) is max
  seg_off+seg_len over all leaves in that stream
  (probe:551-560), so non-kind-3 leaves affect
  reconstruction bounds, not warmup only.
  Preliminary/guard-failing leaves still contribute.
- Preliminary is len(primary)>=1024 (not
  primary>=1024). replay_mismatch counts only
  leaves passing stages (1)-(4) (probe:662-673).
  Per-leaf row codebook_frame_age/codebook_track_age
  is null iff corresponding codebook_*_bits is
  null; non-null age in [2,32] (aggregates excluded
  from wave-61 age-null statement).
- A leaf passing stages (1)-(3) with
  hist+warmup<order must abort pre-compile
  (primary_const would read before x start,
  probe:398-406); disclosure does not cover it.
  Validator replication of reconstruction/primary
  values additionally requires owed G2 shift/ [G2 scope corrected wave-63]
  coefficient/value bounds (unchecked lpc_predict
  magnitudes probe:572-585); G3 is not validator-
  implementable standalone until G2 is pinned.

## Wave-63 clarifications/corrections (owner decision
still open; blanks/gate unchanged)

Docs-only; no compile/run authorised, execution gated
recorded held-out 33/33, no ratio claim. This section
governs over wave-61/62 where they conflict (G3
closure, preliminary, age-null scope, non-kind-3
contribution). G1/G2/G6 and G3 residuals owed; owner
fix-vs-freeze + scope OPEN.
- G2 scope corrected: G2 `validate_spec` legality
  (codec.cpp:8542-8613: order 1-32, shift 8-20,
  coefficient sum-abs) bounds no warmup_values/
  primary/reconstructed-x magnitude, so wave-62
  "G2 shift/coefficient/value bounds" was
  misassigned. Bounds/abort apply pre-compile to
  EVERY kind-3 reconstruction contributor
  (kind==3, order>=1, len(coeffs)==order)
  regardless of preliminary/guard/usability/stream
  bucket [COINED scope]: a contributor with shift
  <0 or >=64 is UB in the probe itself
  (lpc_predict 1ll<<(shift-1), acc>>shift;
  spec.shift=lf.shift pre-guard), and unbounded
  dump values can signed-overflow the int64
  coefficient*history accumulation (probe:583).
  Explicit int64-safe bounds on warmup_values,
  primary, reconstructed x, and accumulation, or
  abort outside them, are OWED.
- Contributor position pos=seg_off+warmup+i
  (probe:576-578, size_t) requires an overflow
  precondition: abort pre-compile unless
  seg_off+warmup+len(primary) is overflow-free in
  size_t for every kind-3 contributor [COINED];
  a wrapped pos bypasses the pos>=x.size() break
  and a big-int validator would diverge. Extent
  formula relies on the segment_offset+len
  overflow pin; cite it.
- "Later writes overwrite earlier" means sorted
  (frame,stream,seg_off,dump_index) order
  (probe:528-542,561), not dump order (contrast
  cross-store last-wins); contributors affect only
  their own (frame,stream) bucket (probe:554,
  563-565) -- a stream not in {0,1} contributor is
  isolated from usable leaves but still executes
  lpc_predict, so the bounds above still apply.
  Extent is over all leaves in that (frame,stream)
  bucket.
- [SUPERSEDED wave-64/65] hist+warmup<order abort is [COINED], subsumed by
  the wave-57 warmup-relation abort branch
  (unreachable for stage-(1)-(3) survivors there),
  operative only under its disclose branch.
- G3 residual enumeration now also includes the
  bounds/overflow/order pins above; G3 remains
  enumerated, not closed, and not validator-
  implementable standalone until bounds are pinned.

## Wave-64 clarifications/corrections (owner decision
still open; blanks/gate unchanged)

Docs-only; no compile/run authorised, execution gated
recorded held-out 33/33, no ratio claim. This section
governs over wave-61/62/63 where they conflict.
G1/G2/G6 and G3 residuals owed; owner fix-vs-freeze
+ scope OPEN (analysis only, text does not decide).
- hist+warmup<order abort corrected: [COINED] and
  operative under BOTH wave-58 warmup-relation
  branches for every stage-(1)-(3) survivor (scored
  or not, usable or not), because primary_const
  (probe:662-666) executes before usability is
  known; unreachable only where the relation is
  enforced pre-compile for that leaf. Wave-63
  subsumption claim is retracted (circular: wave-58
  abort branch covers scored usable leaves only).
- Bounds enumeration extended (not completed):
  wave-52 already pins coeffs/cross_coeffs int32,
  frame/stream/order/shift/stream_bits/wasted/
  depth int32, segment_offset/len/warmup >=0
  (protocol wave-52); wave-53 validator
  pin (conditional legality exactly validate_spec
  kinds 3/4/5/7, segment_offset+len overflow-free)
  already applies to every kind-3 contributor
  subject to G2 implementability (kind-3 order/
  shift/sum-abs part is implementable). Pin-owed
  vs implementation-owed (G1) must not be
  conflated: wave-52 pins above are implementation
  obligations, not new pins. Still OWED explicitly:
  kind int truncation (probe:255; frame cast
  probe:252, coeffs cast probe:268-269, decorr/
  NLMS-field truncation probe:254-256/287-307);
  get_int stoll exceptions / get_int_after overflow
  (probe:155-174), get_array strtoll clamping
  (probe:186-193); extent magnitude (overflow-free
  is not bounded; resize(need) probe:557-558 can
  OOM); primary+prediction addition overflow
  (probe:583) and primary_const subtraction
  overflow x[pos]-prediction (probe:405), distinct
  from accumulation; cross-store seg_off+warmup+i
  overflow (probe:321), entropy offset (probe:384).
  Rounding: wave-53 pin enforces shift 8-20 for
  kind-3, closing the conditional; acc+rounding
  overflow depends on acc magnitude at any shift;
  UB boundary shift<0 or >=64 already wave-63.
- Position precondition exacted: abort unless
  seg_off+warmup+max(0,len(primary)-1) is
  overflow-free [COINED]; extent relies on wave-53
  segment_offset+len overflow pin (validator bullet
  above). Bucket isolation scoped: stream not in
  {0,1} contributor is isolated from usable leaves'
  reconstruction, ring and cross context; it still
  affects frame_samples/strata via frame_len
  (probe:311-317, emitted per scored usable row),
  enlarges cross0 allocation (probe:317, OOM
  surface), and participates in dump-order/
  frame-revisit counting (probe:613-634).
- Inline tags added in place this wave: wave-61
  primary>=1024 line, age-null line, and "requires
  owed G2 shift/coefficient/value bounds" line.
  Governing clause stands where tags are absent.
- G3 remains enumerated, not closed, not validator-
  implementable standalone until bounds pinned.

## Wave-65 clarifications/corrections (owner decision
still open; blanks/gate unchanged)

Docs-only; no compile/run authorised, execution gated
recorded held-out 33/33, no ratio claim. This section
governs over wave-58/61/62/63/64 where they conflict.
G1/G2/G6 and G3 residuals owed; owner fix-vs-freeze
+ scope OPEN (analysis only, text does not decide).
- hist+warmup scope corrected: wave-64 "unreachable
  only where the relation is enforced pre-compile"
  is retracted. Stage-(2) caps order <=32
  (probe:653-657) and hist=min(64,seg_off)
  (probe:591), so seg_off>=32 alone gives
  hist>=order regardless of the warmup relation;
  only a too-small warmup can trigger the abort.
  Governing clause extended: wave-64 also conflicts
  with wave-58 "unscored/non-usable violations are
  counted in the reporting audit only", and the
  retracted wave-63 subsumption line now carries an
  inline superseded tag (added this wave).
- Pin-owed vs implementation-owed conflated again
  in wave-64, corrected: frame/coeffs casts listed
  "still OWED" are already wave-52 int32 pins;
  kind/decorr/enabled-NLMS/signsign truncation is
  already pinned by wave-53 via validate_spec kind
  0-7 and NLMS/signsign tables (core codec.cpp).
  Residual pin-owed is narrower: DISABLED NLMS/
  signsign fields, cast unconditionally
  (probe:287-307) but ignored when disabled
  (probe header-bits/meta paths). Citation slip
  corrected: kind cast is probe:256, not :255
  (decorr probe:254-255).
- Entropy-offset overflow is already closed, not
  owed: both call sites only -- base
  warmup+len(primary)==seg_len with len(primary)
  >=1024 (probe:645-657) and candidate warm<seg_len
  (probe:755-769) -- so seg_off+warm <
  seg_off+seg_len, overflow-free under the wave-53
  segment_offset+len pin. Same logic closes
  shift-UB: wave-53 shift 8-20 for kind-3 makes it
  implementation-owed only, as for rounding; wave-64
  listing both as owed pins is retracted.
- Bounds enumeration still incomplete (extended,
  not completed): candidate subtraction
  x[pos]-prediction (probe:422, distinct from
  probe:405); bits arithmetic warmup*stream_bits,
  payload, hdr-cb-3+pay, incr subtraction
  (probe:680,762-763,780,891); cross-store zigzag
  -residual UB at INT64_MIN (codec.cpp CrossResiduals
  ::store; coded residuals only int64-pinned) -- a
  wrapped index aliases an in-bounds slot rather
  than going OOB, consequence stated; frame_samples
  size_t->int64 cast (probe:315-316) and x.assign
  size_t->long casts (probe:601-603), distinct from
  extent-OOM. Residuals OWED.
- Position precondition not exact: for empty
  primary no pos is computed, yet the wave-64
  formula still demands seg_off+warmup overflow-free
  -- conservative, not "exacted". Scope to
  len(primary)>0 or drop "exacted": OWED choice,
  text does not decide.
- Bucket isolation conditioned on channels:
  wave-53 pins stream<channels, so stream not in
  {0,1} is only reachable pre-validator or with
  channels >=3; also such a leaf shifts scored-
  stride counting (probe:640-641, no effect at
  pinned stride 1). Both scopings added; wave-64
  unconditioned statement corrected.
- G3 remains enumerated, not closed, not validator-
  implementable standalone until bounds pinned.
  Probe never compiled/run; execution gated
  recorded held-out 33/33.

## Wave-66 clarifications/corrections (owner decision
still open; blanks/gate unchanged)

Docs-only; no compile/run, execution gated recorded
held-out 33/33, no ratio claim. Governs over
wave-58/61/62/63/64/65 where they conflict.
- hist exact boundary: seg_off>=32 sufficient, not
  exact. Stage-(1)-(3) survivor hist=min(64,seg_off),
  order<=32: abort iff seg_off<order and
  warmup<order-seg_off; seg_off>=order safe. Scope:
  every stage-(1)-(3) survivor, scored or not
  (unscored reach primary_const probe:644-666).
  Candidate analogue: no hist abort owed;
  primary_cand safe, warm recomputed (probe:755-759).
- Disabled-field residual corrected: validate_spec
  checks signsign whenever use_signsign, even if
  !use_nlms; stage2 only inside use_nlms&&use_nlms2.
  Pin-owed exactly: !use_nlms: nlms_order/mu_q14,
  stage2_order/mu_q14 even if stage2_enabled, plus
  signsign only if !use_signsign; use_nlms&&!use_nlms2:
  stage2; use_nlms&&!use_signsign: signsign.
- decorr/format ranges not pinned by validate_spec
  (no decorr check; wave-53 ranges unenumerated G2).
  stream=-1, negative frame/wasted pass literal
  checks. Enumerate owed: 0<=frame<=INT32_MAX,
  0<=stream<channels, depth 0..32, inner
  decorrelation_mode 0..4, 0<=wasted<=31,
  wasted<stream_bits, stream_bits derivation.
  Until then decorr/bucket claims G2-owed, not pinned.
- Zigzag split: CrossResiduals::store bounds-checks
  index; INT64_MIN is signed UB in -residual at
  correct index, not aliasing. Aliasing is separate
  seg_off+warmup+i size_t wrap (probe:321). Same -r
  UB in entropy sites codec.cpp:297,688,1614,2201.
- Position precondition exact: kind-3 contributor,
  len(primary)>0: seg_off+warmup overflow-free only
  (break at pos>=extent bounds later positions).
  Drop +max(0,len(primary)-1); empty and huge-warmup
  conservative cases both resolved by this form.
- Bits/cast enumeration extended: base three-term
  addition, payload product+entropy addition,
  bits+=ue_bits, entropy_bits/warmup/warm size_t->
  int64 casts, denom/form0/uni aggregates,
  incremental=form0-uni, denom-form0, mode-3 cross
  size_t->long cast codec.cpp:1373. Extent bound
  closes only if it caps extent/bits/aggregates.
- Value bound must cover primary_const/primary_cand
  and every cascade stage input/output: NLMS
  residual-prediction subtractions and entropy
  zigzag/Rice quotient accumulation, or abort
  outside a stated safe magnitude.
- G1/G2/G6+G3 residuals owed; G3 enumerated not
  closed; probe never compiled/run.

## Wave-67 clarifications/corrections (owner decision
still open; blanks/gate unchanged)

Docs-only; no compile/run, execution gated recorded
held-out 33/33, no ratio claim. Governs over
wave-57/58/59/60/61/62/63/64/65/66 where they
conflict (wave-66 governs list omitted 57/59/60).
- Entropy -r UB sites reachable from probe scoring:
  codec.cpp:297,373,688,1538,1614,2201 (2201 only
  if mode-3 trial wins; 1614 bundled-conditional;
  1538 mode-3 submode 0 at entropy_effort=5; 373
  arith Exp-Golomb), plus CrossResiduals::store
  INT64_MIN; r_at/bucket depend on same bound.
  Wave-66 list omitted 373/1538. Probe se_bits_i64
  -v safe only via int32 coeff callers.
- Enumerate-owed extended, not completed: add
  channels, bits_per_sample, generalized_k,
  frame_offset, entropy_method/mode, pitch_lag/
  gain, constant_value, cross_coeffs length/values
  for non-kind-5, synth_block, header sample_rate/
  frame_samples/total_samples. stream_bits explicit
  range, not only derivation (bps +0/+1/+2 by mode/
  stream); wasted encoder cap min(stream_bits-1,31)
  stronger than wasted<stream_bits; depth 0..32
  needs root/seg_len relation.
- Disabled-field exact names: dump stage2_order/
  stage2_mu_q14, signsign_order/step/mode vs spec
  nlms2_*/signsig_*. !use_nlms && use_signsign is
  validate-pinned (excluded from pin-owed) but
  unrepresentable in shipped syntax and ignored by
  probe/cascade: accounting disclosure owed, not pin.
- Position exactness conditional on extent pin/
  bound: need=seg_off+seg_len resize can overflow/
  OOM first; warmup writes and cross-store need
  their own stated preconditions.
- Bits/cast extended: header_bits/coeff_bits
  accumulation, write_residuals size_t arithmetic
  (rice/partitioned/arith/bitplane bits, bytes*8),
  BitWriter::bit_count cast, counter/merge
  increments, cross_offset+i overflow before long
  cast codec.cpp:1373.
- Value bound cumulative, not replacing wave-63/64:
  reconstruction primary+prediction, lpc_predict
  accumulation+rounding, warmup/reconstructed/coded
  magnitudes, arith/mode-3 feature paths, plus
  primary_const/cand, cascade subtractions,
  zigzag/Rice quotient.
- "Pass literal checks" scoped: stream=-1/negative
  frame/wasted pass validate_spec (fields absent);
  stream=-1 fails probe guard/ring yet forms a
  bucket; frame=-1 collides with cur_frame sentinel.
- G1/G2/G6+G3 residuals owed; G3 enumerated not
  closed; probe never compiled/run; owner
  fix-vs-freeze + scope still OPEN.

Wave-68 corrections (govern over wave-67 where
conflict; execution gated held-out 33/33, probe
never compiled/run, owner fix-vs-freeze OPEN):
- Zigzag list still incomplete: add codec.cpp:1970
  screen_thresholds -r (bundled, n>=1024, earlier
  than masked bitplane) and name CrossResiduals::
  store :460; reachability conditions per site,
  not unconditional. Value-bound add r_at/
  cross_residual_value (z+1)/2 wrap, c5_prediction
  cast/-pred, bundled-excess cast/*-1. Safe-by-type
  distinguished: probe se_bits_i64, BitWriter::
  write_se int32 callers.
- synth_block misclassified: PredictorSpec field
  not emitted by residual_dump_line; extra dump
  field aborts; owed is kind-6 identity disclosure,
  not range. Enumerate-owed add cross-leaf/header
  consistency (frame/stream invariants, channels vs
  stream, bps/mode vs stream_bits, frame_samples vs
  extent, total_samples), joint ranges (entropy
  method/mode by kind, generalized_k mode-4 only
  decoder -2048..2048, mode-0 non-stereo, exact
  stream_bits offset), derivable header ranges
  (channels 1..8, bps 8/16/24/32, rate 1..768000,
  frame 1..1048576), depth interval/nominal split.
- Disabled fields add stage2_enabled/signsign_
  enabled flag combinations and kind-by-field table
  (kind 0/1,2, pitch 4/7, constant 0, cross coeffs
  written kind5 but sum-abs validated kinds 3/4/5/7).
- Bounds add load_track frame-length/cross-resize
  before prepare_frame; candidate-distance shift
  (shift==INT_MIN UB, inf/NaN sort) before payload
  guard, or state validate-spec shift pin closes it.
- Owner decision scope add: hardening shipped
  codec.cpp negation sites under freeze (probe
  includes codec.cpp) vs validator-abort-only.
- G1/G2/G6+G3 residuals owed; G3 enumerated not
  closed.

Wave-69 corrections (govern over wave-68 where conflict; execution
gated held-out 33/33, probe never compiled/run, owner fix-vs-freeze
OPEN):
- Zigzag reachability exacted: store codec.cpp:460 is earliest,
  stream-0 in-bounds coded only (probe:319-325). For each scored/
  candidate vector, best_rice_bits (mapped wrap at INT64_MIN,
  quotient_bits size_t sum, double mean/log2 cast) precedes arith
  :373 (abandonment-conditional), bitplane :688 and mode-3 :1538
  (upfront, n>=256), bundled screen :1970/masked :1614, :2201
  only on strict mode-3 win, write_rice :297 only on Rice/
  partitioned or bundled excess-Rice win. screen_thresholds -r
  is not an independent bound for residuals or regressed t
  (plain bitplane on same vector precedes it); new bundled sites
  are regression subtractions codec.cpp:1898-1902,1943-1947 and
  alpha/screen double inf/NaN sort exclusion.
- Value bound exact: every write_residuals input (base/candidate
  coded, regressed t) requires zigzag z<2^63, i.e.
  -2^62<=r<=2^62-1, else bw=64 writes WindowMax counts[64] OOB
  (codec.cpp:480-488,688-690) and plane-63 shifts are UB.
  Symmetric |r|<=2^62 is insufficient (admits r=2^62). Partner/
  coded-store bound must separately make regression subtraction
  and t satisfy the above. r_at/cross_residual_value (z+1)/2,
  c5_prediction cast/-pred (alpha in [-128,127]), and bundled
  excess cast/*-1 are safe/redundant given store input
  !=INT64_MIN; remove as owed bounds. write_se is probe-
  unreachable (shipped-hardening scope only, bit_io.hpp:56-60);
  probe se_bits_i64 and mode3_round_div are safe-by-caller.
- Identity disclosure extended beyond synth_block: section_
  history/segment_abs/uses_section_history, inherit_coeffs,
  synth program, wrapped frame mode 6/7, depth_offset/DP depth
  formula gate(interval)-gate(nominal); extra-field abort is
  validator-only, probe ignores extra fields. Classify ranges
  as probe-safety vs validator-identity: frame_offset/
  generalized_k/cross/pitch/constant/entropy and header fields
  except version/frame_samples are not probe-loaded;
  decorr/depth/wasted are meta-only at effort 5.
- Consistency exacted: channels!=2 => decorr mode 0 (converse
  false); generalized_k=0 outside mode 4, [-2048,2048] inside;
  exact stream_bits table; entropy method -1 iff kind 0/1 else
  0..3, mode -1 unless method 3 then 0..4; header effort 0..10
  plus effort-joint mode/kind availability; frame_samples is
  nominal (extent<=nominal, last/epoch may be smaller),
  total_samples int-vs-null by encode path; exactly one first
  header, per-frame constants, per-stream leaf tiling,
  frame_offset by actual lengths, kind-by-kind array lengths
  and effective-width value ranges owed.
- Disabled/kind table extended: NLMS unrepresentable kind 0/1,
  nested under use_nlms otherwise; coeffs/shift/cross/pitch/
  constant exact by kind incl. kind-6 order 0 and inherit
  precedence; exact signsign step sets by order/mode.
- Candidate-distance shift UB is ring-entry p->shift only;
  validate-spec shift pin closes it only if applied to every
  ring leaf. Owner hardening scope includes WindowMax/
  best_rice/regression/bit_io write_se, not negation sites only.
- G1/G2/G6+G3 residuals owed; G3 enumerated not closed.

Wave-70 corrections (govern over wave-69 where conflict; execution
gated held-out 33/33, probe never compiled/run, owner fix-vs-freeze
OPEN):
- Best-Rice "mapped wrap" retracted: mag=-(r+1)+1, mapped=
  mag*2-(r<0) (codec.cpp:262-264); INT64_MIN gives mapped
  2^64-1 exactly. Mean/log2 cast is not an independent hazard
  for representable vectors (mean finite, log2<=63). Remaining
  hazard is quotient_bits/total-bits unsigned wrap (:265-274);
  value bound alone does not prevent it without an n bound.
- Value bound scoped: -2^62<=r<=2^62-1 is exact for bw<=63 and
  necessary for probe base/candidate vectors reaching plain
  bitplane (n>=256, allow_arith), not general n<256/
  allow_arith=false. Screening t need only avoid subtraction
  overflow; WindowMax bound applies only if t reaches C5/plain
  or unmasked C4 bitplane. Masked positions forced zero
  (:1612); excess does not enter write_residuals. WindowMax
  mechanism add/remove :489-502; plane-63 shifts :475,674,
  1000,1276,1304.
- Reachability narrowed: plain bitplane :688 precedes mode-3/
  bundled/:2201/main write_rice for probe-sized vectors, so
  those -r sites are not independently INT64_MIN-reachable in
  probe scoring. Masked :1614 negation unreachable via bundled
  (unmasked mag<=threshold<=INT64_MAX, masked=0). Excess-Rice
  write_rice reached on tie as well as win, inside bundled
  trial before admission, not only overall bundled win.
  screen_thresholds(residuals) precedes its masked trial, but
  screen_thresholds(t) follows C4-alone masked trial.
- Alpha/screen inf/NaN sort exclusion already coded/impossible
  for representable inputs: alpha sums finite; screen NaN/+inf
  fail score+base/2000<base gate (:2008-2009), sort sees only
  finite scores. Excess safety: bundled excess additionally
  requires transformed value !=INT64_MIN (or threshold>0);
  store-input condition alone does not cover t=INT64_MIN,
  threshold 0. r_at/c5 safety stands as wave-69.
- Identity extended: wrapped frame mode 5 (sparse-PCM lane/
  grid/decimation, transformed domain, inner decorr 0..4,
  wrapped modes disabled inside); decimation tiling extent
  tlen<len any frame, extent not necessarily frame length or
  frame_offset difference. Classify synth_blocks, template_
  values, x_prefix, lpc_source, cached residuals/offset/length
  (derived/provenance/cache vs identity). segment_abs derivable
  frame_offset+segment_offset in section trials;
  uses_section_history is not merely the section flag.
- Depth nominal ambiguous: DP depth uses planned nominal
  (epoch candidate), not header frame_samples; sparse nominal
  scaled tlen/len. Header-alone derivation insufficient.
  Probe extra fields: first-substring-match extraction and
  NLMS substring search mean duplicate/shadowing keys or extra
  "enabled" can change extraction; extra-field abort is
  validator-only but probe does not universally ignore extras.
- Candidate-distance: ring-entry shift INT_MIN UB and extreme
  shifts inf/NaN before payload guard; scored shift guarded.
  Validate-spec pin must apply to every ring leaf incl.
  order/shift, not only scored usable leaves.
- G1 wrapper/validator/dump-effort reader absent; G2
  enumeration incomplete (mode5/tiling/effort-joint/kind
  tables/bounds), "exactly validate_spec" not implementable
  from dump alone; G3 enumerated not closed; G6 no
  consolidated meta/validity enumeration. G1/G2/G6+G3 owed.

Wave-71 corrections (govern over wave-70 where conflict; execution
gated ON recorded held-out 33/33 -- 22/33 at fd0c543, probe never
compiled/run, owner fix-vs-freeze OPEN):
- Plane-63 shift-64 UB sites: codec.cpp:475,674,1000,1276,1304,
  1324,1420,1424 (1486 guarded; 754/1501 1ull<<63 defined).
- Earliest -r UB in probe scoring is arith codec.cpp:373,
  preceding plain bitplane :688; bundled has no n>=256 gate
  (:2215) -- probe-sized safety rests on n>=992 + order.
- Excess-Rice write_rice on tie/win conditional on header gate
  and non-empty masked payload; excess bound must cover arith/
  write_rice negation. screen_thresholds(t) follows alpha
  screening, C5-alone and C4-alone trials.
- Masked C4 needs unmasked bw<=63 (-2^62<=r<=2^62-1 unmasked);
  mag<=threshold alone does not bound bw (counts[64] OOB).
- mag = r if r>=0 else -(r+1)+1 (unsigned); wrap owed for
  quotient_bits and partitioned/rice/arith/bitplane totals.
- DP record depth = gate(interval_len) - gate(planned nominal);
  planned nominal != header frame_samples under epoch trial.
  Sparse nominal = max(1, nominal*tlen/len) truncated when
  nominal!=0, else tlen. Header-alone derivation insufficient.
- segment_abs = frame_offset+segment_offset only for section-
  history leaves in plain frames, not mode-5 transformed
  domain. Dump line (codec.cpp:2755-2803) emits none of mode/
  lane/synth/section/template/x_prefix/lpc_source/inherit/
  cached fields -- that absence is the identity gap.
- Canonical NLMS enabled extraction is quote-anchored safe;
  extra/shadowing keys after the nlms object remain the hazard.
- Validate-spec pin per ring leaf: 1<=order<=32 and coeffs
  length = order, before candidate-distance ranking.
- G1/G2/G6+G3 owed stands; owner decision still open.

Wave-72 corrections (govern over wave-71 where conflict;
execution gated ON recorded held-out 33/33 -- 22/33 at
d1fc6f0, probe never compiled/run, owner fix-vs-freeze
OPEN; probe warmup still charged pre-wasted width
probe:680,762-763 vs shipped effective width
codec.cpp:4252, callers :9373,9684,9770):
- Bundled gate is in the callee: trial_bundled returns
  empty for n<1024 (codec.cpp:1870), despite no n-gate
  at :2215 call site. Base (primary>=1024) always
  bundled-eligible; candidates coded length 992..1023
  are not -- disclose base/candidate asymmetry in
  verdict record. Arith n>=1, bitplane/mode-3 n>=256,
  bundled n>=1024.
- Plane-63: counts[64] write (codec.cpp:481,487-490,
  called :704 plain/:1630 masked) precedes plane+1
  shifts in plain/masked bitplane; conditions differ
  per site (cross-known vs cross_enabled vs
  unconditional); cross sites need own max_plane==63;
  :1486 guard plane+1<63 also zeroes plane 62;
  decode :754/:1501 plane 63 unreachable (max_plane
  <=62 enforced), not merely defined; encoder
  max_plane==63 collides bundled escape u6=63 /
  decoder refusal >62 -- format-illegal, not only UB.
- Excess construction UB precedes best_rice/arith:
  codec.cpp:1773-1775 at r==INT64_MIN, threshold==0
  is (-1)*INT64_MIN; threshold>0 safe. write_rice
  also needs has_c4, excess non-empty <=n/4 (:1778),
  excess_arith>=excess_rice incl. SIZE_MAX cases.
  payload_limit underflow: :1808-1809 header_bits
  within last ~4 bytes below byte_limit*8 wraps
  size_t payload_limit near-unbounded (final consider
  still rejects; abandonment/RSS protection lost);
  byte_limit*8 itself can wrap. Pin overflow-safe
  gate or saturate payload_limit at 0.
- DP record depth = gate(interval_len) +
  split_depth_within_interval - gate(planned nominal)
  (splits recurse depth+1 :8401-8410); plain record
  depth = split_depth. Sparse nominal
  nominal==0?tlen:max(1,nominal*tlen/max(len,1))
  (:10189-10193): denominator guard, nominal*tlen
  overflow and tlen==0 pins owed.
- Ring pin misattributed: validate_spec (:8561-8573)
  checks order 1..32, shift 8..20, sum_abs bound,
  not coeffs.size()==order (that is probe
  ring_pushable:696-701, no order/shift bound).
  Ranking ldexp(coeff,-shift) probe:824-832 precedes
  payload guard: shift==INT_MIN UB, extreme shifts
  inf/NaN, format-illegal candidates can take top-K.
  Pin before ranking: kind 3/4/5/7, 1<=order<=32,
  coeffs.size()==order, stream 0/1, shift/sum
  validator-abort (owner scope) or disclosed
  admission with 0..31 safety bound; kind-5 sum
  needs cross_coeffs probe does not load (:273-275).
- NLMS hazard wider: all searches unbounded from
  first "nlms":{ (probe:278,285-307); duplicate
  enabled inside object, extra key after, or shadow
  nlms object all change extraction. Validator
  exact-field-set abort must cover duplicates/
  shadowing anywhere in line.
- Dump identity enumerate exactly: synth_block and
  synth_blocks; section_history/segment_abs/
  uses_section_history; cached_residuals/cached_
  offset/cached_len; frame-level wrapped mode-5
  lane/grid/decimation, mode-6 DP interval, epoch
  candidate/planned nominal, swap/decode order,
  bundled C4/C5 alpha/threshold (only entropy_mode=4
  emitted). Classify identity vs provenance/cache.
- Wrap list add: unsigned_rice_bits gap_bits,
  excess/header_bits sums (:1787,1804-1807),
  incumbent ue totals (:2216-2226), byte_limit*8,
  BitWriter::bit_count_ (bit_io.hpp:36,72), probe
  int64 header+warmup+entropy and aggregates;
  screen_thresholds sorted -r (:1970) separate site.
- G1/G2/G6+G3 owed stands; owner decision still open.

Wave-73 corrections (govern over wave-72 where conflict;
execution gated ON recorded held-out 33/33 -- 22/33 at
56679d0, probe never compiled/run, owner fix-vs-freeze
OPEN; G1/G2/G6 owed, G3 enumerated not closed):
- Bundled asymmetry range corrected: base coded
  length = primary >=1024, always bundled-eligible;
  inherit/codebook coded length can be 993..1023
  (not 992..1023; 992 unattainable) and then is not
  bundled-eligible -- disclose in verdict record.
  Gates in probe scoring (allow_arith=true,
  entropy_effort=5): arith n>=1, bitplane/mode-3
  submode 0 n>=256 (mode-3 also entropy_effort>=5,
  submode 1 >=8, codec.cpp:2175,2183), bundled
  n>=1024.
- Plane-63 ordering is position-dependent:
  counts[64] written before first plane+1 shift
  only if a bw=64 element lies in indices 1..8
  (reset window); bw=64 solely at index 0 or >=9
  gives shift-64 UB (codec.cpp:674 via :714 plain
  / :1642 masked) before counts[64]. Mode-3
  plane+1 shifts (:1276,:1304) have no WindowMax.
  Decode plane 63 unreachable at :754,:1501,:1700
  (max_plane<=62 at :737,:1666). :1486 guard
  (submode 1, effort>=8 only) also zeroes plane 62.
- Excess construction UB (codec.cpp:1773-1775,
  r==INT64_MIN, threshold==0) is preceded in probe
  scoring by main best_rice/arith/bitplane and by
  screen_thresholds -r (:1970) on same vector; it
  precedes only excess-local best_rice/arith
  (:1787,:1791). write_rice (:1852) additionally
  requires header_bits < byte_limit*8 (:1808) and
  non-empty payload (:1820).
- payload_limit underflow exact (codec.cpp:
  1808-1809): absent byte_limit*8 wrap, underflow
  iff header_bits >= 8*byte_limit-24, giving
  payload_limit in {SIZE_MAX-2, SIZE_MAX-1,
  SIZE_MAX}; final consider still rejects on
  writer bits, abandonment protection lost. Pin
  overflow-safe gate or saturate payload_limit 0.
- ring_pushable (probe:696-701) already pins kind
  3/4/5/7, order>=1, coeffs.size()==order, stream
  0/1; missing before ranking are order<=32 and
  shift/sum bounds. validate_spec sum_abs includes
  cross_coeffs for kinds 3/4/5/7 (codec.cpp:
  8568-8569) with cross_coeffs.size()==8 for kind
  5 (:8570-8571); probe loads none (:273-275), so
  sum pin needs cross_coeffs for every ring kind,
  not kind 5 only.
- Dump identity additionally: template_values/
  x_prefix (encoder materializations), lpc_source
  (provenance), inherit_coeffs (syntax identity),
  bundled has_c5/has_c4/use_cross flags alongside
  alpha/threshold; classify each identity vs
  provenance/cache/materialization.
- Wrap/overflow classification: gap_bits
  (unsigned_rice_bits over position gaps) is
  allocation-bounded and cannot wrap; BitWriter::
  bit_count_ allocation-bounded via bytes_; probe
  int64 header+warmup+entropy and aggregates are
  signed-overflow UB, not wrap. Reachable wraps:
  excess/header_bits sums and byte_limit*8.
- DP depth nominal exact: frame nominal (planned
  candidate if supplied, else len; codec.cpp:9148).
- G1/G2/G6+G3 owed stands; owner decision open.

Wave-74 corrections (govern over wave-73 only where
explicitly conflicting; execution gated ON recorded
held-out 33/33 -- 22/33 at 7de9f0e, probe never
compiled/run, owner fix-vs-freeze OPEN; G1/G2/G6
owed, G3 enumerated not closed). All wave-72 owed
items not restated here -- NLMS duplicate/shadow
validator scope, plane-63 cross conditions and
format-illegal escape, DP/sparse nominal pins, ring
ranking hazard and owner-scoped admission, full
dump-identity enumeration, wrap site list, probe
warmup charging -- remain owed unchanged; wave-73
narrower bullets do not supersede them by omission.
Each remedy below is conditional: disclosure items
apply under freeze-and-disclose; pin/saturate/load
items under fix-and-re-register with owner-chosen
scope. No remedy is adopted until the owner chooses
fix-vs-freeze and fix-scope; wave-73 imperatives
("disclose in verdict record", "pin overflow-safe
gate or saturate", "sum pin needs") presupposed
arms and are retracted as decisions.
- Bundled asymmetry, conditional: base coded length
  = primary >=1024, bundled-eligible in probe
  scoring (allow_arith=true, try_bundled=true,
  entropy_effort=5). Inherit/codebook coded length
  = seg_len - warm_candidate. The 993..1023
  non-eligible range and "992 unattainable" hold
  only under the owed validator warmup relation
  warmup == min(seg_len, max(0, order -
  segment_offset)) for the base leaf; probe-as-coded
  (probe:645-657,755-769) does not enforce it and
  admits 992 on a dump violating that relation
  (e.g. offset 0, base order 1, dump warmup 0,
  primary=seg_len=1024, candidate order 32).
  Gates: best-Rice any n (empty = 0), arith n>=1,
  partitioned/bitplane/mode-3 n>=256 (codec.cpp:
  2082), mode-3 submode 0 entropy_effort>=5,
  submode 1 entropy_effort>=8 (codec.cpp:2183, not
  n>=8; never runs at probe effort 5), bundled
  n>=1024 (call-site try_bundled && allow_arith
  :2215, callee n<1024 :1870).
- Plane-63 first-UB is path- and mask-dependent.
  Plain: bw=64 in indices 1..8 gives counts[64]
  OOB in reset (codec.cpp:487-490 via :704) before
  any shift; otherwise shift-64 UB at :674 via
  :714 at i=0 precedes counts[64]. Masked: bw=64
  in 1..8 counts[64] in reset via :1630; sole
  bw=64 at pos>=9 gives counts[64] via advance
  (:1656, adds bw[i+9]) before any shift iff all
  indices <=pos-9 are masked (prev_mag_bucket only
  if !mask[i], :1634,1641-1642), else shift-64 at
  :674 via :1642 at first unmasked index -- wave-73
  unconditional ordering false for masked path.
  Mode-3 has no WindowMax; first plane+1 shift
  :1276, then :1304, later cross sites :1000/
  :1324/:1420/:1424, guarded :1486; plain/masked
  cross bucket :475 after :714/:1642. Decode plane
  63 unreachable via guards :737 (plain :754),
  :1666 (masked :1700), caller :2420-2422 (mode-3
  :1501; bundled :2306-2308) -- wave-73 citation
  did not establish :1501. The :1486 guard
  (submode 1, cross_known, shared encode/decode;
  effort>=8 gates only encoder trial) zeroes the
  cross-bit-63 feature at plane=62, not "plane 62".
- Excess construction UB (codec.cpp:1773-1775,
  r==INT64_MIN, threshold==0; threshold>0 safe)
  ordering is path-specific. C4-alone: preceded by
  main trials on residuals (best-Rice :2076,
  partitioned :2095, arith :2129, bitplane :2158,
  mode-3 :2188; wave-73 omitted partitioned/mode-3)
  and by screen_thresholds(residuals) -r UB at
  :1970 on the same vector, so excess UB is
  unreachable behind earlier UB on that path.
  C4+C5: main trials ran on residuals, not on
  t=regress(alpha) (:2045, subtraction overflow
  possible :1897-1901, can manufacture INT64_MIN
  before screening); screen_thresholds(t) :2046
  precedes build on t. "Same vector" true only of
  screen_thresholds. Excess precedes only excess-
  local best_rice/arith (:1787,:1791; arith only
  if excess.size()>=64). write_rice (:1852)
  requires has_c4, 1<=excess.size()<=n/4 (:1778),
  excess_arith_bits>=excess_rice_bits (:1845, tie
  Rice), header_bits < byte_limit*8 absent wrap
  (:1808), non-empty payload (:1820) -- wave-73
  dropped wave-72 conditions.
- payload_limit (codec.cpp:1808-1809), absent
  byte_limit*8 wrap and for byte_limit>=3:
  underflow iff 8*byte_limit-24 <= header_bits <
  8*byte_limit (at/above 8*byte_limit the gate
  returns first; wave-73 iff false as stated),
  giving payload_limit in {SIZE_MAX-2, SIZE_MAX-1,
  SIZE_MAX}; byte_limit<3 domain unstated wave-73
  (reachable byte_limit via bound/8+1, :1875-1877,
  is large -- reachability argument owed).
  Abandonment/RSS protection lost; final consider
  (:1871-1874) arbitrates by exact writer bits
  (:1855-1857) and may admit a genuinely smaller
  trial (e.g. bound 1000, byte_limit 126,
  header_bits 984, 1-byte payload: writer bits
  999 < 1000) -- "final consider still rejects"
  unproved/retracted; admission by exact bits is
  not a correctness violation. Overflow-safe gate/
  saturation is a shipped-code change under the
  OPEN owner decision, not a decided protocol pin.
- Ring ranking (probe:824-832 ldexp; shift==INT_MIN
  UB in -p->shift, extreme shifts inf/NaN, format-
  illegal top-K -- dropped wave-73) lacks exact
  validate_spec bounds: order 1..32 (codec.cpp:
  8563), shift 8..20 (:8565), sum_abs(coeffs)+
  sum_abs(cross_coeffs) <= min(64<<shift, 1<<22)
  (:8568-8572), cross_coeffs.size()==8 iff kind 5
  (:8570-8571). Probe loads no cross_coeffs
  (probe:273-275); shipped syntax reads it only
  for kind 5 (:8819-8828; write :4212-4213) while
  dump emits it every leaf (:2774-2775), so for
  kinds 3/4/7 non-empty dump cross_coeffs is
  syntax-impossible. Owed owner-scoped choice:
  validator-abort on violating ring leaves (load
  cross_coeffs all kinds, or abort non-empty for
  3/4/7), or disclosed admission with 0..31 shift
  safety bound. NLMS (:8575-8602) and kind-4/7
  pitch lag/gain (:8603-8612, lag needs absent
  section_history) validate_spec scope separately
  owed under G2; "missing before ranking" is
  ranking-scoped only, not the whole G2 pin.
- Dump identity additionally: template_values/
  x_prefix (encoder materializations, derivable
  from PCM history + section flag, never
  serialized :2508-2514), lpc_source (provenance,
  never serialized, DDS search dimension
  :2522-2525), inherit_coeffs (syntax identity;
  dump emits inherited order/shift/coeffs
  :2770-2773, shipped charges order-0/form-0
  escape :4197-4202, probe charges explicit coeffs
  probe:339-342 -- bit consequence to pin),
  bundled has_c5/has_c4/use_cross with alpha iff
  has_c5 and threshold iff has_c4 (:1828-1831,
  not unconditional "alongside"), bundled actual
  max_plane/gap_k/excess arith-Rice choice/
  excess_k (:1824,1832,1845-1852), and mode-3
  submode (entropy_mode=3 conflates submodes 0/1;
  mode_out receives only bitplane_mode :2245,
  submode separate :2139,2196). Classify each
  identity vs provenance/cache/materialization
  and pin accounting/search consequence; dump line
  emits none of these (:2755-2804).
- Wrap/overflow, scoped: gap_bits via
  unsigned_rice_bits over position gaps from the
  allocated transformed vector (sole shipped
  caller codec.cpp:1800; gaps bounded, excess
  <=n/4) is allocation-bounded and cannot wrap;
  the generic function (:1725-1738) can.
  BitWriter::bit_count_ bounded by bytes_
  allocation (bit_io.hpp:36,68-73,90-114) under an
  explicit allocation bound to pin. Probe int64
  header/warmup/entropy sums, warm*stream_bits
  products (probe:680,762-763), hdr-cb-3+pay
  (:780), aggregates, size_t->int64 bit_count cast
  (:395) are signed-overflow/conversion hazards,
  not wrap. Candidate unsigned wraps requiring
  per-site bound proofs: quotient_bits/best-Rice
  and partitioned totals (:265-274,:2087), arith/
  bitplane/incumbent ue totals (:2131,2169,2194,
  2216-2226), excess/header_bits sums, byte_limit*8
  -- wave-73 "reachable wraps" list both dropped
  sites and claimed reachability without the
  upstream near-SIZE_MAX chain. No site claimed
  reachable or unreachable until its bound proof
  is recorded.
- Nominal is three distinct quantities: (a) frame
  nominal = planned candidate/frame_samples when
  supplied by whole-file/streaming encode
  (codec.cpp:10746,10755,10818,11395; may exceed
  len on partial frames), else len only as the
  encode_frame_plain sentinel default (:9148 --
  wave-73 citation did not support "planned
  candidate"); (b) DP interval gate depth from
  interval_len (:9685,9771) with record
  depth_offset from frame nominal (:9765-9766),
  per wave-72 formula; (c) sparse scaled nominal
  (:10189-10193), overflow and tlen==0 pins owed.
  "DP depth nominal" must name which quantity.
- Consolidated carry-forward owed: single owed list
  merging waves 54-74 (G1 wrapper/validator/dump-
  effort reader; G2 exact validate_spec incl.
  NLMS/pitch/section_history; G3 usable-count;
  G6 meta/validity; NLMS duplicate/shadow; warmup
  charging), each marked fix-arm, freeze-arm, or
  both; warmup-relation blank, plane-63 first-UB
  table per path/mask, excess path table,
  payload_limit attainability proof, ring validator
  blank, dump identity table, wrap bound proofs,
  nominal three-way pin, owner fix-vs-freeze +
  fix-scope blank restated before any blank-filling.
- G1/G2/G6+G3 owed stands; owner decision open.

Wave-75 corrections (govern over wave-74 only where
explicitly conflicting; execution gated ON recorded
held-out 33/33 -- 22/33 at 4c86f7c, probe never
compiled/run, owner fix-vs-freeze OPEN; G1/G2/G6
owed, G3 enumerated not closed). Remedies remain
conditional on owner fix-vs-freeze + fix-scope;
none adopted. Waves 54-74 owed items not restated
here remain owed until the consolidated list lands.
- Bundled 992: wave-74 example (offset 0, base
  order 1, dump warmup 0) is NOT admitted standalone:
  prepare_frame leaves pos 0 unknown (probe:576-585),
  clears lf.x (probe:591-603), usable check fails
  (probe:661). Probe-as-coded 992 requires an
  overlapping known-history filler leaf plus primary
  matching lpc_predict(x,0) self-history (codec.cpp:
  2878); under a non-overlapping dump invariant
  (owed, unstated) 992 may be unattainable. Gates
  split: partitioned n>=256 no allow_arith
  (codec.cpp:2082,2095); arith allow_arith && n>=1
  (:2123); bitplane/mode-3 allow_arith && n>=256
  (:2140), mode-3 submode 0 effort>=5, submode 1
  effort>=8 (:2175,2183); bundled try_bundled &&
  allow_arith (:2215), callee n>=1024 (:1870).
- Plane-63 first-UB table is conditional on no
  INT64_MIN: zigzag -r UB precedes WindowMax/shifts
  (plain codec.cpp:688, masked :1614, mode-3 :1538;
  arith :373 earlier in probe scoring). Mode-3
  cross sites split by submode: submode 0 bundle
  :1000 via :1317-1320; submode 1 :1324, then
  enh.probability (cross_bucket precomputed
  :1330-1335, no cross shift), then :1420/:1424;
  :1486 guard as wave-74.
- Excess ordering adds: alpha-screening subtraction
  (codec.cpp:1943-1947) precedes regress
  (:1897-1901); C5-alone build (called :2031-2033)
  zigzags t (:688) before C4+C5 screen_thresholds
  (:2046). Arith trial may abandon before the
  INT64_MIN element (:362-364); guaranteed earlier
  UB on C4-alone path is bitplane z-loop. write_rice
  -r (:297) is a further site behind construction UB.
- payload_limit: "reachable byte_limit is large"
  retracted -- incumbent min includes arith/bitplane
  actuals (codec.cpp:2216-2226), no large lower
  bound from n>=1024. Call-site header_bits minima:
  C5-only 21 (:1804), C4-only >=31; byte_limit=2
  always gate-returns, byte_limit=3 underflows only
  via C5-only header 21..23. header_bits is writer
  header minus 4 (counts 13 at :1804 vs 17 written
  :1822-1827); writer bits = header_bits+4+
  ue(payload)+8*payload. Bound-1000 example is
  conditional arithmetic, not a construction;
  attainability owed in both directions.
- Ring: cross_coeffs.size()==8 is forced only for
  kind 5 (codec.cpp:8570-8571); non-empty cross for
  kinds 3/4/7 passes validate_spec (enters sum
  :8569) and is syntax-impossible only (:8819).
  ring_pushable (probe:696-701) has no order upper
  bound; ranking m (probe:824) is dump-controlled;
  order/shift are int64->int truncations at load
  (probe:257-258). Validator blank must pin all three.
- Dump inherit charging exact: probe candidate arm
  charges hdr-cb-3 = 11+NLMS (+ue(age-2) age>=2)
  (probe:727-728,780), not explicit coeffs. If the
  base leaf was shipped-inherited, probe base arm
  (probe:339-342) overcharges shipped form-0
  (codec.cpp:4197-4202) by exactly 3+cb, biasing
  admission and denominator; dump cannot distinguish
  inherited from own-coeff leaves. Classify/pin.
- Wrap: gap_bits proof needs sum(gaps)<=n
  (increasing positions codec.cpp:1770-1772), not
  per-gap bound + excess<=n/4 alone. Add candidates:
  best-Rice mapped=mag*2 wrap at INT64_MIN (:264),
  partitioned accumulation :2095, byte_limit_for +1
  (:1876), excess sums :1787,1794. No reachability
  claimed without per-site bound proof.
- Nominal adds: DP meta.depth uses frame-nominal
  depth_offset via dp_params copy (codec.cpp:9149,
  9542,7342); non-DP dump offset :9322-9323;
  segment_gate_depth ref*2 (:161) overflow pin owed
  abstractly. G2 wording: section_history is a
  header flag feeding pitch lag_hi (:8606), not a
  validate_spec field; consolidated list must say so.
- G1/G2/G6+G3 owed stands; owner decision open.

Wave-76 corrections (govern over wave-75 where
named; execution still gated on recorded held-out
33/33, probe never compiled/run, owner fix-vs-
freeze + fix-scope OPEN, no gain claimed):
- Bundled filler: filler after base can fill the
  whole segment; probe:662-666 then requires base
  primary = reconstructed x at ALL positions
  (full primary_const equality), not pos-0 self-
  history only; pos-0-only is filler-first case.
  State filler order/coverage cases.
- Plane-63 zigzag: split generic-site table from
  reachable probe-scoring order. Masked codec:1612
  zeroes masked residuals; bundled masking always
  masks INT64_MIN (1765-1772), so masked zigzag UB
  unreachable via sole bundled caller 1813. Mode-3
  zigzag 1538 preceded by plain bitplane z-loop
  685-688 same gate, not first UB there.
- C5-alone ordering conditional on header gate:
  build_bundled_trial returns codec:1808 when
  header_bits >= byte_limit*8 before zigzag 688;
  only if gate passes does C5 zigzag t before
  screen_thresholds 2046, else first t hazard may
  be screen_thresholds(t) -r at 1970.
- Payload limit: C5-only header exactly 21 (never
  22/23, codec:1804); byte_limit=3 underflows via
  exactly 21. byte_limit=2 always returns empty
  before payload trial, pre-gate (C4 empty/over-
  large excess :1778) or at gate -- not always
  gate-return.
- Wrap candidates corrected: byte_limit_for
  codec:1876 bound_bits/8+1 cannot wrap; best-Rice
  mapped=mag*2-(r<0) :264 exact zigzag even
  INT64_MIN. Real hazards: quotient/bits accumula-
  tion 265-274, partitioned accumulation 2095.
  Those two wave-75 candidates removed.
- Nominal DP: meta.depth = gate(interval_len) -
  gate(nominal_frame): interval depth passed
  codec:9685, frame-nominal depth_offset added
  7342; not frame offset alone.
- section_history: not per-leaf syntax; header-
  derived PredictorSpec field consumed by
  validate_spec codec:8606, set 8883-8884 --
  wave-75 "not a validate_spec field" retracted.
- G1/G2/G6+G3 owed stands; owner decision open.

Wave-77 corrections (govern over wave-76 where
named; execution gated on recorded held-out
33/33, 22/33 verified at 883505f partial not
a total, probe never compiled/run, owner fix-
vs-freeze + fix-scope OPEN, no gain claimed):
- Nominal DP: meta.depth = gate(interval_len)
  + split_depth - gate(nominal_frame); wave-76
  formula is root/unsplit leaf only. Split
  recurses depth+1 codec:8401-8406 when
  explore_split fires, reachable in DP
  intervals (only dds/section disabled).
- Filler: primary[i] = x[i] - lpc_predict(x,i)
  for all i (probe:405,662-663), not primary
  = x unless prediction 0 everywhere. Whole-
  segment filler-after needs same frame/stream,
  seg_off=0, later dump_index, full coverage.
- Payload scope: byte_limit=2/3 claims hold
  only for called has_c5/has_c4 forms (3 call
  sites 2032/2037/2047). Generic has_c5=false
  threshold<0 header_bits=13 passes gate at
  byte_limit=2, underflows payload_limit,
  reaches payload trial; =3 underflows via 13.
- Mode-3 gate nested/stricter, not same:
  allow_arith && n>=256 plus entropy_effort
  >=5 (submode1 >=8); ordering conclusion
  stands at probe effort=5. "Plain" =
  encode_residuals_bitplane, first invoked
  as enhanced/cross mode, not mode 0.
- section_history split: encoder candidate
  sets true pre-header codec:8228 (segment_abs
  paired, cleared :7493); decoder header-
  derived kind-7 only :8883-8885; validate_
  spec consumes kind-7 lag_hi branch only.
- Wrap hazards classified: quotient/bits and
  partitioned accumulation wrap only abstract
  crafted-dump (k cap 30, count ~2^29+);
  shipped frames <=1<<20 samples, no wrap in
  shipped encoding. No reachability without
  per-site bound proof (wave-75 rule stands).
- C5-else ordering: regress subtraction
  codec:1897-1901 and alpha-screening :1943-
  1947 precede screen_thresholds(t) -r :1970;
  INT64_MIN overflow is UB there first.
- G1/G2/G6+G3 owed stands; owner decision open.

Wave-78 corrections (govern over wave-77 where
named; execution gated on recorded held-out
33/33, 22/33 verified at a8401f1 partial not
a total, probe never compiled/run, owner fix-
vs-freeze + fix-scope OPEN, no gain claimed):
- Nominal DP split narrower: dp_params also
  disables template/joint_flags=0/synth/pitch/
  gain/inherit (codec:9543-9560); DP split is
  energy-ratio or best_bits>6*len only, len>=
  2*min_segment (=2048 e>=8), depth<6 (:8338,
  4408); gate()<=0 (:159-163), depth_offset=
  -gate(nominal) inherited via copy (:9149,
  9542). "only dds/section disabled" retracted.
- Filler coordinates: primary[i]=lf.x[pos]-
  lpc_predict(lf.x,pos,spec), pos=hist+warmup+i
  (probe:398-408,662-663), not x[i]/i. Coverage
  is final-x (later sorted leaves overwrite
  warmup :561-570); kind-3 filler seeds only
  if warmup>=its order, else hole propagates
  (:576-585); non-kind-3 only via warmup_
  values covering segment (:565-572).
- Payload generic wider: build_bundled_trial
  has no n>=1024/alpha gate itself (n gate
  :1870, alpha clamp :1929-1936, writer u8
  :1828); header-13 is one uncalled family.
  Exact header-13: byte_limit=2 payload_limit
  SIZE_MAX-2, =3 SIZE_MAX-1, =0/1 gate-return
  (:1804-1809); called-form claims unchanged.
- Mode-3 ordering scoped: first bitplane mode
  2 iff cross else 1, mode 0 third (:2151-
  2162); z-loop -r (:687-688) precedes byte-
  limit abandonment (bitplane-before-mode-3
  stands, probe e5), but arith -r (:373)
  precedes both, abandoning only at 1024-
  checks (:363-364) -- not first UB overall.
- section_history: :8228 only section lag
  trials (try_template len>=32768 :8111,
  trial.section :8188; bar lag false); :7493
  clears inherit variant (kind 3 :7483-7496),
  segment_abs stale/ignored while false
  (:2831-2834). Decoder lag cap reads declared
  :8775 before spec set :8883-8885; validate_
  spec lag_hi only, warmup_count also consumes.
- Wrap count unproved: quotient_bits[0] shift
  k-1, k mean-derived cap 30 (:248-265);
  ~2^29 needs k=30/all-max; mean, returned-
  min, partition split omitted wave-77.
  Shipped frame<=1<<20 (:50,10718) bounds
  quotient sum <=2^55, no wrap; probe crafted
  needs usable x/coded/primary that size
  (probe:643-663), allocation feasibility owed.
- C5 ordering conditional: alpha screening
  only have_partner known>=n/2 (:1881-1893),
  den>0 (:1917,1927), da-neighbourhood alphas
  (:1934-1947), not C4+C5 t; C4-alone screen
  (:2036) intervenes before C4+C5 (:2045-2046).
  INT64_MIN-pred overflows iff pred>0 (known
  partner, else 0 :1895-1901); pred=0 leaves
  INT64_MIN for screen -r. Unconditional
  "UB there first" retracted.
- G1/G2/G6+G3 owed stands; owner decision open.
Wave-79 corrections (govern over wave-78 where
named; execution gated on recorded held-out
33/33, 22/33 verified at fa82975 partial not
a total, probe never compiled/run, owner fix-
vs-freeze + fix-scope OPEN, no gain claimed):
- Nominal DP: dp_params also clears measure_
  cache, narrows exact_candidates=2/nlms_
  bases=1/lpc_orders (codec:9542-9560). Split
  conditions gate explore_split only; accept-
  ance is split_bits<best_bits (:8397-8414).
  Ungates off via section=null/dds_extreme=
  false/joint_flags=0 (:9543-9548,8363-8394);
  depth starts gate(interval_len)<=0, so
  depth<6 is literal, not six split levels.
- Filler: kind-3 warmup>=order is necessary
  only at seg_off=0/no prior known window;
  mid-frame known history seeds with warmup<
  order (probe:561-585), and incomplete
  warmup_values holes propagate. Later leaves
  overwrite via warmup and kind-3 reconstruc-
  tion; known never cleared (:566-585). Non-
  kind-3 cover needs warmup>=seg_len and
  warmup_values.size()>=seg_len (:566-572).
- Payload generic: alpha=0/out-of-range and
  use_cross/cross mismatch are also uncalled
  families (codec:1812-1827,1936); alpha+128
  signed-overflow UB if alpha>INT_MAX-128
  before u8 mask (:1828, bit_io.hpp:19-22);
  byte_limit*8 wraps for byte_limit>=2^61
  (:1808). Header-13 exact 0-3 stands.
- Mode-3: array 2,1,0; executed mode 0 is
  third only with cross, second without
  (codec:2151-2160). Arith -r is first only
  among write_residuals -r sites, if allow_
  arith/nonempty (:2076,2095,2123-2129);
  earlier probe/cross UB not excluded.
- section_history: plain.section_history=
  true does not imply uses_section_history
  (codec:8228-8247,7355); decoder sets spec
  only kind-7+declared (:8883-8887), then
  validate/warmup (:8887,8902). Stale
  segment_abs ignored by warmup kind-3/false
  and same_spec (:2831-2834,6265-6281).
- Wrap: quotient_bits[0] alone wraps only
  count>2^29 at per-element max; bits[0]
  +30*count can wrap at 2^29; near-max
  average, not literal all-max (codec:254-
  274). Shipped <=2^55 needs mean-k proof
  plus frame cap. Probe candidate wrap is
  size-sufficient with seg_len/x/warmup_
  values ~2^29 and primary/coded 1024
  (probe:643-663,755-769); feasibility owed.
- C5 sequence: alpha screen -> candidate
  gate -> C5 regress/build -> C4 screen/
  build -> C4+C5 regress/screen/build
  (codec:1934-1947,1957-1959,2030-2050).
  pred=0 INT64_MIN hits C5 bitplane z-loop
  if candidate+header gate pass, else C4-
  alone screen -r, not first C4+C5 screen.
  Pred condition assumes c5_prediction/
  partner safely bounded (:1586-1597).
- G1/G2/G6+G3 owed stands; owner decision open.
Wave-80 corrections (govern over wave-79 where
named; execution gated on recorded held-out
33/33, 22/33 verified at 302fce8 partial not
a total, probe never compiled/run, owner fix-
vs-freeze + fix-scope OPEN, no gain claimed):
- Nominal acceptance: in DP intervals
  (dds_extreme=false) split returned iff
  split_bits<best_bits after run_mode3_final()
  may lower best_bits (codec:8411-8414);
  general e9 DDS parent-reversal (8450-8468)
  disabled there, not absent. DP depth starts
  segment_gate_depth(interval_len) in {0,-1,-2}
  (159-161,9685,9771); depth<6 (8338)
  non-binding in DP, len>=2048 binds first;
  inherited depth_offset not in split gate.
  DP disables only three ungate sites
  (section=nullptr/dds_extreme=false/
  joint_flags=0, 9543-9548); energy/best_bits
  gate (8353-8354) still explores splits.
- Filler window: kind-3 seeding iff order>=1,
  coeffs.size()==order, pos<x.size(), and
  order-wide kn window before seg_off+warmup
  fully known (probe:566-585); warmup>=order
  neither general necessary nor at seg_off=0
  sufficient (truncated warmup_values,
  warmup>seg_len, invalid order/coeffs).
  Non-kind-3 self-cover iff warmup>=seg_len
  and warmup_values.size()>=seg_len; final
  coverage may come from other leaves,
  usability also needs hist window (591-596).
- Payload called: uncalled via trial_bundled
  is has_c5=true with alpha=0 or outside
  [-128,127] (clamp 1935, skip 1936; alpha=0
  has_c5=false is called C4-alone 2037-2039),
  and use_cross!=(cross!=nullptr) (2028).
  alpha+128 UB iff alpha>INT_MAX-128, has_c5,
  header gate passes, payload nonempty
  (1808,1820,1828); other out-of-range wraps
  mod 256 at 8-bit write_bits mask
  (bit_io.hpp:22). byte_limit*8 wraps for
  byte_limit>=2^(bits(size_t)-3) (1808).
- Mode-3 gate: modes{2,1,0} loop entered
  only allow_arith && size>=256 (2140); mode 0
  third with cross, second without
  (2151-2160); mode-3-union + bundled trials
  after (2175-2228). Arith -r (373) first in
  write_residuals iff allow_arith, nonempty,
  INT64_MIN reached before 1024-check
  abandonment (362-364,2123-2129).
- Section decoder: decoder sets section_
  history/segment_abs only kind-7+declared
  (8883-8885), never uses_section_history;
  warmup uses segment_abs iff kind==7 &&
  section_history (2831-2833); same_spec
  ignores segment_abs/section_history/uses_
  section_history/template_values/x_prefix/
  lpc_source (6265-6280); inherit variant
  retains stale segment_abs (7493-7496).
- Wrap k30: at k=30 (mean>=2^30, cap 255)
  quotient_bits[0] wraps iff count*avg
  (mapped>>29)>=2^64, e.g. literal all-
  INT64_MIN count>2^29; bits[0]=quotient_
  bits[0]+30*count wraps at count=2^29 there
  (254-274). Shipped bound needs k<30 mean-
  bound + k=30 per-element/frame-cap split
  (double rounding owed). Probe candidate
  needs seg_len-warm>=2^29 and near-max
  residuals UB-free via primary_cand/NLMS
  (probe:420-422,657,661,755-769).
- C5 preconditions: trial_bundled-internal
  partner build -> (have_partner && den>0)
  alpha screen -> sort -> top-2 gate -> C5
  -> C4 -> C4+C5 (1882-2050); write_residuals
  arith/bitplane -r precede overall. INT64_MIN
  reaches C5 bitplane z-loop (687-688) iff
  pred<=0 every screened + candidate alpha
  and gates pass, else C4-alone screen -r
  (1970); c5_prediction/partner bounds
  (1586-1597) unenforced by cross_residual.
- G1/G2/G6+G3 owed stands; owner decision open.

Wave-81 corrections (govern over wave-80 where
named; execution gated on recorded held-out
33/33, 22/33 verified at 61c9bdc partial not
a total, probe never compiled/run, owner fix-
vs-freeze + fix-scope OPEN, no gain claimed):
- Nominal/DP: split-return iff needs explore_
  split firing + both children encoded, then
  split_bits<best_bits after run_mode3_final
  (codec:8337-8414,8470; mode3 lowers only
  entropy_effort>=5 && have_best_spec, strict
  try_exact 7395-7397,7349-7350). Depth-set
  proof needs interval lengths/final partial
  (9635-9654), refinement (9715-9724), exact
  calls, e>=8 min_segment=1024 (4408), split
  gate (8338). depth_offset absent from split
  gate but not inert: inherited via dp_params
  (9149,9542-9560), affects mode-3 meta.depth
  (7342,1418) and accelerator gates (5010,
  7216); decoder DP depth 0 (9892-9895,8904-
  8905) -- encoder/decoder DP mode-3 depth
  agreement pin OWED, no decode failure claimed
  unexecuted. "Only three ungate sites" scoped
  to explore_split; resets narrow wider
  portfolio, joint_flags left warm-start
  (8399-8403), dds_extreme=false terminal/
  parent DDS (8450-8485).
- Filler/probe: kind-3 seeding iff kind 3,
  primary non-empty, pos=seg_off+warmup>=order,
  known window at that point in single sorted
  pass (later leaves do not retro-seed);
  lpc_predict shift/coeff/history and primary+
  prediction can UB (probe:561-585, codec:
  2873-2890). Known != consistent: later
  warmup/seeded kind-3 overwrite prior x.
  Non-kind-3 self-cover iff needs seg_len>0
  (zero vacuous); hist window permits lf.x
  assignment only, usable needs probe:644-673.
- Payload: uncalled also has_c5=false,alpha!=0;
  called only has_c5=true alpha in [-128,127]
  \{0} or has_c5=false alpha=0, plus use_cross
  ==(cross!=nullptr), n>=1024, threshold -1 or
  screened (1870,1929-1936,2028,2030-2049).
  alpha+128 UB iff additionally no excess early
  return (1778-1779), path completes without
  earlier UB/exception (1786-1819), payload
  non-empty, write reached (1828); INT64_MIN
  example hits bitplane -r (687-688) first.
  byte_limit*8 wrap generic (1808-1809), called
  limits from incumbent bits need separate bound.
- Mode-3/arith: modes{2,1,0} only allow_arith
  && size>=256 (2140-2167); union inside plus
  entropy_effort>=5, submode1 >=8 (2175-2208);
  bundled outside/after, try_bundled &&
  allow_arith, internal n<1024 return (2215-
  2228,1870). Mode-0 position assumes earlier
  trials return. Arith -r UB at first INT64_MIN
  iff allow_arith, non-empty, no 1024-check at/
  before it abandons (362-364,373,2123-2129).
- Section/same_spec: decoder assignment needs
  section!=nullptr + declared (8883-8885);
  never sets uses_section_history. Warmup
  segment_abs base iff kind7+section_history,
  count may coincide (2831-2835); pitch_lag+
  order overflow caveat (2825-2826). same_spec
  ignores ten fields, not six: add constant_
  value/cached_residuals/cached_offset/cached_
  len (2517-2554 vs 6265-6280); kind-0 specs
  differing only constant_value compare equal.
  Inherit variant also retains lpc_source/
  constant_value/cached_offset/cached_len
  (7483-7498); stale segment_abs can propagate
  via incumbent/warm state.
- Rice wrap: thresholds assume 64-bit size_t
  (32-bit wraps 2^32); k=30 not equated to true
  mean>=2^30 until double sum/conversion/log2
  rounding bounded; count*30 wraps generically.
  Shipped bound: per-element quotient + segment/
  frame count cap may suffice without k<30 split
  on 64-bit; per-caller count proof still OWED
  (frame cap :50). Probe coded count seg_len-
  warm_candidate (probe:755-769); guards after
  warmup_count, coeff/shift, primary_cand/lpc_
  predict, NLMS, prior usable/base must be UB-
  free/allocation-feasible; near-max alone
  insufficient.
- C5: sequence n>=1024, partner build if cross,
  have_partner=known>=n/2, alpha screen only
  have_partner && den>0, sort, top-2, C5, C4,
  C4+C5 if candidates (1870,1882-2050).
  INT64_MIN reaches C5 bitplane only if pred==0
  at that position, not pred<=0: pred<0 lifts
  above INT64_MIN, pred>0 overflows screen/
  regress subtraction (1943-1947,1895-1901);
  candidate/header gates must pass; payload
  non-empty not required for z-loop UB. C4-alone
  screen ordering trial-internal/direct-call
  hypothetical unless earlier arith/bitplane
  hazards avoided. cross_residual_value partner
  in [-(2^63-1),2^63-1], never INT64_MIN (odd
  z=2^64-1 wraps z+1 to 0), exceeding |partner|
  <=2^62 comment; screened |alpha|<=128 fits,
  danger is residual-minus-pred; generic
  c5_prediction alpha=INT_MIN UB at -alpha,
  large alpha overflow/wrap; cross store UBs on
  INT64_MIN residual (456-461).
- G1/G2/G6+G3 owed stands; owner decision open.

Wave-82 corrections (govern over wave-81 where
named; execution gated on recorded held-out
33/33, 22/33 verified at f86c578 partial not
a total, probe never compiled/run, owner fix-
vs-freeze + fix-scope OPEN, no gain claimed):
- Nominal/DP: split-return condition
  completed -- entry split_bits<best_bits
  after run_mode3_final is not the return
  condition; e9 parent search (8450-8468)
  can lower best_bits and return requires
  best_bits<split_bits (8468), so post-DDS
  equality still returns split (8470).
  depth_offset gates also DDS depth+offset
  <=2 (8087-8089) and gain-trend meta.depth
  (7435) beyond wave-81 list; comment
  4352-4355 stale (meta.depth also consumes
  actual depth). DP mode-3 depth mismatch
  is arithmetically provable, not only
  agreement-owed: encoder meta.depth =
  gate(interval)-gate(nominal)+splits vs
  decoder splits (159-163,9149,9372-9373,
  9542,9685,9892-9895); gate(interval)>
  gate(nominal) gives encoder >= decoder+1
  feeding F35 (1418) if a mode-3 trial wins
  that DP leaf; no decode failure claimed
  unexecuted, pin owed is the signed diff.
  Dump-record depth uses separate context
  offset (7372), not params.depth_offset.
- Filler/probe: seeding iff completed --
  order>=1 && coeffs.size()==order, pos<
  x.size(), per primary index pos=seg_off+
  warmup+i (probe:566-585); non-kind-3
  seg_len==0 can still assign non-empty
  lf.x from history window (probe:591-603),
  seg_len>0 needed only for own-sample
  coverage. New: seeding lpc_predict uses
  unchecked spec.shift (probe:583; guard
  probe:655 later) -- shift<0/>=64 UB
  (2889-2890), plus accumulation and
  primary+prediction overflow.
- Payload: alpha+128 UB additionally needs
  alpha>INT_MAX-128, header gate and
  payload_limit non-underflow (1751,1808-
  1809); called alpha in [-128,127], no UB.
  INT64_MIN -r: C4 masked bitplane same
  hazard (1613-1614), excess construction
  precedes it; uncalled has_c5=false/
  alpha!=0 stands.
- Mode-3/arith: same -r hazard in mode-3
  z-loop (1536-1538), post-admission max_z
  (2199-2201) and plain bitplane (687-688),
  all before bundled in write_residuals
  order; allow_arith=false bundled never
  runs (2215). C5/C4 INT64_MIN reachability
  in shipped path is pre-empted/hypothetical
  unless earlier hazards avoided.
- Section/same_spec/inherit: same_spec ten
  ignored fields stand (6265-6280). Retained
  stale inherit fields mostly inert (kind-3
  variant): segment_abs/constant_value/
  cached_offset/len need later mutation or
  non-null cached_residuals to be observable,
  no such mutation found; live retained
  field is lpc_source. Decoder warmup
  overflow pre-empted by validate_spec
  (8887 before 8902, lag cap 8603-8609),
  generic/direct-call only.
- Wrap: shipped bound needs per-caller
  residual-magnitude proof (small-k large
  residuals can wrap even 64-bit size_t,
  264-267); write_rice itself -r UB on
  INT64_MIN (297). Probe warmup_count
  order<0 casts huge size_t need before
  order guard (2823-2824, probe:757),
  capped to skip.
- C5: INT64_MIN reaches bitplane iff pred
  ==0 OR partner unknown at that position
  (regress/screen subtract 0, 1899-1901/
  1945-1947) -- wave-81 pred0-only corrected.
  c5_prediction wrap precise: uint64 wrap
  defined, int64 conversion modular C++20,
  -pred UB only pred==INT64_MIN; alpha=
  INT_MIN UB at -alpha stands. C4 screen
  -r (1970) another INT64_MIN site, ordering
  hypothetical per mode-3 item above.
- G1/G2/G6+G3 owed stands; owner decision open.

Wave-83 corrections (govern over wave-82 where
named; execution gated on recorded held-out
33/33, 22/33 verified at 0aacb1e partial not
a total, probe never compiled/run, owner fix-
vs-freeze + fix-scope OPEN, no gain claimed;
codec.cpp lines unless probe:):
- Split/depth: within entry split_bits<
  best_bits (8414), gated parent search
  (8450-8452, incl. bundled/inherit 8466-
  8467) returns best_leaf iff best_bits<
  split_bits (8468); otherwise incl. equality
  and still-greater, return split (8470) --
  wave-82 "return requires" inverted. depth_
  offset: GPU 5010/7216, DDS 8088, meta.depth
  try_exact 7342 primary + gain-trend dup
  7435; DP gain-trend disabled 9558 so DP
  meta.depth via 7342. Plain 9372-9373 matches
  decoder; DP 9542+9685 vs decoder 9892-9895
  diff gate(interval)-gate(nominal); dump
  record.depth (7372; offsets 9323/9765-9766)
  equals encoder meta.depth, not decoder
  splits. Mode-3 win needs effort>=5 (7396),
  strict admission 7349/9793; no failure
  claimed unexecuted.
- Filler/shift: primary seeding iff kind==3,
  order>=1, coeffs.size()==order, pos<x.size(),
  hist_ok (probe:572-583); warmup seeding
  probe:566-571 separate; seg_off+seg_len
  (555) and seg_off+warmup+i (577) wrap before
  bounds checks; seg_len==0 history not only
  non-kind-3 (probe:591-603). prepare_frame
  probe:643 precedes guard 653-655; shift<0/
  >=64 UB 2889-2890, 32..62 later-excluded
  only; coeff/history bounds unvalidated.
- Payload/C4: alpha+128 at 1828 (has_c5, after
  1778-1779/1808/1820); header gate 1808 does
  not prevent payload_limit underflow 1809
  (header 21, byte_limit 3); called alpha
  [-128,127] only, no shipped alpha UB. C4
  masked INT64_MIN zeroed 1612, hazard only
  unmasked 1613-1614; excess r=INT64_MIN/
  threshold=0 overflows 1773-1775 before
  masked bitplane; threshold>=1 avoids it.
- Pre-emption/inherit: arith -r 373/2129,
  bitplane 687-688/2158, mode3 1536-1538/
  2188, max_z post-admission 2191-2201,
  bundled 2228 (n>=1024, 1870); allow_arith=
  false leaves write_rice 297. Retained
  constant_value dump-observable 2778; cache
  repopulated 3654-3657, last_lpc retains
  7362 (best_spec reset 7352 only); lpc_source
  incumbent provenance, only ==2 distinct
  5841/5980/6194, live via warm/DDS 7561-7569
  -- not all inert as wave-82 stated.
- Warmup/wrap/probe/C5: validate_spec 8887
  caps order/shift/lag 8563-8566/8603-8609
  before 8902; coeffs.size()==order construc-
  tion-guaranteed 8796-8798/8811-8817, not
  validate-checked; direct warmup_count
  signed pitch_lag+order 2826. Rice k mean-
  coupled/clamped 254-255: small-k large-
  residual wrap not reachable feasible count;
  pin owed double-rounding + k=30/count bound
  264-267/273. Probe order<0 ring-unreachable
  696-701/905-910; order>kMax/shift unbounded
  reach warmup_count 755-756 before guard
  757-759. C5 also needs have_partner 1893,
  den>0 1927, screen gate 1957-1959, alpha!=0
  1936, trial 2030-2033; pred==0 incl.
  rounding-to-zero; C5-alone before C4 screen
  2036-2049. WAVE82 summary 63-79 superseded
  where named; do not quote standalone.
- G1/G2/G6+G3 owed stands; owner decision open.

Wave-84 corrections (govern over wave-83 where
named; execution gated on recorded held-out
33/33, gate NOT met: 22/33 verified pin
2c671d4 pre-h48 partial not a total, 0aacb1e
was prior CI head only -- wave-83 pin wrong;
probe never compiled/run, owner fix-vs-freeze
+ fix-scope OPEN, no gain claimed; codec.cpp
lines unless probe:):
- Depth: record.depth=encoder meta.depth both
  paths; plain also =decoder splits (9149/
  9323/9372-9373 vs 8905/9905); DP differs
  gate(interval)-gate(nominal) (9542/9685/
  9765-9766 vs 9892-9895). Gain-trend 7435
  meta.depth inert (entropy_effort=0, re-
  encoded 7439/7342). Depth consumed F35
  1418 max(depth,0), submode1 e>=8 (2183),
  DP e>=8/len>=131072 (4432/9540-9541);
  mode-3 allow_arith+n>=256 (2140), strict
  2191-2192/7349, <=partitioned 2236-2237;
  9793 is DP-frame admission, not mode-3.
- Filler/shift: warmup seeding probe:566-571
  unbounded x/kn writes, wrap at 555 can be
  OOB not aliasing; primary iff also i<
  primary.size(), hist_ok pos>=order+known.
  Shift defined 32..63 later-excluded (not
  32..62); UB <0/>=64 stands. seg_len==0
  history needs hist>0 + known lf.x.
- Payload/C4: INT64_MIN always masked via
  sole caller (1765-1769); unmasked hazard
  direct-call only. payload_limit underflow
  shown small byte_limit; shipped reachability
  (1875-1876/2022/2026) OWED; admission exact
  regardless (1871-1873). Alpha 1828 after
  1778-1779 only when has_c4.
- Pre-emption/inherit: max_z -r 2201 dead
  (already traversed); bundled 2228 unreach-
  able shipped order (allow_arith+n>=1024
  pre-empted bitplane, else never runs);
  allow_arith never false shipped, write_rice
  path hypothetical; arith abandon 363-364
  first. constant_value dump only if inherit
  wins+dump+survives, likely always 0 (kind-0
  4991 vs inherit kind>=2 7478-7480); cache/
  last_lpc retention not proven live reuse;
  lpc_source incumbent's, coeffs prev's --
  DDS ==2 can mislabel inherited coeffs.
- Warmup/wrap/probe/C5: coeffs==order kinds
  3/4/5/7 + kind6 8754-8766; kind2 order1-4
  empty coeffs exception. Validate caps kind-
  scoped. Rice wrap count ~2^29-2^30 k=30
  (64-bit; 32-bit earlier), mean->inf cast UB
  scope owed. Probe order>kMax at warmup_
  count harmless, guard protects later use.
  C5 pred==0 OR partner-unknown (1899-1901);
  C4-alone 2036 vs C4+C5 2046 screens distinct.
  WAVE82 form-2 summary is WAVE82_AUDIT:62-81.
- G1/G2/G6+G3 owed stands; owner decision open.

Wave-85 corrections (govern over wave-84 where
named; gate NOT met at wave-84 audit: cumulative
e8 runner 22/33 verified pin 2c671d4 pre-h48
partial not a total, runner active; wave-83
"verified at 0aacb1e" was an as-of head, not
the runner pin -- wave-84 "pin wrong" misstates
it; execution also requires blanks/owner/G-item
closure, no compile/run authorised, probe never
compiled/run, owner fix-vs-freeze + fix-scope
(warmup/cross/kind-1/mlp48) OPEN before blank-
filling, no gain claimed; codec.cpp lines
unless probe:):
- Depth: record.depth only for winning recorded
  leaf (7349/7367-7372; DP re-encode 9754-9772),
  =encoder meta.depth both paths; plain =
  decoder split depth (159-162/8401-8406/8704-
  8707/8905/9149/9323/9372-9373/9905); DP
  encoder-decoder = gate(interval)-gate
  (nominal) signed (9542+9149/9685/9771 vs
  9892-9895). Gain-trend 7435 inert in its
  screening encode (entropy_effort=0, F35 1418
  sole consumer); consumption only via later
  mode-3/bundled/inherit re-encode, not
  7439/7342 (with_mode3=false default).
  Mode-3 also entropy_effort>=5 (submode1
  >=8), n=residuals after warmup not leaf
  length; strictness three comparisons
  (2191-2192, 2236-2237, 7349). DP also
  allow_wrapped_modes && !best.empty()
  (9540-9541), sparse-wrapped inner false
  (10195-10199).
- Filler/shift: warmup seeding probe:566-571
  no explicit bounds check, in-bounds absent
  size_t wrap at 555; wrap can alias OR go
  OOB (wave-84 exclusive reading wrong).
  Primary literal predicate probe:572-585:
  kind3/order>=1/coeffs==order/i<primary.size,
  pos=seg_off+warmup+i, break pos>=x.size,
  hist_ok pos>=order && kn[pos-j] all j;
  pos wrap can alias past check. Shift count
  defined 32..63, later-excluded >31; acc
  addition/accumulation overflow not excluded;
  UB <0/>=64 stands. seg_len==0 history:
  hist=min(64,seg_off), seg_off<=x.size, all
  kn[seg_off-hist..seg_off) known.
- Payload/C4: masked bitplane safe via sole
  caller (1813, mask 1765-1769, zeroed 1612);
  screen -r 1970, excess threshold=0 overflow
  1773-1775, C5-alone unmasked 1817-1819
  remain, shipped-pre-empted only (not
  direct-call only). Admission exact if trial
  completes; underflow destroys abandonment
  bound, byte_limit*8 wraps direct huge.
  Called alpha [-128,127]\{0}; direct
  alpha>INT_MAX-128 UB 1828.
- Pre-emption INT64_MIN ONLY (wave-84 dropped
  qualifier, false as written): bundled and
  Rice/write_rice are reachable shipped
  (try_c45 e>=5 4431/7458-7463, 2215, n>=1024
  1870; rice 2252-2267); unreachable is their
  INT64_MIN -r (max_z 2201, bundled lane,
  write_rice 297), pre-empted by bitplane
  z-loop 685-688 if n>=256 else arith 373;
  arith abandon 363-364 not guaranteed first.
  allow_arith never false shipped stands.
- Inherit: constant_value no shipped nonzero
  path (sole assignment fresh kind-0 4991,
  inherit incumbent kind>=2), dump prints
  every leaf 2778. last_lpc retention IS live
  reuse (right-sibling prev_lpc 8409-8410,
  coeffs 7485-7487); only cached_residuals
  inside unread via prev_lpc; winning/warm
  caches reset. lpc_source incumbent's, coeffs
  prev's; DDS base refit relabels correctly,
  mislabel only cascade-only neighbours
  retaining coeffs; source 3 collapses to 1;
  warm inherit flag cleared at entry.
- Coeffs/validate/rice/probe/C5: decoder-
  constructed coeffs==order kinds 3/4/5/7,
  kind6 incl. order0, kind2 order1-4 empty,
  kind0/1 order0, kind5 cross_coeffs==8;
  validate_spec kind-scoped, never checks
  coeffs.size()==order, kind6 shift only
  order>0. Rice wrap: k=30, all-INT64_MIN
  quotient/bits wrap count ~2^29, |r|<=2^62
  ~2^30, near-max average required, shipped
  frame cap 2^20 unreachable, probe owed;
  32-bit size_t truncates cast 265-267;
  mean->inf cast infeasible count. Probe
  order>kMax harmless only at warmup_count;
  ring order>=1/coeffs==order, seeding
  precedes guard. C5 pred==0-or-unknown needs
  candidate gates + INT64_MIN context; C4-
  alone/C4+C5 same lambda, different inputs,
  C5-alone build first. WAVE82 summary
  WAVE82_AUDIT:62-81 superseded where named,
  do not quote standalone (restated).
- G1/G2/G6 owed, G3 enumerated not closed;
  owner decision open as header.

Wave-86 corrections (govern over wave-85 where
named; gate NOT met at wave-86 audit: cumulative
e8 runner 22/33 verified pin 2c671d4 pre-h48
partial not a total, runner active on
55_kimiko since 17:42 UTC 2026-12-23, untouched;
execution also requires blanks/owner/G-item
closure, no compile/run authorised, probe never
compiled/run, owner fix-vs-freeze + fix-scope
(warmup/cross/kind-1/mlp48) OPEN, no gain
claimed; codec.cpp lines unless probe:):
- INT64_MIN order: arith first (2123-2129,
  -r 373), bitplane second (2140/2158, z-loop
  685-688); wave-85 order inverted. Arith
  abandonment 363-364 (every 1024th, before
  processing) may return before INT64_MIN,
  then bitplane next (n>=256; bundled n>=1024);
  n<256 arith always reaches it. Bundled
  reachability len>=1024 && have_best_spec &&
  kind>=2 (7458-7463); trial_bundled residual
  n>=1024 (1870), leaf len insufficient.
- Depth: record.depth assigned any temporarily-
  winning trial (7349/7367-7372), incl. later
  superseded/discarded; DP records discarded
  unless DP strictly wins (9791-9797), collected
  only stereo stream-0/dump (9754). Equalities
  hold RETAINED records only. 7342 is how
  mode-3/bundled/inherit re-encodes consume
  depth; only gain-trend screening 7436-7439
  inert. Mode-3 also allow_arith && n>=256
  (2140); 2236-2237 <= partitioned, bundled
  admission 2229 fourth comparison.
- DP/wrapped: allow_wrapped_modes also swapped
  trial 9498-9499; sparse inner false 10195-
  10199 disables both. DP also try_c8_dp e>=8
  (4432), len>=131072 (9540).
- Payload: alpha+128 (1828) only if has_c5,
  header gate 1808, non-empty 1820-1821, excess
  completes; admission exact only if incumbent
  bits exact/no wrap (254-274/2076-2103 vs
  2216-2226). Masked-bitplane safety verified.
- Inherit: lpc_source mislabel not cascade-only
  unless DDS-scoped: gain-trend OLS refits
  7082-7112 and coeff-descent 7919-7939 retain
  incumbent source (2/3 possible). constant_
  value printed retained dumped records 2778,
  not every leaf. last_lpc/warm-flag/source
  3->1 verified stand.
- Probe: ring_pushable no shift bound (696-702);
  ranking ldexp -shift 830-832 before guard
  757-759, shift==INT_MIN overflow, inf/NaN
  into sort 847-852; order>kMax also ranking
  loop 824-825. seg_len==0 long cast 601-603
  overflow caveat owed. Seeding-before-guard
  stands.
- G1/G2/G6 owed, G3 enumerated not closed,
  G4/G5 pinned/narrowed waves 58-60 do not
  re-list owed unchecked; decoder refuses
  form!=0 (8792-8795); owner decision open.

Wave-87 corrections (govern over wave-86 where
named; gate NOT met: held-out 22/33 verified at
wave-87 audit, pin 2c671d4 pre-h48, partial not
a total, runner untouched; blanks/owner/G
closure also required, probe never compiled/run,
owner fix-vs-freeze+scope OPEN, no gain claimed;
codec.cpp lines unless probe:):
- INT64_MIN: arith first UB -r only inside
  write_residuals if allow_arith && non-empty
  (2123-2129/373; Rice screening 2076/2095
  earlier but wrapping-safe 249-264); shipped
  allow_arith never false (4341/7346/7437) but
  bullet false for direct false call. After
  abandonment bitplane+mode-3 intervene before
  bundled (2215-2228); bundled pre-empted, not
  next. Bundled also !bundled_done && try_c45
  e>=5 (7458-7463/4431), try_bundled &&
  allow_arith (2215), leaf-return/DDS paths
  only (8466/8501).
- Depth: meta.depth every try_exact (7342),
  sole consumer mode-3 F35 (1418) only
  entropy_effort>=5 in allow_arith&&n>=256
  (2140/2175, submode1 >=8 2183); bundled/
  inherit consume only via mode-3 sub-trial;
  gain-trend winner re-runs try_exact (7439).
  "Fourth comparison" undefined counting;
  bundled admission 2229 additional only.
- Swapped also e>=5/stereo/len>=8192/!best
  (9498-9499); DP also allow_wrapped_modes &&
  !best (9540-9541). Sparse false stands.
- G4/G5 specified, implementation/enforcement
  owed under G1 (no wrapper/validator/reader);
  not closed. G1/G2/G6 owed, G3 enumerated.
  ROADMAP enumerations lagged 85 corrected 87.

Wave-88 corrections (govern over wave-87 where
named; gate NOT met: held-out 22/33 verified at
wave-88 audit, pin 2c671d4 pre-h48, partial not
a total, runner untouched; blanks/owner/G
closure also required, probe never compiled/run,
owner fix-vs-freeze+scope OPEN, no gain claimed;
codec.cpp lines unless probe:):
- Bundled incumbent trial !bundled_done &&
  try_c45 && kind>=2 && len>=1024 (7458-7463),
  split-close-DDS (8466, not leaf-return) and
  terminal (8501) only; inherit variant also
  trials bundled+mode-3 try_exact(variant,true,
  true) (7500) under inherit gates (7478-7500),
  incl. after bundled_done; order gain->mode3->
  bundled->inherit (8464-8467/8499-8502).
  Wave-87 universal bundled gate retracted.
- Depth/mode-3 gate encoder-trial only; decoder
  consumes depth/F35 (8905/1418) and accepts
  submode1/bundled at any count/effort
  (2420-2443/2305-2320), no allow_arith gate.
- Selection exact only for bundled admission;
  arith/bitplane/mode-3 charged 19/27/28+8B
  (2131/2169/2192-2194) overstate actual ue
  header (2238-2250); ties arith>bitplane,
  bitplane/arith>partitioned, Rice>partitioned
  (2236-2252). Actual-smaller/tied can lose.
- Decoder bounds wider than encoder: Rice/
  excess/gap k=31 accepted (2278/2293/2366/
  2335, u5 unchecked; encoder k<=30, gap<=24),
  partitioned order 0 and 7 accepted (2285-2288;
  encoder 1..6). G2 must classify decoder-
  accepted/encoder-unemitted, not invalid.
- DP inherit asymmetry: encoder try_inherit=
  false (9559), per-interval prev_lpc=nullptr
  (9682-9685/9771-9772); decoder prev_lpc
  persists across DP intervals (9858/9898),
  form-0 inherit accepted (8792-8798); crafted
  cross-interval inherit decodes, never emitted.
- Frame order swapped (9498-9510, byte-strict)
  -> DP (9540-9541, admission byte-strict vs
  possibly-swapped best 9795-9800, inner plain
  best_mode 9561) -> sparse wrapper byte-strict
  (10195-10222, wrapped modes disabled inside).
- G1/G2/G6 owed, G3 enumerated not closed,
  G4/G5 enforcement owed; owner decision open.

Wave-89 corrections (govern over wave-88 where
named; gate NOT met: held-out 22/33 verified at
wave-89 audit, pin 2c671d4 pre-h48, partial not
a total, runner untouched; blanks/owner/G
closure also required, probe never compiled/run,
owner fix-vs-freeze+scope OPEN, no gain claimed;
codec.cpp lines unless probe:):
- Bundled: !bundled_done && try_c45 &&
  have_best_spec && best_spec.kind>=2 &&
  len>=1024 (7458-7463); inherit separate
  !inherit_done/try_inherit/prev_lpc/
  have_best_spec/kind/len/same_spec gates
  (7478-7500), can run after bundled_done.
  Sites: winning-split close-DDS gate
  (8413-8414/8450-8467; gate fail => split
  returns 8470, parent trials never run) or
  non-split-winning fallthrough (8476-8503);
  mode-3 also pre-split (8413); order local
  to 8464-8467/8499-8502. Leaf len>=1024
  does not guarantee search: trial_bundled
  returns n<1024 (1869-1870), residuals
  len-warm (4251-4264).
- Decoder no effort/allow_arith gate for
  submode-1/bundled, subject to syntax/
  cross/payload/outlier bounds (2305-2418,
  2420-2453; C4 count 0 rejected, wave-88
  any-count retracted); depth consumed only
  as submode-1 F35 (1312-1321/1418), meta.
  depth set 8904-8913, negative clamped
  max(meta.depth,0); submode-0/bundled
  ignore depth.
- Selection charged headers 19/27/28 vs
  actual ue header (ue_bits 1719-1721):
  overstates payload <=254B, equals
  255-510B, understates >=511B (wave-88
  overstate-only retracted); arith actual
  2+ue_bits, bitplane 10/11+ue_bits
  (2217-2226/2238-2250); Rice/partitioned
  exact for chosen params (2076/2087-2102);
  bundled admission exact only for screened
  trial found (1855-1857/2227-2232); ties
  are charged-bit ties (2236-2252).
- Decoder k u5 unchecked plain 2278,
  partitioned 2293, excess 2366, gap 2335;
  acceptance subject to Rice caps
  (309-322/2475-2480), gap position bounds
  (2337-2354); partitioned order 7 needs
  count>=128, order 0 count>=1 (2285-2288);
  encoder partitioned residuals>=256,
  part_len>=32 (2082-2086), plain/part/
  excess k capped neighbour search
  (254-285), gap k 0..24 (1725-1735).
- DP: no inherit emitted at all inside DP
  (try_inherit=false 9559; prev_lpc nullptr
  default 7177, calls 9682-9686/9768-9772);
  decoder prev_lpc once per stream (9858),
  every DP interval (9892-9898); crafted
  cross-interval form-0 inherit decodes if
  predecessor coeffs non-empty (8792-8798).
- Frame gates: swapped effort>=5/stereo/
  len>=8192/wrapped/non-empty (9498-9504);
  DP try_c8_dp effort>=8 (4432), len>=
  131072 (9540-9541), plain best_mode
  (9561-9562), admission 9791-9798
  (wave-88 9795-9800 citation corrected);
  sparse admission 10195-10217.
- Ties: bitplane mode2>1>0 (2151-2166);
  mode-3 submode0>1, must beat incumbent
  payload >=1B (2181-2194); Rice k
  neighbour k-1>k>k+1 capped 0..30, not
  global optimum (254-285); partitioned
  lowest order, gap smallest k win ties
  (2083-2102/1728-1735); sparse sequential
  byte-strict candidate order, ties retain
  incumbent (10017-10161/10187-10217).
- Decoder-accepted/encoder-unemitted:
  bundled outlier_count n/4<count<=count
  (2331-2335 vs encoder <=n/4 1778-1779),
  arith-excess small counts (2356-2364 vs
  encoder >=64 + strict, tie Rice
  1787-1794/1845-1852); short DP frames/
  intervals (decoder any count<=len,
  lengths>=1 tiling 9882-9903 vs encoder
  len>=131072, intervals>=4096
  9635-9654/9715-9739).
- Prev-LPC resets per stream (9856-9858),
  updated only kinds 3/4/5/7 (8888-8890),
  persists across kinds 0/1/2/6; inherited
  spec becomes predecessor, chains
  (8796-8799).
- G1/G2/G6 owed, G3 enumerated not closed,
  G4/G5 enforcement owed (protocol status,
  not codec-derived); owner decision open.

Wave-90 corrections (govern over wave-89 where
named; gate NOT met: held-out 22/33 verified at
wave-90 audit, pin 2c671d4 pre-h48, partial not
a total, runner untouched; blanks/owner/G
closure also required, probe never compiled/run,
owner fix-vs-freeze+scope OPEN, no gain claimed;
core/src/codec.cpp lines unless stated):
- Mode-3 at 8413 is after split children
  (8405-8412), before split decision (8414),
  not pre-split (wave-89 "pre-split" and
  "parent trials never run" retracted);
  close gate is dds_extreme && len>=8192 &&
  (joint_flags&129 or split close)
  (8450-8452); gate fail returns split (8470)
  with parent gain/fine/coeff/bundled/inherit
  unrun, but 8413 mode-3 already ran.
- Bundled also needs try_bundled && allow_arith
  (2215; allow_arith default true 4341),
  try_c45 effort>=5 (4431), residuals n>=1024
  (1869-1870); bundled_done/inherit_done are
  consumed before trial/same_spec outcome
  (7461-7463/7482/7499-7500); residuals are
  len-warm (3580-3582/3647, call 4251-4264).
- Depth: F35 is submode-1 only (else branch
  1321, F35 1418; 1312-1321 is submode-0);
  decoder depth >=0, root/DP-interval 0
  (9895/9905), cap >32 (8700); negative depth
  is encoder depth+depth_offset (7342/7435),
  clamped max(meta.depth,0) at 1418 only;
  submode-0/bundled ignore depth.
- Charged 19/27/28 vs actual ue headers:
  overstate <=254B, equal 255-510B, understate
  >=511B (1719-1721/2217-2226/2238-2250);
  empty payload is no candidate (2121-2132/
  2168-2169); charged headers also drive
  byte_limit abandonment (2111-2119/2127-2128/
  2147-2150/2176-2180), so actual winners may
  never be generated. Final ties: bitplane
  beats partitioned, loses Rice/arith;
  arith beats partitioned, loses Rice;
  partitioned loses Rice (2236-2252).
  Bundled exact only vs generated incumbents
  and screened trials (1916-2014/2216-2232).
- Mode-3 payload >=1B rule only vs existing
  bitplane incumbent; else win28 vs charged
  Rice/arith/partitioned (2176-2194);
  submode-1 needs entropy_effort>=8 (2183),
  mode-3 >=5 (2175), bitplane residuals>=256
  and allow_arith (2140).
- Rice tie priority k>k-1>k+1, capped 0..30,
  mean-seeded neighbours, not global optimum
  (254-286; wave-89 k-1>k retracted);
  partitioned lowest encoder order 1..6 only,
  residuals>=256, residuals/partitions>=32
  (2082-2102); gap smallest k 0..24 wins ties
  (1728-1735).
- Decoder-accepted/encoder-unemitted also:
  k=31 plain/partitioned/excess, gap_k 25..31
  (2278/2293/2335/2366 vs encoder caps
  255/1728/1787), partitioned order 0/7 and
  small-count forms, bundled residuals<1024,
  use_cross=0 with cross present and
  unscreened alpha/threshold (2028/1916-2014),
  submode-1 below effort/residual gates,
  arith-excess tie/loss vs Rice at count>=64
  (1845). Enumeration non-exhaustive.
- DP gate also allow_wrapped_modes &&
  !best.empty() (9540-9541); DP uses pre-swap
  best_mode (9561-9562, swap win 9504-9509
  does not update it), admission byte-strict
  vs possibly-swapped best (9791-9798);
  sparse admission 10210-10217, candidate
  order 10000-10161.
- Decoder DP count is ue+1: 1<=count<=len,
  len=0 rejects all, lengths>=1 tiling
  (9882-9903). Prev-LPC resets per stream per
  frame (9856-9858), updated after validate,
  before residuals, kinds 3/4/5/7 only
  (8887-8890), persists across 0/1/2/6;
  crafted form-0 inherit also needs form=0,
  non-empty predecessor coeffs (8792-8798)
  and successful validate/reconstruction.
- G1/G2/G6 owed, G3 enumerated not closed,
  G4/G5 enforcement owed (protocol status,
  not codec-derived); owner decision open.

Wave-91 corrections (govern over wave-90 where
named; gate NOT met: held-out 22/33 verified at
wave-91 audit, pin 2c671d4 pre-h48, partial not
a total, runner untouched; probe never
compiled/run, owner fix-vs-freeze+scope OPEN,
no gain claimed; core/src/codec.cpp lines
unless stated):
- 8413 calls run_mode3_final after split
  children, before 8414 decision; trials only
  if entropy_effort>=5 && have_best_spec
  (7395-7397), incumbent spec, kind 0/1 no
  residual trial (4168-4175), re-runnable
  8465/8500/bundled/inherit (7463/7500).
  Close-gate failure returns split, parent
  DDS/gain/fine/coeff/bundled/inherit unrun.
- allow_arith vacuous: default true (4341),
  never cleared, gates 2123/2140/2215 never
  fire. Bundled via run_bundled (try_c45) or
  run_inherit (try_inherit, 7478-7480/7500);
  done flags set only after gate pass
  (7461/7482), gate failure retryable.
- Depth: segment_gate_depth<=0 (159-163),
  offset=-gate(nominal) (9149), root
  gate(nominal) (9372-9373), encoder meta.depth
  = decoder depth normally; DP interval root
  gate(interval) (9685/9771), nominal offset
  inherited (9542), decoder DP root 0
  (9892-9895): encoder = decoder +
  gate(interval)-gate(nominal) >= decoder,
  feeding F35 (1418). Negative not DP case;
  max(depth,0) clamp inert decoder-side.
- byte_limit is periodic abandonment threshold
  on emitted bytes, not payload cap: limits
  2154-2157/2184-2187, bundled 1875-1877/
  2022-2027/1808-1820; checks arith/1024
  (363) then unchecked finish (396), bitplane
  per plane (702/730), masked (1628/1659),
  mode-3 (1268/1297/1523); finish emits >=1B
  (range_coder.hpp:55-63), empty=abandonment;
  over-limit candidates may generate and lose
  charged selection, winners may never generate.
- Ties also: mode-3 win28 strict vs Rice/
  arith/partitioned (2176-2180); bitplane
  2>1>0, submode 0>1 strict payload
  (2151-2166/2181-2196); bundled strict vs
  incumbent (2229), first screened wins ties
  C5->C4->C4+C5 (1871-1873/2029-2050); leaf
  re-encode equal retains incumbent (7349);
  pairwise charged ties only when both
  generated; arith beats bitplane charged tie.
- Mode-3 win28 always includes bitplane bound
  (SIZE_MAX if none), final charged selection
  applies; >=1B vs existing bitplane incumbent
  stands; caller gates above also apply.
- Decoder-unemitted non-exhaustive (WAVE90
  "completed" retracted) also: submode-0/1
  below effort/residual/incumbent gates
  (2420-2453), bundled alpha=0 (encoder excl.
  1936, decoder -128..127 2315-2320), C5
  partner-known<n/2 (encoder 1893, decoder
  2404-2416, threshold ue<=2^62 2326-2335),
  bitplane modes residuals<256, zero-length
  range payloads (2378-2381/2429-2437/
  2461-2464/2356-2364, zero-padding decode);
  all subject to caps 2475-2480 etc; arith-
  excess tie at excess/outlier count>=64.
- DP also try_c8_dp effort>=8 (4432);
  dp_params disables section/cache/template/
  DDS/joint/synth/pitch/gain-trend/inherit
  (9542-9560), retains bundled C4/C5, mode-3,
  allow_arith, depth_offset in intervals.
  Sparse inner allow_wrapped_modes=false
  (10195-10199), mode-3/bundled/inherit remain
  possible inner; decoder sparse-inner 6/7
  refused (9818-9822).
- Prev-LPC: kind 0/1 early-return before
  validate/update (8712-8719), kind 6 coeffs
  no update, update after validate/NLMS
  before warmup/residuals (8832-8913), later
  failure already mutated state; crafted
  form-0 inherit needs kind-3 order-0
  (8786-8798) + validate bounds (8562-8579).
- G1/G2/G6 owed, G3 enumerated not closed,
  G4/G5 enforcement owed; owner decision open.

Wave-92 corrections (govern over wave-91 where
named; gate NOT met: held-out 22/33 verified
at wave-92 audit, pin 2c671d4 pre-h48, partial
not a total, runner untouched; probe never
compiled/run, owner fix-vs-freeze+scope OPEN,
no gain claimed; core/src/codec.cpp lines
unless stated):
- allow_arith conjunct only is vacuous: default
  true (4341), never assigned; companion gates
  still fire (!empty 2123, residuals>=256 2140,
  try_bundled 2215). Wave-91 "gates never fire"
  narrowed accordingly.
- bundled_done/inherit_done set after gate pass
  (7461/7482) but each lambda runs at most once
  per node (8466/8467 vs 8501/8502 mutually
  exclusive); no retry occurs. inherit_done is
  consumed before same_spec (7499), bundled_done
  even if trial_bundled generates nothing.
- Bundled payload_limit (1808-1809) underflows
  when header_bits<8*byte_limit but
  header_bits/8+4>byte_limit: abandonment
  vacuous in that window, admission still
  strict-exact (1871-1873/2229); production
  reachability unproven, code-arithmetic
  window only. Governing limits win_limit
  2147-2150, win28 2176-2180, arith 2127-2128,
  excess-arith 1789-1790.
- Mode-3 checks: per-plane 1268 both submodes,
  intra-plane 1297 submode-1 only, final 1523
  before finish; plain/masked bitplane
  plane-start only (702/1628), unchecked finish
  (730/1659). finish >=1B stands
  (range_coder.hpp:55-63).
- Citations corrected: gate_depth defined 9322
  (call 9372-9373); alpha read 2318-2320;
  threshold check 2326-2330; kind-3/4/5/7
  validate bounds 8561-8574.
- Prev-LPC also not updated by kind 2 (update
  kinds 3/4/5/7 only 8888-8890); inherited spec
  becomes predecessor, chains (8796-8798/8890).
  Sparse-inner mode-3/bundled/inherit possible
  only effort>=5 (submode-1 >=8); decoder
  refuses nested sparse 5/6/7 (10274-10277,
  9818-9822).
- G1/G2/G6 owed, G3 enumerated not closed,
  G4/G5 enforcement owed; owner decision open.

Wave-93 corrections (govern over wave-92 where
named; gate NOT met: held-out 23/33 verified
at wave-93 audit, pin 2c671d4 pre-h48, partial
not a total, runner untouched; probe never
compiled/run, owner fix-vs-freeze+scope OPEN,
no gain claimed; core/src/codec.cpp lines
unless stated):
- Done-flag gates named in full: bundled
  !try_c45 || !have_best_spec || kind<2 ||
  len<1024 (7458-7460), inherit additionally
  !try_inherit || !prev_lpc (7478-7481), set
  7461/7482. bundled_done does not bound
  bundled trials per node: inherit
  try_exact(variant,true,true) (7500) re-offers
  bundled in write_residuals (2215) after
  run_bundled ran; only the lambda is
  once-only. run_mode3_final (7395-7397) never
  offers bundled. bundled_done consumed even
  when trial_bundled returns empty at once
  (len>=1024 gate vs residuals len-warm
  4251-4264, n<1024 early return 1870;
  screening/admission empty 1871-1873).
- payload_limit window sharpened: pass needs
  header_bits < 8*byte_limit (1808), wrap iff
  header_bits/8 in {byte_limit-3,-2,-1},
  payload_limit in {SIZE_MAX-2..SIZE_MAX}
  (1809 size_t underflow, real code bug,
  abandonment/perf only: masked/plain checks
  1628/702 never fire, full payload encoded;
  admission strict-exact 1872/2229, no
  correctness/ratio impact; production
  reachability unproven; owner fix-vs-freeze
  OPEN, fix shape saturate or return trial
  when header_bits/8+4 >= byte_limit).
  byte_limit=0 unreachable (callers
  incumbent_bits/8+1 or best.bits/8+1,
  1875-1877/2022-2026; byte_limit_for
  bound/8+1 1875-1877).
- Limit checks are bytes_emitted() >
  byte_limit on complete bytes only
  (range_coder.hpp:72; partial byte + pending
  uncounted): byte_limit=0 abandons nothing
  before first plane (702/1628/1268, 0>0
  false), single plane overshoots arbitrarily
  before next plane-start check, mode-3 final
  1523 pre-finish only, finish flushes
  pending_+1 bits (range_coder.hpp:57-67,
  cite corrected from :55-63) unbounded in
  principle; exact admission absorbs all.
  Intra-plane 1297 every 1024 samples incl.
  i=0, encode+submode-1 only (1296).
- Governing limits are abandonment heuristics:
  arith charges fixed 19 header bits vs actual
  2+ue(size) (2124-2131), excess-arith
  (excess_rice_bits-18)/8 vs actual
  1+ue(size)+8*size (1793-1794), gated
  excess.size()>=64 (1788); selection exact
  (min 1797-1798; charged 2130/2169/2192).
  win_limit 2147-2150, win28 2176-2180, arith
  2127-2128, excess-arith 1789-1790 stand.
- Sparse-inner cites: inner encode_frame_plain
  same effort, allow_wrapped_modes=false
  (10195-10199); entropy_effort=effort (4371),
  try_c45/try_inherit effort>=5 (4431/4433),
  mode-3 entropy_effort>=5 (2175), submode-1
  skip <8 (2183); emission also needs
  residuals>=256 (2140), kind>=2, len>=1024,
  incumbent, inherit prev_lpc (7458-7481);
  sparse candidates no effort floor except
  grid lane 6 effort>=9 (10122). Decoder
  nested refusal stands (10276-10277, 9822).
- Prev-LPC encoder mirror: last_lpc_spec set
  only kinds 3/4/5/7, else has_last_lpc=false
  (7360-7366), split fallback left/prev
  (8409-8410, 8421-8426), consistent with
  decoder no-clear (8888-8890; kind 2 and
  0/1/6 no update, predecessor survives);
  frame-local both sides (9372, 9858).
  allow_arith vacuous conjunct, mode-3 check
  placement, citations (gate_depth 9322,
  alpha 2318-2320, threshold 2326-2330,
  validate 8561-8574) stand wave92.
- G1/G2/G6 owed, G3 enumerated not closed,
  G4/G5 enforcement owed; owner decision open.

Wave-94 corrections (govern over wave-93 where
named; gate NOT met: held-out 24/33 verified
at wave-94 audit, pin 2c671d4 pre-h48, partial
not a total, runner untouched; probe never
compiled/run, owner fix-vs-freeze+scope OPEN,
no gain claimed; core/src/codec.cpp lines
unless stated):
- Done gates in full include bundled_done/
  inherit_done and best_spec.kind<2
  (7458-7461,7478-7482), per search node, set
  only on gate pass (gate-failed call does not
  consume). run_mode3_final has no done flag:
  up to twice/node (8413 + 8465/8500);
  bundled/inherit only 8466-8467/8501-8502,
  never on a winning ordinary split. Inherit
  bundled re-offer needs !same_spec (7499),
  allow_arith (2215), residuals>=1024 (1870),
  screened candidates; shared gates + effort
  floors >=5 (4431,4433; only DP clears
  inherit, 9559) imply run_bundled already ran
  at that node. trial_bundled builds <=6
  trials (<=2 alpha 1957, <=2 thresholds 2013,
  <=2 C4+C5, loops 2030-2050), <=12/node;
  empty consumption includes no-candidate
  screening, not only 1870-1873.
- payload_limit window stands (1808-1809) but
  header_bits undercounts written header by 4:
  charged 13/21 (1804) vs written 17/25
  (1822-1828; decoder 2301-2311,2319-2320).
  Fix shapes NOT equivalent: saturate-to-0
  preserves candidate set; early return at
  header_bits/8+4>=byte_limit discards the
  payload_limit=0 band (header_bits/8 ==
  byte_limit-4; plane-start 0>0 false 702/1628
  still encodes, admission 1872/2229 exact
  could admit). Wrap adds candidates vs
  saturated limit only: no correctness or
  incumbent regression, but fixing can change
  output size (potentially larger); wave-93
  "no ratio impact" corrected to perf/
  abandonment only vs incumbent. Build
  byte_limit>=1 always (1875-1877,2022-2026);
  payload_limit and write_residuals limits
  (2111-2118) can be 0; three quantities
  conflated wave-93. Owner fix-vs-freeze OPEN,
  not fixed this docs wave.
- Limit checks: arith coder omitted wave-93:
  encode_residuals_arith checks only every
  1024 residuals, before 1024th/2048th/... (363,
  index pre-incremented), no pre-finish check
  (396); byte_limit=0 encodes <=1023 residuals
  unchecked, <=1023 never check. finish()
  emits pending_old+2 bits (++pending_ then
  1 + post-increment pending,
  range_coder.hpp:57-63,88-91) + 0-7 pad bits
  (:64-65), not pending_+1; pending/plane
  overshoot finite per trial (grows with
  sequence/leaf), uncapped in code, not
  unbounded independent of n. Intra-plane cite
  stands (1296-1299).
- Selection charged, not exact (wave-93
  "selection exact" wrong beyond excess min
  1797-1798): arith charge 19+8*size
  (2130-2131) vs actual 2+ue(size)+8*size
  (2248-2250), bitplane 27+8*size (2169) vs
  10+ue(size)+8*size (2238-2244), mode-3
  28+8*size (2192-2194) vs 11+ue(size)+8*size
  (2241-2244); ue_bits 1719-1721: all three
  overcharge size<=254, exact 255..510,
  undercharge >=511, so write_residuals can
  pick actually-larger / reject actually-
  smaller by ue delta; bundled admission vs
  actual incumbent (2216-2229) does not cure
  fallback choice. Excess-arith limit 0-branch
  dead (1787-1790: excess.size()>=64 =>
  rice>=70 => limit>=6).
- Sparse-inner conjuncts separated:
  residuals>=256 (2140) gates bitplane/mode-3
  only; bundled residuals>=1024 (1870), no 256
  gate; inherit emission neither (trial gate
  segment len>=1024, residuals len-warm
  4251-4264,3580-3582). kind>=2 is bundled/
  inherit trial gate on best_spec.kind;
  run_mode3_final no kind/len gate (7395-7397),
  kinds 0/1 return before write_residuals
  (4168-4175). entropy_effort=effort (4371)
  reaches write_residuals only with_mode3
  trials, else 0 (7344-7348); bundled not
  entropy-effort gated (2215). Grid lane 0 gate
  also relaxes effort>=9 (w_sum>0 vs mean
  >=0.5, 10144-10147), not only lane 6 floor
  (10122); decimation inner tlen<len
  (10188,10195-10199), leaf gates in
  transformed domain. Nested refusal stands
  (10276-10277,9822; allow_dp=false also
  refuses inner modes 6/7).
- Prev-LPC: right-child fallback
  left.last_lpc_spec else parent prev_lpc
  (8409-8410) vs split-result right else left,
  NO parent-prev propagation (8421-8426);
  mirror via consumption-side fallback chain,
  not SegmentResult alone. Per frame AND stream
  AND mode trial (encoder root omits prev_lpc
  9372-9376 + default 8517; decoder resets per
  decode-order stream 9858). DP encoder never
  emits inherit (try_inherit=false 9559,
  segment calls 9682-9686,9770-9772 no prev);
  DP decoder threads one prev_lpc across
  intervals, would accept form-0 (9892-9898).
  Decoder updates prev before residual decode
  (8888-8890 before 8902-8913); kind 6 with
  coeffs updates neither side (7360-7366,
  8888-8890).
- G1/G2/G6 owed, G3 enumerated not closed,
  G4/G5 enforcement owed; gated ON held-out
  33/33 (24/33 now); probe never compiled/run;
  owner fix-vs-freeze+scope OPEN.

Wave-95 corrections (govern over wave-94 where
named; gate NOT met: held-out 24/33 verified
at wave-95 audit, pin 2c671d4 pre-h48, partial
not a total, runner untouched; probe never
compiled/run, owner fix-vs-freeze+scope OPEN,
no gain claimed; core/src/codec.cpp lines
unless stated):
- Prev-LPC default cite corrected: default
  prev_lpc=nullptr at 7177 (forward declaration;
  search-function default 7189), not 8517
  (definition parameter, no default).
- Saturate-to-0 qualifier: preserves only the
  non-underflow payload_limit=0 band vs
  early-return; vs current wrap it removes
  candidates in the underflow band when a
  later plane-start check fires. Wave-94
  "preserves candidate set" unqualified wrong.
- Decoder header cite completed: 2 method bits
  read at 2276 (2301-2311,2319-2320 alone
  account 15/23 of written 17/25).
- allow_dp=false nested refusal also refuses
  inner mode 5, not only 6/7 (mode>4 throws
  9822; nested 5/6/7 refused).
- Kind 6 with coeffs: decoder prev survives
  (8888-8890), but winning encoder kind-6 leaf
  clears has_last_lpc (7364-7365); predecessor
  preservation only via parent fallback
  (8409,8424-8426). Flag-clearing distinguished
  from state update; "updates neither side"
  unqualified wrong for encoder flag.
- G1/G2/G6 owed, G3 enumerated not closed,
  G4/G5 enforcement owed; gated ON held-out
  33/33 (24/33 now); probe never compiled/run;
  owner fix-vs-freeze+scope OPEN.

Wave-96 corrections (govern over wave-95 where
named; gate NOT met: held-out 25/33 verified
at wave-96 audit, pin 2c671d4 pre-h48, partial
not a total, runner untouched encoding
75_komiku_level_10_finally_together.wav, newest
77_komiku_boss_6_swoop_attack.wav 2,003,828 B;
probe never compiled/run, owner
fix-vs-freeze+scope OPEN, no gain claimed;
core/src/codec.cpp lines unless stated):
- Prev-LPC root reliance sharpened: root call
  omits prev_lpc (9372-9376), relying on 7177
  forward-declaration default; 7189 search
  default unused by explicit internal calls
  (8520-8522,8534-8536); 8517 defaultless.
- Saturate-to-0 "only" too strong: preserves
  non-underflow =0 band and no-fire underflow
  candidates vs early-return (single plane or
  emitted stays 0 through all planes, decided
  by exact admission 1872-1873); vs wrap removes
  only underflow candidates where a later
  plane-start check fires (702,1628; gate 1808,
  payload_limit 1809, empty discard 1820).
  Wave-95 "preserves only non-underflow band"
  inaccurate without no-fire exception.
- Decoder header 17/25 is base/no-C4: method
  2 bits 2276, bundled 15 (2301,2305,2309-2311)
  + alpha 8 (2319-2320); encoder writes
  1822-1828, charged 1804 undercounts 4. C4
  extras (1805-1807) add equally to charged and
  written; delta remains 4.
- allow_dp refusals three-way, not one sentence:
  (a) sparse-inner allow_dp=false (10274-10277):
  initial mode 5/6/7 refused, no inner reread;
  (b) top-level allow_dp=true outer 6/7: inner
  mode 5/6/7 refused (9818-9822); (c) top-level
  mode 5 refused even allow_dp=true.
- Kind-6 predecessor preservation narrower than
  wave-95 "only via parent fallback": decoder
  prev survives (8888-8890, threaded 8704-8707);
  encoder winning leaf has_last_lpc=false
  (7364-7365, default 5200). Left child: right
  sibling falls back to parent prev (8409-8410).
  Right child: split output falls back to left
  (8424-8426); left none => parent predecessor
  lost in encoder output, decoder retains it.
  Whole node: has_last_lpc=false, later-sibling
  preservation only if left child via parent
  8409-8410. Asymmetry stronger than wave-95.
- G1/G2/G6 owed, G3 enumerated not closed,
  G4/G5 enforcement owed; gated ON held-out
  33/33 (25/33 at wave-96 audit); probe never compiled/run;
  owner fix-vs-freeze+scope OPEN.

Wave-97 corrections (govern over wave-96 where
named; gate NOT met: held-out 25/33 verified
at wave-97 audit, pin 2c671d4 pre-h48, partial
not a total, runner untouched encoding
75_komiku_level_10_finally_together.wav, newest
77_komiku_boss_6_swoop_attack.wav 2,003,828 B;
probe never compiled/run, owner
fix-vs-freeze+scope OPEN, no gain claimed;
core/src/codec.cpp lines unless stated):
- allow_dp (c) corrected: top-level mode 5 is
  NOT refused; decode_frame intercepts it as
  the sparse-PCM wrapper (10232-10238) and
  routes only modes <5,6,7 to decode_frame_plain
  (10234-10235, allow_dp default true 9808).
  Mode-5 refusal inside decode_frame_plain with
  allow_dp=true is unreachable from current
  callers; reachable refusals are (a) sparse-
  inner 5/6/7 (10276-10277,9818-9822) and
  (b) inner 5/6/7 after outer 6/7 reread
  (9820-9822). Wave-96 (c) was wrong.
- Prev-LPC 7177 default reliance is not root-
  only: DP interval calls also omit prev_lpc
  (9682-9686,9768-9772), same default as root
  9372-9376.
- Saturate-to-0 no-fire condition sharpened:
  bytes_emitted()==0 at every plane-start check
  (702,1628); emission during the final plane
  does not fire (wave-96 "emitted stays 0
  through all planes" too strong). Admission
  decided at 1872-1873 and rechecked 2227-2229.
- Header 17 never standalone: no-C5 17 is the
  C4-alone base before C4 extras (trials
  2030-2050; decoder throws if neither C4 nor
  C5, 2312-2314); only 25 (C5-alone) is a
  complete no-C4 header. Kind-6 leaf false is
  explicit clear 7365; default 5200 governs the
  fresh split result 8415.
- G1/G2/G6 owed, G3 enumerated not closed,
  G4/G5 enforcement owed; gated ON held-out
  33/33 (25/33 now); probe never compiled/run;
  owner fix-vs-freeze+scope OPEN.


## Wave-191 re-registration: warmup/kind-1 accounting fix (owner decision recorded)

Owner decision (Greg, 2026-12-26): option (i) fix + re-register.
Probe code change = new pin; gate arithmetic unchanged, bits
change. Nothing previously measured is invalidated (probe never
compiled/run before this amendment). Execution remains gated on
the recorded held-out 33/33 conclusion (audit recorded at commit
`87b8350`) and on the RAM floors below; one heavy job at a time.

### Accounting rule (the fix)

Warmup is charged at shipped effective width in every arm:
`warm * (stream_bits - wasted)`, replacing
`warm * stream_bits` at both probe charging sites (base arm and
candidate payload). This matches the format: warm-up values are
stored signed at effective width `width - w` (docs/FORMAT.md;
encoder `write_leaf` and decoder `read_signed` both operate at
`frame.stream_bits[s] - wasted`). The probe aborts before
scoring any leaf with `wasted < 0 || wasted >= stream_bits`.
Base-arm warmup count is the dump `warmup` field; candidate
arms recompute `warmup_count`. The validator aborts pre-compile
unless every scored usable kind-3 leaf satisfies
`warmup == min(segment_len, max(0, order - segment_offset))`,
and counts (reporting audit, not abort) violations on unscored /
non-usable leaves and on any leaf whose dump warmup can affect a
scored leaf through cross-store or reconstruction.

Cross store filters `predictor_kind >= 2`: kind-0/1 leaves store
no cross residuals, matching shipped `entropy_method < 0`
skipping. No other probe behaviour changes in this patch.

### Disclosed, not fixed (verdict record must repeat verbatim)

1. Cross context assumes non-swapped frames: stream-1 leaves
   condition on stream-0 dump coded residuals; shipped cross
   source is the first-decoded stream (stream 1 when swapped).
   Stream-0 knock-on to stream 1 is ignored; stream 1 is
   conditioned on dump coded residuals, stale when
   `replay_mismatch > 0`. No swap inference from dump order is
   used.
2. Entropy scoring is probe-hardcoded `entropy_effort=5`,
   `try_bundled=true`, identical in all arms; the mlp48 submode
   (archival effort ≥ 8) is never tried. Dump effort is recorded
   in meta `dump_effort`.
3. Candidates are deduped, ranked by coefficient distance,
   top-K attempted (guard-skips not exact-scored/backfilled);
   ring entries may be format-illegal (shift/L1) and still
   occupy age/admit. Measured gain is a lower bound within this
   frozen-incumbent leaf accounting only, not a bound on
   whole-file integration gain.
4. Dumps from sparse-wrapped (frame mode 5) frames, if any, are
   inner transformed-domain leaves treated uniformly; mode 5 is
   intercepted as the sparse-PCM wrapper by the decoder, not
   refused at top level.
5. Bundled C4/C5 and Rice paths are reachable in probe scoring;
   only their `INT64_MIN` negation sites are pre-empted by the
   earlier arith/bitplane trials. Validator residual-magnitude
   bounds: disclosed exposure, no bound claimed: the validator does not bound residual magnitude; bundled/Rice `INT64_MIN` negation sites are pre-empted only as stated, and any overflow in probe scoring on the frozen dumps would surface as an invalid attempt (aggregate/schema mismatch), never as a verdict.

### Hypothesis

Frame-scope coefficient codebook (ring age 2..32, cap 32/stream,
header `11 + ue(age-2)` pre-NLMS, cascade unchanged) saves, over
shipped form-0 inheritance, at least 0.03% of scored usable
kind-3 base leaf bits on the frozen dumps_all held-out
population, under shipped-effective-width warmup accounting.

### Population and denominators

- Inputs: splits `wave5-ai-data/splits387.json` (SHA-256
  `9805da6ce4eeeebd57ab5c8459eca4e1313e80be9ddc333dc61694d0b125d443`),
  dumpdir `wave191-registration/staged-dumps` (dump-set SHA-256
  over bytewise-sorted `<filename>:<size>:<sha256>` LF-terminated
  lines, filename including `.jsonl`: 
  `2c01a7ba402658617e1c6a7ea1d172ead837ac220f726e0a3ea5ef61f45cc688`;
  total dump bytes `194617772`; staging provenance: 105 regular
  files copied 2026-12-26 (1 MiB streaming copy, SHA-256 of each
  copy verified equal to source) from the heldout `.flac` entries
  of `wave6-ai/data/dumps_all`, whose 387 entries are symlinks;
  all 105 heldout sources resolve to
  `wave5-ai-data/dumps_hybrid/<base>.jsonl`; byte-identical copies
  of existing dumps only, regeneration voids this amendment).
- Population: dumps_all held-out, stride 1, exactly 105 dumps
  present (6 of 111 heldout entries are `.wav`-keyed and
  invisible to the probe splits parser); abort if ≠ 105.
  Expected `split_entries = dumps_present = 105`,
  `tracks_done = 105` on the gate run.
- Uniform dump-header `effort`: `5` (all 105 headers) (read from all 105
  headers by the wrapper validator; absent/non-uniform =
  invalid attempt, no substitution).
- Denominator: `denom_bits` = sum of base bits over ALL scored
  usable kind-3 leaves, including inherit/codebook-inapplicable
  ones. Leaf-bit denominator, not whole-file bits. Kind-3
  coverage (usable vs total kind-3) is reported from validator
  counts; no coverage floor is claimed.
- Numerator: `incremental_bits` = sum over scored usable
  kind-3 leaves of
  `min(base, inherit if applicable else base) −
   min(base, inherit if applicable else base,
       codebook if applicable else base)`,
  frame scope (ring reset per frame per stream). Track scope is
  reported only and never gates.

### Gate and kill criteria (integers, never rounded percent)

- Per-leaf admission strict: codebook admitted iff
  `codebook_bits < min(base_bits, inherit_bits)`; ties admit
  nothing.
- Pass iff `incremental_bits * 10000 >= 3 * denom_bits`
  (≥ 0.03%).
- Near-miss iff `2 * denom_bits <= incremental_bits * 10000
  < 3 * denom_bits` (0.02–0.03%): exactly one `--topk 8` rerun,
  identical pin/binary/inputs, whose integer verdict is final.
  A topk8 result below 0.03% (including a repeated near-miss)
  is a kill.
- Below 0.02% = kill: no topk rerun, no topk > 8. A kill closes
  form-2 at this incumbent; revisit only on a new
  incumbent/frame-size with re-registration.
- A pass authorises only pre-registering the whole-file 20 s
  trial (population, effort, exact admission vs final
  incumbent, 0.02% whole-file kill) — not integration, not a
  syntax change. Form 2 stays reserved/refused in the format
  until a whole-file trial passes and integration is separately
  decided.
- The probe `pass` field, `incremental_pct`, `gate_labelled`,
  and analyzer `gate_pass_ge_0.03pct` are ignored; the integer
  comparison above is the only verdict.

### Invalid run (no gate reading; diagnose; rerun = new attempt)

Exit ≠ 0; `tracks_done`/`split_entries`/`dumps_present ≠ 105`
(calib3: `tracks_done = 3` with `split_entries =
dumps_present = 105`); `split ≠ heldout`; stride ≠ 1;
`threads ≠ 2`; topk mismatch; `denom_bits == 0`;
`header_version_bad > 0`; `primary_mismatch > 0`;
`dump_order_violations > 0`; per-leaf rows ≠ `scored_usable`;
analyzer exit ≠ 0, analyzer `leaves ≠ scored_usable`, or
analyzer frame/track aggregates ≠ probe aggregates exactly on
the pinned integer fields (denom_bits, form0_bits, union_bits,
incremental_bits, leaves, inherit_applicable,
codebook_applicable, codebook_admitted, codebook_wins_base,
age_hist, best_age_hist; percentage floats ignored); strict
schema violation (exact field sets/types, bool is not int,
duplicate keys / NaN / Infinity / integral floats rejected);
stability violation (HEAD ≠ pinned commit, or tracked tree
dirty beyond untracked stage files of this sequence);
cross-stage meta inequality outside stage/created_utc/invocation
sub-objects; calib per-leaf rows not an exact multiset subset of
gate rows; gate/topk8 denom/form0/leaves/inherit_applicable or
per-row base/inherit differing, or codebook/incremental
non-monotone. `replay_mismatch`, `excluded_guard`,
`candidate_skips` are reported, not aborts. All attempts, valid
or invalid including killed/timed-out partials, are committed
and disclosed under attempt suffixes (`calib3-a1`,
`gate-topk3-a1`, `gate-topk8-a1`, …); the first valid gate run
at the pinned commit is the binding verdict; no repeat valid
run without re-registration. Any probe/analyzer/wrapper code
change after an invalid attempt is a new pin: all stages rerun,
prior attempts disclosed; a valid pass/kill at any pin binds
and bars re-pin shopping.

### Execution pins

- Pin = `main` HEAD at execution = the commit containing this
  filled amendment + probe patch + wrapper (full SHA recorded before compiling; any later commit needs a new amendment). Wave-192 status: the commit landing this amendment + probe fix is NOT the execution pin, because the wrapper below does not exist yet; the pin is the later commit that adds the wrapper (and re-records this amendment unchanged apart from the pin), and execution before that commit is not authorised. Clean tree (`git status --porcelain` empty,
  recorded in meta).
- Wrapper: `tools/inherit_form2_wrapper.py` (path pinned wave 192; file not yet authored — BLOCKER, execution not authorised until it lands in the pin commit; SHA-256 recorded in meta as
  `wrapper_sha256`). Stage-parent mode plus fresh
  measurement-child mode (exactly one target child;
  `RUSAGE_CHILDREN` there only). Expected labels/hashes/effort/
  byte totals/pinned commit are constants in the wrapper file;
  absolute splits/dumpdir paths are parent argv, local log only,
  redacted in committed meta/stderr exactly as pinned wave-53.
  Wrapper exit: 0 valid stage, 3 invalid attempt,
  4 pre-invocation abort, 2 usage.
- Compile (once, reuse for calib/gate/topk8; abort if binary
  path exists): `g++ -O3 -fopenmp -std=c++20 -I core/include
  tools/inherit_extended_probe.cpp -o inherit-form2-<pinned7>`,
  only if MemAvailable ≥ 2 GiB. Record `g++ --version` first
  line, binary SHA-256 in every stage meta. Compile peak RSS by
  `proc_poll:10` (chosen wave 192, no fallback after failure; sum of descendant RSS sampled every 10 ms from before exec to after wait, missed-peak disclosed; driver-only RSS is a labelled lower bound and does not satisfy the floor check).
- Non-held-out calibration first (new in this amendment, before
  any held-out invocation): synthetic logic test
  (`tools/inherit_synthetic_logic_test.py`) plus one probe run
  on non-held-out material (pinned wave 192: `validation` split of the same splits file, dumpdir staged byte-identically from the validation `.flac` dumps of `dumps_all` exactly as the held-out staging above, staged hashes recorded in the precalib artefacts before the run; `--max-tracks 3`, topk 3; staging not yet done — BLOCKER) for compile/RSS/wall smoke only. Its outputs are
  committed as `precalib` artefacts, never used for gate
  tuning, threshold choice, or population choice; any code
  change after it is a new pin and repeats it.
- Held-out calibration: `--max-tracks 3`, stride 1, topk 3,
  `OMP_NUM_THREADS=2` (threads hard-capped at 2 in code);
  calib-3 filenames/sizes
  `01_beethoven_eroica3_scherzo.jsonl` 2650679,
  `06_schubert_sonata_d784_andante.jsonl` 1400192,
  `07_bach_goldberg_var4_ishizaka.jsonl` 5352671
  (sum 9403542) (bytewise first 3). Analyzer
  runs on calib3 too and must satisfy invalid-run criteria
  (counts scaled to 3 tracks) before gate. Proceed to gate only
  if calib exit 0, `tracks_to_run = tracks_done = 3`,
  `split_entries = dumps_present = 105`, and MemAvailable ≥
  max(1 GiB, 4× calib peak RSS), rechecked immediately before
  every invocation (gate floor applies to topk8 and analyzer).
  Extrapolated gate wall = calib wall × (total dump bytes /
  calib-3 dump bytes) from exact byte counts; if > 4 h, stop
  and re-plan rather than starting. RSS is threads ×
  largest-track, not extrapolated; alphabetical first-3 may
  miss peak RSS.
- Gate argv exactly: `OMP_NUM_THREADS=2 <binary> <abs splits>
  <abs dumpdir> heldout 1 <stage per-leaf.jsonl> --inherit-only
  --topk 3` (calib appends `--max-tracks 3`; near-miss rerun
  identical except `--topk 8`). Analyzer argv exactly:
  `python3 tools/inherit_extended_analyze.py <stage
  per-leaf.jsonl>`; record `python3 --version` first line.
  Env whitelist: compile PATH+LC_ALL; probe
  PATH+LC_ALL+OMP_NUM_THREADS=2; analyzer
  PATH+LC_ALL+PYTHONUTF8=1+PYTHONHASHSEED=0.
- Outputs, never overwritten (abort if any exists):
  `docs/corpus/inherit-form2-<attempt>-<pinned7>.{stdout.jsonl,
  per-leaf.jsonl,analyzer.json,meta.json,stderr.txt}`; commit
  all five per attempt (analyzer.json absent + analyzer null
  only on killed probe, per wave-53 failure matrix). Meta
  schema/order, invocation sub-object order, label grammar,
  stability/retry/failure matrix, validator and strict-schema
  rules: as pinned waves 41–53 and corrected waves 54–97,
  consolidated in the wrapper; the consolidated checklist was
  independently checked against those amendments before blank-filling is complete (BLOCKER wave 192: checker + date not yet recorded; the wave-192 coordinator verified only the filled input values — splits SHA-256, dump-set hash over the saved listing, calib-3 sizes, header effort — not the consolidated checklist against waves 41–97).
- Validator (streaming, parent, before stage-file creation,
  after HEAD/status/version checks and ≥ 1 GiB MemAvailable):
  splits/dump-basename/calib-3 rules, header/leaf/nlms field
  sets and types, conditional legality, warmup equality above,
  residual-magnitude bounds above, and counts (total kind-3,
  usable, wasted>0, scored warm>0 with non-empty frame ring,
  Σ base-warm·wasted) for the reporting audit — all as pinned
  waves 53–97 except where this amendment supersedes.

### Verdict record (reporting audit) must list

Attempt history; per-stage checklist + observed
MemAvailable/floors; `uname -m`; validator counts above;
usable/scored/excluded_guard/candidate_skips/primary_mismatch/
replay_mismatch/header_version_bad/dump_order_violations;
frame/track aggregates; integer verdict arithmetic; kind-3
coverage (usable vs total, or unknown if unemitted); the five
disclosures above verbatim; and the accounting rule actually
used (effective-width warmup + kind-1 filter, this amendment).

Filled date: `2026-12-26` (wave 192). Wrapper path: `tools/inherit_form2_wrapper.py` (pinned, not yet authored). Remaining blockers before compile, exactly: (1) wrapper/validator/dump-effort reader authored + synthetic-tested (V0–V3 validator pieces exist in scratch, unlanded); (2) independent consolidated-checklist check recorded above; (3) validation precalib staging; (4) validator disposition for splits performer `\uXXXX` escapes — RATIFIED 2026-12-26 10:12 EET, field-sensitive unescape-equivalence as recorded in the ratification record below; integration into the wrapper remains part of blocker (1); (5) MemAvailable >= 2 GiB at compile/calib (506 MiB at wave-192 spawn, 404 MiB later — floor unmet, no local compile/run attempted; CI syntax-check only, which is not the pinned compile and produces no gate reading).
Staging provenance: as Inputs above (byte-identical staged copies
of existing `dumps_hybrid` dumps via `dumps_all` symlinks;
per-file SHA-256 equality verified at staging).
Held-out 33/33 audit/commit: `87b8350`.

### Ratification record (Greg, 2026-12-26 10:12 EET)

Greg ratified the `[PROPOSED]` items below **as drafted**; this
record changes no hypothesis, gate arithmetic, population,
denominator/numerator, accounting rule, or disclosure text.
The 08:35 EET decision the same day (form-2 option A,
fix + re-register) is the owner decision recorded at the head
of this amendment. Each item maps to the amendment section it
discharges:

| Ratified item (as drafted) | Amendment section |
|---|---|
| Validator bounds/table/GAP: DESIGN §6.2 header/format range table incl. the `stream_bits` mode/stream table (verify against codec frame code at pin; fallback = explicit 8..34 + `wasted < stream_bits` only, disclosed), frame-offset monotonicity-only check; §6.3 kind-7 lag abort above `kMaxTemplateLag`, `cross_coeffs` empty for kinds 3/4/7, `len(coeffs)==order` kinds 3/4/5/7, array-length-by-kind, signsign exact step sets transcribed at pin; §6.4 `VALUE_BOUND` −2^62..2^62−1, `EXTENT_CAP` 2^22, `COUNT_CAP`, `BITS_CAP`, position rules — conservative abort outside, never silently widen. GAP-4..10 dispositions (wave-173 §3): GAP-4a and GAP-5 fix-at-amendment (abort: kind-0/1 `warmup_values` nonempty; segment extent > `frame_samples`; `total_samples` mismatch), GAP-4b/6/7/8/10 accept + disclose (GAP-10: strict-parse/probe-extraction equivalence stays a hard gate), GAP-9 fixed via GAP-5 plus the wrapper rule (no partition on unvalidated extents) | Execution pins, Validator bullet (consolidated waves 53–97 rules) |
| Wave190 A1: dump-set hash line `<filename>` = dump filename including `.jsonl` | Population and denominators, Inputs (filled hash already uses this format) |
| Wave190 A3: split vocabulary not enumerated; any split string tolerated, only `heldout` counted (probe parity), exact 105/6 counts catch typos | Population and denominators; Execution pins, Validator bullet |
| Wave190 A4: performer shadowing — value equivalence only; identical-value shadowing masked, population identity exact, performer attribution not guaranteed; no positional tightening | Execution pins, Validator bullet |
| Wave190 A5: duplicate base across `.flac`/`.wav` = fail-closed abort | Execution pins, Validator bullet |
| Residual-magnitude bound: no tighter bound claimed — disclosed exposure exactly as drafted (bundled/Rice `INT64_MIN` negation sites pre-empted only as stated; overflow on the frozen dumps surfaces as an invalid attempt, never a verdict). The §6.4 `VALUE_BOUND` envelope above is the only magnitude envelope; disclosure 5 stands verbatim | Disclosed, not fixed, item 5; Execution pins, Validator bullet |
| Counted-not-aborted acceptances: warmup-relation violations on unscored / non-usable / cross-affecting leaves counted in the reporting audit, not aborted; `replay_mismatch`, `excluded_guard`, `candidate_skips` reported, not aborts; cross-store collisions counted/disclosed, aborting only if a collision touches a scored leaf's cross context (DESIGN §6.5) | Accounting rule; Invalid run; Verdict record |
| Compile-RSS method `proc_poll:10`, no fallback after failure, missed-peak disclosed, driver-only RSS a labelled lower bound not satisfying the floor check | Execution pins, Compile bullet |
| Splits performer `\\uXXXX` disposition, field-sensitive as drafted (wave191-validator-fix): base set and split strings raw-exact (any base/split escape aborts); performer compared JSON-semantically (probe raw substring unescaped, fail-closed on undecodable/lone-surrogate content, hazard characters still abort); one strict performer must have exactly one raw probe form (mixed encodings abort). Population and performer partition unchanged | Remaining blockers item (4) below — disposition ratified; integrating it into the wrapper remains part of blocker (1) |

Effect on the blocker list above: item (4) is discharged as a
decision; blockers (1) wrapper/validator/reader authored +
synthetic-tested (now including the ratified performer
disposition), (2) independent consolidated-checklist check,
(3) validation precalib staging, and (5) MemAvailable ≥ 2 GiB
remain exactly as stated. Execution is still not authorised
until the pin commit lands. Not ratified by this record (not
in the 10:12 enumeration, no inference either way): wave191
B1–B6 output-schema ambiguities, wave190 A6 (empty performer),
`replay_mismatch` gate semantics beyond the counted-not-aborted
acceptance above, and any `accounting_arm` naming.

## Wave-296 new freeze: absent `entropy_mode` disposition (owner decision recorded)

Owner decision (Greg, 2026-12-28, verbatim): "Form-2 A: new
freeze, absent entropy_mode semantics + re-pin (recommended)".
This record implements that decision as wave295 option A'
(exact frozen-schema pin, below). Scope under Greg's
decision, exactly: the disposition of a leaf `entropy_mode`
field absent from the frozen dumps, plus the stale
synthetic-test fix below, bundled into the same freeze
commit. One further disposition is included by the
coordinator, beyond Greg's verbatim `entropy_mode` wording,
and is flagged as such where it is recorded below
(`nlms.signsign_mode`); it is disclosed to Greg in the
wave-296 report and Greg may veto it before pin-fill. Apart
from those two absent-field dispositions and the test fix,
this decision waives nothing else: hypothesis, gate/kill
arithmetic, population, denominators, accounting rule,
disclosures, RAM floors, attempt accounting, and every
other pin in the wave-191 amendment stand unchanged. No gate
reading exists; nothing measured so far is a verdict.

### Wave-294 facts (why freeze F cannot execute)

Freeze F is `ed230ad`. On 2026-12-28, with MemAvailable
sustained at or above the 2 GiB floor, pin-fill landed as sole
commit `f6a69da` (wrapper pin line `None` ->
`ed230ade314dff2cb84391e3f14bc7aa2d5a37bf`, no other change)
and precalib a1 ran valid (compile + validation-split probe,
3 tracks, analyzer rc0); its five artefacts
`docs/corpus/inherit-form2-precalib-a1-ed230ad.*` landed in
`422526d`. Calib3 then aborted rc4 pre-invocation, consuming
no attempt and writing no artefacts: "leaf: field set/order !=
writer emission". Root cause, verified waves 294-296: the
frozen staged held-out dumps' leaves carry 25 top-level fields
and no `entropy_mode` — 777 held-out leaves in 105 files, of
which the calib-3 subset is 35 leaves (20+9+6), all
`entropy_method=3` — while wrapper `LEAF_FIELDS` expects 26
including `entropy_mode`, which the codec writer added
(`99ab50e`, 2026-12-20) after the dumps were generated with a
2026-12-19 binary. The 777 leaves are uniform at top level
only: nested `nlms` is 10 fields in 393 leaves and 9 fields
(no `signsign_mode`) in 384 leaves, so "all same shape" does
not hold for the nested object. Fixing the wrapper under
freeze F would break the descendant diff-whitelist;
regenerating dumps would break the frozen dump-set SHA-256.
Execution stopped fail-closed; no held-out bits were read.
Separately, exact-head CI run 52288250115 on `422526d`
completed failure: the synthetic wrapper test still asserts
the unfilled-pin state ("constants should abort"), which
pin-fill made false — by construction the first CI run after
any correct pin-fill had to go red, since the test file is
not in the descendant whitelist. That test fix is bundled
into freeze F2 and must never land alone: landed alone ahead
of F2 it is a non-whitelisted change that makes every stage
refuse and forecloses execution under freeze F. CI red on
`422526d` until F2 is this known test defect, not new
breakage. The fixed test must pass in both the freeze (pin
`None`) and pin-filled states without weakening the
fail-closed assertion.

### Absent-field semantics: exact frozen-schema pin (A')

Proof citations: wave296 track1 semantics proof
(`wave296/track1/REPORT.md`, checker
`wave296/track1/check_semantics.py`, run 2026-12-28, ALL
PASS), wave295 track2 forensic/option A'
(`wave295/track2/REPORT.md`), wave296 track2b frozen-schema
patch/report (range + `signsign_mode` distribution scans),
and the wave296 track5 independent review (sign-off
below). Their common verdict, recorded
here so this record stands alone: absent `entropy_mode` is
refuted as a value and proven as "unknown, unused"; absent
`nlms.signsign_mode` (track1) is a provable constant 0. This
amendment supersedes the wave-53 "older dumps missing current
fields abort" clause for these two fields only, on the
hash-pinned frozen populations only, by pinning the
validator to the exact frozen schema — a schema pin, not an
optional-field loosening. The exact rules:

1. `entropy_mode`: the validator's `LEAF_FIELDS` is pinned
   to the exact frozen 25-field schema (current 26 minus
   `entropy_mode`, exact order). A 26-field leaf aborts, as
   does any other missing/extra/reordered top-level field;
   accept-both (25-or-26) is rejected, since the registered
   bytes are uniformly 25-field and widening beyond them
   admits mixed-schema dumps by inertia. The absent value is
   unknown, not a constant: provably -1 when
   `entropy_method` is not 3 (24/777 held-out leaves), and
   unknown — chosen per leaf by exact trial at
   dump-generation time, written to the `.fls` bitstream,
   not recorded in the dump, and not recoverable from it —
   when `entropy_method=3` (753/777 held-out leaves; 35/35
   calib-3; 235/235 validation leaves). No rule of the form
   "absent equals X" holds for method-3 leaves. The absent
   field is never defaulted, inserted, synthesised, stored,
   or disclosed as a value — not into the dumps (which would
   fabricate provenance and change the dump-set hash) and
   not wrapper-internally as a stand-in mode — and no
   mode-dependent accounting or search may use one.
   Acceptance is licensed only because no form-2 consumer
   uses the value: the probe does not load
   `entropy_method`/`entropy_mode` and re-derives the
   incumbent, the analyzer never reads dumps, and in the
   wrapper the field fed only the `validate_leaf` consistency
   check, which F2 reduces to `entropy_method` legality
   (kind 0/1 => -1; else 0..3, unchanged). The method-3
   unknown range is verified {0,1,2}: every dump-era commit
   trials exactly modes {2,1,0} and the decoder rejects
   mode 3; mode 3 (bundle/mlp union, `3d631c6`
   2026-12-20T00:54Z) and mode 4 (bundled escape, in the
   same commit that added the field, `99ab50e`
   2026-12-20T02:52Z) both postdate the 2026-12-19 encoder
   binary that generated the held-out dumps and, reused,
   the validation dumps (wave296 track1/track2b proof,
   re-derived by track5; wave295's 0..3 is superseded).
   The verdict record must add exactly: "frozen leaves
   carry no entropy_mode (pre-99ab50e schema); historical
   method-3 mode in {0,1,2}, unknown and unused; 384/777
   held-out leaves in 33/105 files carry no
   nlms.signsign_mode (pre-94eae93 schema, sign-sign
   disabled/order/step 0, absent == 0 proven, never
   inserted)."
2. `nlms.signsign_mode` absent == 0. This field is absent in
   384/777 held-out leaves (33/105 files wholly; present value
   is 0 in all 393 leaves that carry it, and in all 235
   validation leaves). Unlike `entropy_mode` it is a provable
   constant: the field and mode 1 were created together in
   `94eae93` (2026-12-17) with default 0, and the symbol does
   not exist in the codec before that commit, so no pre-field
   writer could have used mode 1; independently, signsign is
   disabled with `signsign_order=0` and `signsign_step=0`
   in all 384 absent leaves, where the mode is inert under
   current semantics. The validator therefore pins `nlms`
   to the two exact frozen shapes — 10-field, or legacy-9
   without `signsign_mode` — under exactly these rules:
   legacy-9 is admitted only with sign-sign disabled +
   order 0 + step 0 (enabled/order/step nonzero with absent
   mode aborts); a present `signsign_mode` outside {0,1}
   aborts even when sign-sign is disabled; no value is
   inserted into the leaf or dump (absent == 0 is used
   comparison-only against the probe's absent-to-0 default,
   and sign-sign replay aborts explicitly on an absent
   mode). Mixed legacy-9/10-field shapes within one dump
   abort (every frozen file is shape-uniform); the mix is
   admitted at set level only (33 legacy-9 + 72 10-field
   held-out files), counted per file as `nlms_shape_files`,
   asserted exactly {"nlms9": 33, "nlms10": 72} in
   `validate_all` (held-out population only; precalib
   validation dumps are never leaf-validated), and logged
   by the parent. Any other missing/extra/reordered `nlms`
   field aborts; all other `nlms` checks are unchanged.
3. No other widening. Every other validator rule still
   aborts exactly as before; no blanket optional-field
   widening, and no legacy acceptance for any other field
   (track1's checker proves these two are the only absences
   in both staged populations: exactly 34/35 keys per leaf).
   The exact-25 pin applies only inside the hash-bound
   frozen populations: the registered dump-set SHA-256 must
   match first, as now (held-out 105 files; validation
   precalib set). A dump outside those populations is not
   admitted by this amendment. Dump bytes are never
   modified.

Scope-extension flag (coordinator-included, not Greg's
wording): item 2, the `nlms.signsign_mode` disposition, goes
beyond Greg's verbatim `entropy_mode` decision above.
Wave295's A' likewise did not cover it (it assumed frozen
leaves carry `signsign_mode`); track1 found the second
absence. The coordinator includes it in this freeze because
it is necessary: fixing only `entropy_mode` would re-abort
calib pre-invocation at the wrapper's exact `nlms` field
check on the first of the 384 legacy-9 leaves, consuming the
same fail-closed stop again. It is disclosed to Greg in the
wave-296 report. Greg may veto this inclusion at any point
before pin-fill: the freeze commit F2 is reversible until
pin-fill binds the pin to it, so a veto before pin-fill
removes item 2 (and execution then cannot proceed past
calib leaf validation without a further owner decision —
the veto does not silently drop the field check). Silence
is not recorded here as Greg approving item 2; the record
states only that it is included, disclosed, and vetoable
before pin-fill.

### Precalib a1 does not carry: superseded as guard, reruns at F2

Determination, from this protocol's own text (not a new
rule): the wave-191 Execution pins state of precalib "any
code change after it is a new pin and repeats it", and the
Invalid-run section states any probe/analyzer/wrapper code
change is a new pin with all stages rerun and prior attempts
disclosed. The absent-field wrapper changes are such a code
change, so precalib repeats. Freeze F2 supersedes freeze F
and pin-fill `f6a69da` as the execution pin (superseded, not
erased), and precalib a1-`ed230ad` is superseded as a
satisfying guard: artefacts are named and bound by pinned7,
their meta binds `pinned_commit` and `wrapper_sha256`, and
the held-out guard requires a valid precalib record at the
current pin, so the `ed230ad` record cannot satisfy F2. It
remains a valid, disclosed smoke under F — its validity is
not in question — but it provides zero shape evidence: the
precalib path never leaf-validates (it checks the staging
manifest/hashes and runs probe+analyzer on the validation
smoke material), its artefacts contain no dump leaves, and
the staged validation dumps behind it have the same legacy
shape (235 leaves, all `entropy_method=3`, no
`entropy_mode`) — which is precisely why the mismatch
surfaced only at calib3, the first stage to leaf-validate.
A1 must not be cited as evidence about leaf shape. The
binary is likewise bound through that record, so the new
sequence recompiles (or reuses only under the existing
bound-provenance rule at the new pin) and the old untracked
`inherit-form2-ed230ad` binary is removed, not allowlisted
under F2. Attempt accounting: numbering is per stage at the
pin, so the rerun is `precalib-a1-<newpinned7>`; the wave-294
`precalib-a1-ed230ad` artefacts stay committed and disclosed,
never overwritten, and count as no attempt at the new pin.
Calib3's rc4 consumed no attempt at either pin, and no
held-out bits have been read.

### Re-pin sequence (exact)

- [ ] New freeze commit F2: validator pinned to exact frozen
  25-field leaf schema + `nlms` frozen-shape disposition +
  synthetic-test fix bundled in (never landed alone) + this
  record, with the wrapper pin line reset to `None`
  (fail-closed). No other change rides along.
- [ ] Independent reviewer sign-off on F2 recorded (below)
  before pin-fill.
- [ ] Exact-head CI success on F2 (workflow conclusion
  success at that exact head; no shard claim).
- [ ] Pin-fill sole commit: only the wrapper pin line
  `None` -> F2 full SHA. Until this commit F2 is reversible
  and Greg's veto of the `signsign_mode` inclusion (above)
  remains open; pin-fill closes that window. Descendant
  diff-whitelist from F2 unchanged: only the pin line
  (normalised-equal) and stage-artefact additions may
  differ; anything else is pin drift and execution stops
  fail-closed.
- [ ] Wrapper `--dry-run` rc0 with no refusals; old
  untracked `inherit-form2-ed230ad` binary removed.
- [ ] Precalib rerun at the new pin (per above), artefacts
  committed; valid record required before any held-out
  invocation.
- [ ] Calib3, then extrapolated gate-wall check (> 4 h stops
  and re-plans), then gate, then near-miss topk8 only if the
  integer criteria call for it, then verdict record with the
  absent-field disclosure above.
- [ ] RAM floors unchanged, rechecked immediately before
  every invocation: MemAvailable >= 2,097,152 kB (2 GiB)
  sustained at compile/precalib/calib probe; gate/topk8/
  analyzer floors as pinned wave 191. The floor is not
  lowered by this record.

Pin mechanics note: Greg's confirmation of the freeze +
pin-fill mechanics remains unrecorded; wave-294 execution ran
under coordinator authority per the checklist/runbook, and
this record does not claim ratification. Greg's 2026-12-28
decision above authorises the new freeze and re-pin; it is
not recorded here as confirming pin mechanics beyond that.

### Independent reviewer sign-off (new freeze)

Independent reviewer sign-off (wave296 track5, 2026-12-28,
head `422526d` checked): SIGN-OFF WITH REQUIRED FIXES,
scoped. The reviewer re-derived the absent-field proof
(method-3 unknown in {0,1,2}), confirmed the exact-schema
design and the `signsign_mode` extension as necessary and
minimal, and rejected its forgery/confusion attacks on the
patched wrapper. Landing was gated on three exact fixes —
(1) merge the two draft protocol amendments into this one
record (Greg verbatim/facts/precalib-redo/sequence kept,
range {0,1,2} and this sign-off filled, actual `nlms`
rules and the exact disclosure sentence stated), (2) land
the stronger synthetic-test section 1 (9 bad-pin cases
incl. missing key, invalid non-pin constants, three mocked
dry-run cases) with the frozen-schema test sections, and
(3) assert and log `nlms_shape_files` — all incorporated
in this freeze F2 landing patch; no validator-logic change
was required. Scope limits, as recorded by the reviewer:
waves 41-97 clauses, gate/kill arithmetic, hypothesis and
accounting rule were not re-derived in full; probe,
precalib, calib and gate were not compiled or run; dump-set
SHA-256 values were not recomputed; CI run 52288250115 was
not queried; RAM/balloon, ai449, players and GPU were not
checked. This sign-off covers the technical disposition
only, not Greg's authorisation of the `signsign_mode`
extension, which remains flagged above, disclosed in the
wave-296 report, and vetoable by Greg until pin-fill;
silence is not approval.

No release/tag. Form 2 stays reserved/refused in the format.

## Wave-384 new freeze F3: RAM-floor amendment (delegated decision recorded)

Decision provenance: Greg, 2026-12-30, delegated all
FlitzSound decisions to Muse ("use best judgement and make
all decisions yourself!!! use as many of your highest
intelligence agents as possible at fix maximum possible
reasoning level"). Under that delegation Muse decided
(wave384 track4 form-2 unblock decision) to amend the
MemAvailable floors to measured-RSS-justified values via
this new freeze F3 and execute locally, rather than wait
for host-balloon deflation, move execution to CI, or
abandon form-2. This section is that amendment. It
supersedes every earlier RAM-floor statement in this
protocol (wave-41/45 floors, wave-191 Execution pins,
wave-296 re-pin sequence) where they conflict; earlier
text stands as history.

Scope, exactly: the MemAvailable floors, the wrapper pin
reset, and the synthetic-test / checklist-checker updates
that assert the floors. Nothing else rides along — in
particular no scratch fail-open fixes are bundled.
Hypothesis, gate/kill arithmetic (pass >= 0.03% leaf bits,
near-miss 0.02-0.03% -> one topk8, kill < 0.02%),
population (105 held-out dumps), denominators, accounting
rule, the five disclosures plus the wave-296 absent-field
disclosure, attempt accounting, and every other pin stand
unchanged. No gate reading exists; nothing measured so far
is a verdict. Calib3 has consumed no attempt at any pin
(wave320 interruption verified wave321; waves321-383
withheld pre-invocation).

### F3 floors (rechecked immediately before every invocation)

- compile >= 1.25 GiB (1,310,720 KiB), was 2 GiB;
- precalib probe >= 1 GiB (1,048,576 KiB), was 2 GiB;
- calib3 probe >= 1 GiB (1,048,576 KiB), was 2 GiB;
- validator >= 1 GiB, unchanged;
- calib3 analyzer >= 1 GiB, unchanged;
- gate-topk3 / gate-topk8 probe and their analyzers
  >= max(1 GiB, 4x calib peak RSS), formula unchanged.

Justification, from the measurement the protocol demanded
(precalib a1 at freeze F2, pin `bf0b415`, artefacts
`docs/corpus/inherit-form2-precalib-a1-bf0b415.*`, meta
`attempt_valid: true`): compile peak RSS 817,452 KiB by
`proc_poll:10` (sum of descendant RSS, overcounts shared
pages), probe peak RSS 33,196 KiB, analyzer peak RSS
27,204 KiB. The 2 GiB floors were set before any of these
were measured. Safety factors at F3: compile 1.25 GiB is
about 1.64x measured compile RSS; probe 1 GiB is about
30x measured probe RSS and equals the validator floor
that already binds the stage; the gate formula keeps its
4x factor on measured calib RSS. What a floor protects
against is OOM/crash mid-stage, whose protocol
consequence is a disclosed, retryable invalid attempt,
never a false verdict: the verdict is integer arithmetic
on probe output that must pass schema, count and
analyzer-equality checks, and verdict bits do not depend
on free RAM. Wall/RSS distortion under memory pressure
affects only the 4 h extrapolation planning stop (slower
calib makes it more conservative) and the 4x-factored gate
floor. Amending an execution-safety floor before any gate
reading exists, on measured evidence, does not move the
gate.

Two measurement caveats, stated so the justification is
not overstated. Compile RSS 817,452 KiB is a single
measurement (n=1) by `proc_poll:10`: it overcounts shared
pages, and the method can miss peaks between 10 ms polls
(missed-peak disclosed in the wave-191 pins); it is cited
as a measured sample with those properties, not as a
bound — same translation unit, flags and compiler at F3
plus the stop-if-over-about-1 GiB precalib rerun rule
below are what make the 1.64x factor adequate. Validator
RSS is unmeasured (no validator sub-object in the
precalib meta; it reads the full dump set in the calib
stage): its 1 GiB floor is unchanged from F2 and is
justified as unchanged and conservative, worst case a
retryable pre-invocation abort — not every invocation
floor is measured-RSS-justified, and this record does not
claim otherwise. Mid-stage risk, disclosed: floors are
checked immediately before each invocation, but the host
balloon can re-inflate during the roughly 53 s compile
or the gate run and OOM a stage that passed its floor;
the consequence is a disclosed invalid attempt and retry,
never a false verdict. MemAvailable and swap used are
therefore recorded before and after each stage in the
verdict record, and no parallel tracks run during the
whole execution window.

Operator procedure (external to the repo, revised under
the same delegation, recorded here so the record stands
alone): the GAP-3 F sustained-confirmation mechanism
(Greg, 2026-12-28) is retained — 5 consecutive 30 s
MemAvailable samples at or above the applicable stage
floor, fresh confirmation after a below-floor drop
between stages, trend logged not gating — but at the F3
floors above, not 2,097,152 kB. Greg's 2026-12-28
gate-floor (a) instruction (hold 2 GiB for gate/topk8
even if the formula floor is lower) — Greg's own
2026-12-28 choice — is revoked by Muse under the
2026-12-30 delegation, plainly as a revocation, not as
what was always intended: the formula max(1 GiB, 4x
calib RSS) already carries a 4x safety factor on a
measured quantity, and the 2 GiB hold is what blocked
execution. GAP-10
A (verdict appended to this protocol post-final-stage) is
retained. No parallel tracks run during the execution
window; swap used is recorded before/after each stage in
the verdict record (recorded, not gating).

Pin mechanics, recorded as decided: the freeze + pin-fill
mechanics (freeze commit with wrapper pin line `None`;
pin-fill sole commit recording the freeze SHA in that one
line; execution HEAD the freeze or a descendant differing
only in the pin line, normalised-equal, plus stage
artefacts; anything else is pin drift and stops
fail-closed) were coordinator-landed (`50e97d6`), executed
under freezes F and F2, and Greg's confirmation was
unrecorded through wave383. Under the 2026-12-30
delegation Muse decides the mechanics stand for F3 and
any successor freeze. This is a Muse decision under
delegation, NOT Greg ratification: Greg's confirmation of
the original coordinator-landed rule remains historically
unrecorded, and this record does not rewrite that fact.
It closes the pending item by decision, and changes no
mechanics.

### Supersession and re-pin sequence (exact)

Freeze F3 supersedes freeze F2 (`bf0b415`) and pin-fill
`cf02bb3` as the execution pin (superseded, not erased).
Precalib a1-`bf0b415` is superseded as a satisfying guard
by the same determination as wave-296 (any wrapper code
change is a new pin; precalib repeats; artefacts stay
committed and disclosed, never overwritten; numbering
restarts at the new pinned7). The old untracked
`inherit-form2-bf0b415` binary is removed, not allowlisted
under F3; the stale stage lock is removed only after a
PID-dead recheck at execution time.

- [ ] New freeze commit F3: this record + wrapper F3
  floors (`COMPILE_FLOOR_BYTES = 5 * GIB // 4`,
  `PROBE_FLOOR_BYTES = GIB`; validator/analyzer/gate
  formula untouched) + wrapper pin line reset to `None`
  (fail-closed) + synthetic-test F3 floor assertions +
  checklist-checker F3 assertions. No other change.
- [ ] Independent reviewer sign-off on F3 recorded below
  before pin-fill (scoped: floor arithmetic vs measured
  RSS, wrapper diff confined to floors + pin reset,
  protocol consistency).
- [ ] Exact-head CI success on F3 (workflow conclusion
  success at that exact head; no shard claim).
- [ ] Pin-fill sole commit: only the wrapper pin line
  `None` -> F3 full SHA. Descendant diff-whitelist from
  F3 unchanged: only the pin line (normalised-equal) and
  stage-artefact additions may differ.
- [ ] Wrapper `--dry-run` rc0 with no refusals (dry-run
  floor is the compile floor, 1.25 GiB); old untracked
  `inherit-form2-bf0b415` binary removed; stale lock
  removed after PID-dead recheck.
- [ ] Precalib rerun at the new pin under sustained
  confirmation at 1.25 GiB, artefacts committed; valid
  record required before any held-out invocation. Compile
  RSS is re-measured here; if it exceeds about 1 GiB,
  stop and re-justify before calib — do not proceed on
  the bf0b415 number.
- [ ] Calib3-a1 under sustained confirmation at 1 GiB
  (fresh confirmation after any below-floor drop), then
  extrapolated gate-wall check (> 4 h stops and
  re-plans), then gate-topk3 at max(1 GiB, 4x calib RSS)
  with fresh sustained confirmation, then near-miss
  topk8 only if the integer criteria call for it, then
  verdict record (attempt history including wave320
  interruption and F/F2 supersession; observed
  MemAvailable and swap used before and after each stage,
  with floors per invocation;
  five disclosures verbatim plus absent-field disclosure;
  GAP-10 A verdict append post-final-stage). Freeze lifts
  on verdict, pass or kill.

Feasibility, honestly stated from supervision sampler
history (waves321-383, 52 sampler files, reviewed
wave384): the 5-consecutive-sample criterion would have
been met at 1.25 GiB in 9/52 waves and at 1 GiB in 17/52
(2 GiB: once, wave320), with no 1.25 GiB window in
waves372-383 — roughly one wave in six recently, not
certainty. Those samples were taken with parallel agents
consuming RAM; the execution window therefore runs idle
(no parallel tracks, no supervision scratch tracks) to
beat those frequencies, and precalib may still wait hours
for its window.

Fallback, decided now so it is not re-litigated under
pressure: if sustained 1.25 GiB proves unreachable over a
further 48 hours after pin-fill, the compile floor is
lowered to 1.1 GiB (still about 1.44x measured) by the
same amendment pattern (new freeze, sign-off, re-pin,
precalib rerun) — not by CI execution or abandonment.

### Independent reviewer sign-off (new freeze F3)

Decision sign-off: SIGN OFF WITH REQUIRED FIXES R1-R6
(wave384 independent scoped review of the track4
decision; measured RSS and safety factors re-derived
from the bf0b415 precalib meta; verdict-bit
RAM-independence, CI-rejection grounds and RAM-history
feasibility verified). R1-R6 are incorporated in this
record and diff: checklist checker and checklist doc
updated to F3 floors (R1); all nine wrapper `2 * GIB`
sites enumerated and amended, including dry-run refusal
and reported `compile_floor_bytes` (R2); pin-mechanics
and gate-floor-(a) recorded honestly as Muse decisions
under delegation (R3); mid-stage balloon OOM risk
disclosed, MemAvailable/swap before and after each stage
(R4); validator RSS unmeasured caveat (R5); compile RSS
n=1 proc_poll:10 missed-peak caveat (R6).
[ ] Scoped diff inspection of the actual F3 diff still
required before pin-fill (the review signed the decision,
not this diff): wrapper diff confined to floors + pin
reset, synthetic tests assert new floors in both pin
states, no hypothesis/gate/population/disclosure change.
Sign-off covers the technical disposition only.

No release/tag. Form 2 stays reserved/refused in the format.

## Wave-389 new freeze F4: probe/analyzer/gate floor amendment (delegated decision recorded)

Greg delegated all FlitzSound decisions to Muse
2026-12-30. Under that delegation Muse decided
(wave389 F4 analysis, independently cross-checked) to
amend the probe, calib analyzer and gate floors to
256 MiB via this new freeze F4, rather than retry F3
unchanged, raise the start threshold, or reorder probe
before validator. This section is that amendment. It
supersedes the F3 floor list above where they conflict;
earlier text stands as history. Provenance is a Muse
decision under Greg's delegation, NOT Greg ratification.

Evidence, exactly: freeze F3 (`7c74837`) exact-head CI
success; pin-fill `693cfdf`; precalib valid artefacts
`07b5f2a` (compile RSS 809,828 KiB, binary identical to
the `bf0b415` build); exact-head CI success 50/50 on
`07b5f2a`. Wave388 idle watcher met the sustained
criterion (5 consecutive 30 s samples >= 1,048,576 kB,
peak 1,944,036 kB, already decaying about
202,000 kB/min) and calib3-a1 started immediately. The
wrapper then ran the in-process validator for about
39 minutes (population hash-binding plus leaf-by-leaf
validation of the full held-out dump set) before the
probe floor check, by which time the balloon had
re-inflated fully and MemAvailable was 486,772,736 B
(464 MiB), below the 1 GiB probe floor: rc4
pre-invocation abort, no attempt consumed, no probe or
gate reading. Disclosure: that aborted run did
leaf-validate all 105 held-out dumps (the validator
read them; nlms_shape_files logged) even though no
attempt was consumed and no probe or gate reading
resulted -- a validator read, not a gate reading; this
is carried into the F4 and verdict records alongside
the wave321 possible validator read and the five
verbatim disclosures plus absent-field disclosure.
Sampler history, corrected inclusive reparse (wave389
review R7; supersedes the analysis child's refuted
160-file / 2,804-sample / 9.0-minute / linear figures):
177 files, 3,123 samples, waves Dec 26-30; longest
>= 1 GiB episode 24.9 minutes (wave294), then 18.9
minutes (wave320), none near the 39 minutes the
validator inserts between criterion and probe check.
Decay is level-dependent (median about 191.8 MiB/min);
integrating it caps a single episode at about 21
minutes from the largest observed peak, about 26
minutes even from MemTotal, with expected time above
floor about 3 minutes from a normal trigger. Forty
minutes has never occurred. F3 is therefore
structurally unexecutable, not unlucky. A 512 MiB probe
floor would have aborted identically (464 < 512).

Scope, exactly: the MemAvailable floors below, the
wrapper pin reset, mandatory log-only MemAvailable
disclosure at probe/analyzer checks (review R3, no
new refusal), and the synthetic-test /
checklist-checker updates that assert the floors.
Nothing else rides along — in particular no scratch
fail-open fixes are bundled, and no check is added or
removed. Hypothesis, gate/kill arithmetic (pass
>= 0.03% leaf bits, near-miss 0.02-0.03% -> one topk8,
kill < 0.02%), population (105 held-out dumps),
denominators, accounting rule, the five disclosures
plus the wave-296 absent-field disclosure and the
wave388 validator-read disclosure above, attempt
accounting, and every other pin stand unchanged. No
gate reading exists; calib3 has consumed no attempt at
any pin.

### F4 floors (rechecked immediately before every invocation)

- compile >= 1.25 GiB (1,310,720 KiB), unchanged;
- precalib probe >= 256 MiB (262,144 KiB), was 1 GiB;
- calib3 probe >= 256 MiB (262,144 KiB), was 1 GiB;
- validator >= 1 GiB, unchanged (validator-start check,
  before the validator runs);
- calib3 analyzer >= 256 MiB (262,144 KiB), was 1 GiB;
- gate-topk3 / gate-topk8 probe and their analyzers
  >= max(256 MiB, 4x calib peak RSS), was
  max(1 GiB, 4x calib peak RSS); 4x term retained.

Justification: measured peak RSS probe 33,196 KiB
(256 MiB is about 7.9x), analyzer 27,204 KiB (about
9.6x), compile 809,828-817,452 KiB (1.25 GiB unchanged,
about 1.64x, n=1 proc_poll:10 missed-peak caveat as
recorded at F3). Validator RSS remains unmeasured
in-process (one supervision observation of wrapper RSS
about 114 MB mid-run, n=1, method unrecorded, indicative
not a bound); its start floor 1 GiB is unchanged and
justified as unchanged/conservative, not as
measured-RSS-derived, so no new claim rests on it.
The validator floor applies to gate stages too, so
every stage still starts in a >= 1 GiB criterion
window and decays toward baseline before the probe.
An uncaught validator MemoryError is fail-closed
(crash before file creation, disclosed), pre-existing
and unchanged by F4. Wrapper + probe + analyzer total
about 173 MiB. Gate-scale honesty (review R3): gate
probe RSS is unmeasured; probe peak is bounded by
2 threads x largest single track plus accumulated
per-leaf rows (it does not hold the corpus), the 4x
term is retained (about 129.7 MiB at measured calib
RSS, so the 256 MiB base binds), analyzer streaming
row-by-row is verified, and the worst case if gate
RSS exceeds headroom is a disclosed rc3 invalid
attempt, retryable, first-valid-binds unaffected.
Log-only MemAvailable disclosure at every probe and
analyzer floor check is mandatory in the wrapper
(log_floor), so executed headroom is on record; it
adds no refusal. Balloon-full baseline MemAvailable
median 451 MiB (>= 256 MiB in 97.0% of samples), but
non-stationary: waves385-388 median 398.7 MiB, only
90.8% >= 256 MiB, so recent margin is thinner than
the pooled figure suggests; the wave388 abort value
464 MiB passes the new probe floor with 208 MiB
headroom, and a below-256 outcome is a disclosed
rc4/rc3, never a false valid. What a floor protects
against is OOM/crash mid-stage, whose protocol
consequence is a disclosed, retryable invalid attempt,
never a false verdict: the verdict is integer arithmetic
on outputs that must pass schema, count,
analyzer-equality, cross-stage and HEAD/tree stability
checks; memory pressure routes only to rc4
pre-invocation abort, rc3 invalid attempt, or a killed
invocation recorded invalid. Amending an
execution-safety floor before any gate reading exists,
on measured evidence, does not move the gate. Mid-stage
balloon re-inflation risk and before/after
MemAvailable/swap recording stand as recorded at F3.
No further lowering without new measured evidence; if
F4 aborts again at a floor check, the next step is
validator/probe reorder analysis, not another cut.

Operator procedure unchanged from F3 except the floors
above: GAP-3 F sustained confirmation (5 consecutive
30 s samples at or above the applicable stage floor,
fresh confirmation after a below-floor drop between
stages, trend logged not gating); watcher criterion
for calib/gate start remains 5x30 s >= 1 GiB (the
validator-start floor, demonstrably met waves385 and
388 — no criterion erosion); GAP-10 A retained; no
parallel tracks during the execution window; swap
recorded before/after each stage. Pin mechanics stand
as decided at F3 (Muse decision under delegation;
Greg's confirmation of the original coordinator-landed
rule remains historically unrecorded).

### Supersession and re-pin sequence (exact)

Freeze F4 supersedes freeze F3 (`7c74837`), pin-fill
`693cfdf` and precalib artefacts `07b5f2a` as the
execution pin (superseded, not erased; artefacts stay
committed and disclosed, never overwritten; numbering
restarts at the new pinned7). The old untracked
`inherit-form2-7c74837` binary is removed, not
allowlisted under F4.

- [ ] New freeze commit F4: this record + wrapper F4
  floors (`PROBE_FLOOR_BYTES = GIB // 4`,
  `ANALYZER_FLOOR_BYTES = GIB // 4`, gate formula
  `max(GIB // 4, 4x calib RSS)`; compile and
  validator-start floors untouched) + wrapper pin line
  reset to `None` (fail-closed) + synthetic-test F4
  floor assertions + checklist-checker F4 assertions.
  No other change.
- [ ] Independent reviewer sign-off on F4 recorded
  before pin-fill (scoped: floor arithmetic vs measured
  RSS and wave388 abort evidence, wrapper diff confined
  to floors + pin reset, protocol consistency).
- [ ] Exact-head CI success on F4 (workflow conclusion
  success at that exact head; no shard claim).
- [ ] Pin-fill sole commit: only the wrapper pin line
  `None` -> F4 full SHA. Descendant diff-whitelist
  unchanged: only the pin line (normalised-equal) and
  stage-artefact additions may differ.
- [ ] Wrapper `--dry-run` rc0 with no refusals (dry-run
  floor is the compile floor, 1.25 GiB); old untracked
  `inherit-form2-7c74837` binary removed.
- [ ] Precalib rerun at the new pin under sustained
  confirmation at 1.25 GiB, artefacts committed; valid
  record required before any held-out invocation.
  Compile RSS re-measured; if it exceeds about 1 GiB,
  stop and re-justify before calib.
- [ ] Calib3-a1 under watcher criterion 5x30 s >= 1 GiB
  (validator-start floor; fresh confirmation after any
  below-floor drop), probe/analyzer floors 256 MiB as
  above, then extrapolated gate-wall check (> 4 h stops
  and re-plans), then gate-topk3 at
  max(256 MiB, 4x calib RSS) with fresh sustained
  confirmation, near-miss topk8 only if the integer
  criteria call for it, then verdict record (attempt
  history including wave320 interruption, F/F2/F3
  supersession and the wave388 rc4 abort with its
  validator held-out-read disclosure; observed
  MemAvailable and swap before/after each stage, floors
  per invocation; five disclosures verbatim plus
  absent-field disclosure; GAP-10 A verdict append
  post-final-stage). Freeze lifts on verdict, pass or
  kill.

No release/tag. Form 2 stays reserved/refused in the
format.

## Wave-390 form-2 verdict record (GAP-10 A append, post-final-stage)

Recorded 2026-12-30T19:40:57Z UTC. Pin 3c5ddeef52433ed2810962282d1321cb58a2b473 (freeze F4, pin-fill f730e9cbdbd93b9ae8c0b43ab202242ead6d29dc, precalib a1 valid at pin, exact-head CI run 52766356299 on 3c5ddeef52433ed2810962282d1321cb58a2b473 conclusion success). uname -m: x86_64.

Attempt history: calib3 consumed no attempt at any prior pin (wave320 interruption verified wave321, attempt not consumed; freezes F/F2/F3 superseded, F3 stopped wave388 as structurally unexecutable: calib3 rc4 pre-invocation abort after ~39 min validator, MemAvailable 486772736 B < 1 GiB at probe check, validator leaf-validated all 105 held-out dumps -- validator read, not a gate reading, no attempt consumed; F4 floors 256 MiB probe/analyzer/gate, compile 1.25 GiB and validator-start 1 GiB unchanged, Muse decision under Greg 2026-12-30 delegation, reviewer R1-R7 incorporated); this execution: calib3 rc=0, gate-topk3 rc=0.

- Stage calib3: 2026-12-30T16:57:40Z to 2026-12-30T17:37:04Z, rc=0, MemAvailable before 1408068 kB / after 461268 kB, SwapFree before 1048572 kB / after 752028 kB, Balloon before 5421424 kB / after 6443824 kB.
- Stage gate-topk3: 2026-12-30T18:58:08Z to 2026-12-30T19:40:57Z, rc=0, MemAvailable before 1368044 kB / after 475976 kB, SwapFree before 1048572 kB / after 765124 kB, Balloon before 5516652 kB / after 6443824 kB.

Extrapolation: calib probe+analyzer wall 11.935862 s x 194617772/9403542 = 247.027 s extrapolated gate wall (<=14400 s, exact rational 290366358667433/1175442750000); calib probe peak RSS 43584 KiB; gate floor max(262144, 4x43584) = 262144 kB, confirmation floor max(1048576, gate floor) = 1048576 kB (validator-start).
Execution note: gate confirmation was withheld for 60 min after calib3 (balloon full), calib artefacts were committed alone at 475b721dfbaee9efee99553a7e3c46a42938eb01 with no gate reading; the watcher then died in a VM restart drain while polling that head CI run 52814729601 (in_progress at gate resume, superseded by verdict commit if still running); gate phase resumed wave396 without re-running calib.

Final stage gate-topk3-a1 header: {"dumps_present": 105, "gate_labelled": true, "split": "heldout", "split_entries": 105, "stride": 1, "threads": 2, "topk": 3, "tracks_to_run": 105}
Counts: {"candidate_skips": 0, "dump_order_violations": 0, "excluded_guard": 0, "header_version_bad": 0, "primary_mismatch": 0, "replay_mismatch": 0, "scored_usable": 704, "tracks_done": 105, "usable_leaves": 704}
Frame aggregate: {"age_hist": [57, 17, 17, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], "best_age_hist": [149, 39, 29, 7, 3, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], "codebook_admitted": 95, "codebook_applicable": 231, "codebook_wins_base": 162, "denom_bits": 220642759, "form0_bits": 220564792, "form0_pct": 0.035336, "incremental_bits": 18308, "incremental_pct": 0.008298, "inherit_applicable": 338, "leaves": 704, "scope": "frame", "union_bits": 220546484}
Track aggregate (reported only, never gates): {"age_hist": [89, 31, 23, 9, 8, 3, 3, 2, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], "best_age_hist": [219, 55, 37, 22, 12, 6, 5, 3, 3, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], "codebook_admitted": 171, "codebook_applicable": 365, "codebook_wins_base": 264, "denom_bits": 220642759, "form0_bits": 220508211, "form0_pct": 0.06098, "incremental_bits": 27690, "incremental_pct": 0.01255, "inherit_applicable": 505, "leaves": 704, "scope": "track", "union_bits": 220480521}
Kind-3 coverage: usable_leaves=704, scored_usable=704; total kind-3 / coverage as emitted in wrapper validator counts in the execution log (unknown if unemitted; no coverage floor claimed).
Integer verdict arithmetic (frame scope): incremental_bits=18308, denom_bits=220642759; incremental_bits*10000=183080000; 3*denom_bits=661928277; 2*denom_bits=441285518. Pass iff incremental_bits*10000 >= 3*denom_bits (>=0.03%); near-miss iff 2*denom_bits <= incremental_bits*10000 < 3*denom_bits (one topk8 rerun, final); below 0.02% is a kill. Verdict: **KILL (<0.02%)**.
Accounting rule actually used: shipped-effective-width warmup accounting + kind-1 cross-store filter (fix+re-register amendment); denominator is scored usable kind-3 base leaf bits, not whole-file bits. A pass authorises only pre-registering the whole-file 20 s trial, not integration; form 2 stays reserved/refused in the format until a whole-file trial passes and integration is separately decided. No release/tag.

### Disclosed, not fixed (verdict record must repeat verbatim)

1. Cross context assumes non-swapped frames: stream-1 leaves
   condition on stream-0 dump coded residuals; shipped cross
   source is the first-decoded stream (stream 1 when swapped).
   Stream-0 knock-on to stream 1 is ignored; stream 1 is
   conditioned on dump coded residuals, stale when
   `replay_mismatch > 0`. No swap inference from dump order is
   used.
2. Entropy scoring is probe-hardcoded `entropy_effort=5`,
   `try_bundled=true`, identical in all arms; the mlp48 submode
   (archival effort ≥ 8) is never tried. Dump effort is recorded
   in meta `dump_effort`.
3. Candidates are deduped, ranked by coefficient distance,
   top-K attempted (guard-skips not exact-scored/backfilled);
   ring entries may be format-illegal (shift/L1) and still
   occupy age/admit. Measured gain is a lower bound within this
   frozen-incumbent leaf accounting only, not a bound on
   whole-file integration gain.
4. Dumps from sparse-wrapped (frame mode 5) frames, if any, are
   inner transformed-domain leaves treated uniformly; mode 5 is
   intercepted as the sparse-PCM wrapper by the decoder, not
   refused at top level.
5. Bundled C4/C5 and Rice paths are reachable in probe scoring;
   only their `INT64_MIN` negation sites are pre-empted by the
   earlier arith/bitplane trials. Validator residual-magnitude
   bounds: disclosed exposure, no bound claimed: the validator does not bound residual magnitude; bundled/Rice `INT64_MIN` negation sites are pre-empted only as stated, and any overflow in probe scoring on the frozen dumps would surface as an invalid attempt (aggregate/schema mismatch), never as a verdict.

Absent-field disclosure: "frozen leaves carry no entropy_mode (pre-99ab50e schema); historical method-3 mode in {0,1,2}, unknown and unused; 384/777 held-out leaves in 33/105 files carry no nlms.signsign_mode (pre-94eae93 schema, sign-sign disabled/order/step 0, absent == 0 proven, never inserted)."


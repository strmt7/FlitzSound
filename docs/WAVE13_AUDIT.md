# Wave 13 audit (2026-12-22)

Coordinator respawn ~01:22 UTC. Five light parallel audits; no
heavy compute launched (3 detached runners live, RAM 239-476 MiB
available of 7.8 GiB, load ~4-6). CI exact-head run 50941106309
for `e58378d` completed **success** (verified 01:38 UTC; it was
in_progress, not green, before that). Remote only `main`, 0 PRs,
0 tags, clean tree at audit start.

## Runners (still unproven until they finish)

1. Cumulative e8 held-out (`wave6-heldout`, pin `2c671d4`,
   pre-h48/pre-C-deeper): 12/33 verified, encoding
   `86_cullah_jane_the_ripper`. No partial extrapolation
   (shortest-first bias). Claim only at 33/33, scoped per WAVE9.
2. e9 paired crops (`wave6-e9e10`, pin `2c671d4`): n=9 uniform
   16384, e9 337,978 B vs e8 341,514 B = -1.0354%, 9/9 wins
   (excludes both 24/96 Kimiko tracks; not yet stratified n=11).
   Prelude 16384 flac8 50,240 B / e8 41,120 B verified, e9
   encoding since 00:59 UTC. Queue FIXED and LAUNCHED wave13:
   flock-guarded `queue-remaining.sh` waits for prelude encode +
   wrapper, then contrapunctus flac8+e8+e9 triple at 16384
   (pin guard, no e10, single worker). Harvest only at paired
   n=11 uniform 16384, pre-h48 crop claim only.
3. AI/neural h64 (`wave7-ai`): final train+validation epoch 4/12
   checkpoint written 01:37 UTC (losses ep0 0.71566 -> ep3
   0.71428, 54,000,703 rows/epoch). No final/int bin yet;
   held-out untouched. Guarded one-shot protocol now built and
   dry-tested: `wave7-ai/scripts/final_heldout_guarded.sh` +
   `HELDOUT_GUARDED.md` (allowlisted raw 33,918 B int model only,
   sha256 recorded/re-verified, EMA quarantined, no EMA
   fallback, validation integer-exact mismatches=0 pre-touch,
   atomic TOUCHED sentinel before int_eval, gate union bits
   <=237,799,409 AND >=110/111 wins vs h48 -0.3203%, population
   invariants, union.py-only recovery). Dry tests: boundary
   pass rc0, bits-fail rc3, wins-fail rc3, malformed rc1, EMA
   arg rejected rc1; no sentinel created. Unguarded
   `final_heldout.sh` must not be run.

## Inheritance probe: ready, compile deferred on RAM

Synthetic logic test PASS (formulas only). Dumps verified:
105 held-out dumps present (194.6 MB; 6 .wav-keyed heldout
entries have no dumps), 387 total. Corrections: probe will
print `split_entries=105` not 111 (only .flac keys matched;
`tracks_done=105` is the gate value); `/usr/bin/time` absent on
VM — capture peak RSS via Python `resource.getrusage` wrapper;
use absolute paths. Compile estimate (unmeasured): single TU
incl. codec.cpp 11,617 lines, ~1-3 min, 0.3-0.8 GB RSS — would
contend now; deferred behind runners per WAVE11 sequencing.
Then mandatory `--max-tracks 3` calibration (first 3:
01_beethoven, 06_schubert, 07_bach_goldberg; 9.40 MB) before
gate run. Gate >=0.03% frame incremental on scored usable
kind-3 leaf bits authorises only the whole-file 20 s trial;
near-miss within 0.01 pp -> `--topk 8` rerun before killing.
WAVE10 bound <=~0.022% on obsolete dumps34 stands; undecided
at e8 frame size.

## D7+D4 / E2: zero anchor drift, staged plan frozen

`b56528d..e58378d` is docs + inherit tools only; all D7D4 design
anchors verified at stated lines. Syntax freeze: D7 leaf form 1,
inheritance form 2 (reserve only, decoder keeps refusing), E2
kind-3 order 33. Trial flags via EncodeOptions+CLI, not global.
Slices: S0 baseline capture, S1 plumbing (~200 LOC), S2 D4
decoder-first (~380), S3 D4 encoder (~220), S4 D7 decoder-first
(~430), S5 D7 encoder (~340), S6 gate runs (15-50 CPU-min
stage1), S7-S9 E2 after D7+D4 verdicts (~780 LOC, gate
40-130 CPU-min), S10 integration per surviving lane. Flag-off
byte-identity vs `e58378d` repeated every slice. D7+D4 total
~1,760 LOC incl. tests/docs/py. Gate: aggregate >-0.02% kills
(12-track aggregate binding, 13 reported; excl-76 reported);
per-track regression = diagnose first (split-flip caveat).
E2 amendments from WAVE11 remain binding. Implementation waits
for a compute slot; no code written wave13.

## F-track screens designed (nothing measured)

Common protocol: select/freeze on validation performer-disjoint
A/B halves (headline = confirmation half), held-out-33 touched
once at exact trial, forced + exact-admitted reported, whole-file
kill >-0.02%, prior-art/FTO check before any build (clean-room
generic methods, no originality claim). F1 Huber/L1 IRLS refit
(encoder-only, zero decoder cost; dumps insufficient — needs
stream samples, validation crops) + F7 shrinkage menu screened
together in one probe when compute frees (minutes, <200 MB);
F3 bitplane traversal only after per-context causality tables
written (strictest gate, format cost). F2/F4/F6/F8 corrections
from WAVE11 stand.

## Pool / component

Pool: closed negative (LOO <=0.009%; N=50-141 charged
negative); carrier only for a passing asset — none has passed.
Component: B12 section-copy Komiku crop -9.159% e8 (full-track
unmeasured, controls byte-identical) is the only contributing
lane; F8 affine extension slice-only, unmeasured; stem-atom
decodable phase ~0% negative; template-VQ exactly 0 on current
residuals; C12 codebook same-performer pool form only.

## Sequencing (one heavy job at a time, behind runners/RAM)

1. Prelude e9 -> contrapunctus triple (queue launched) -> e9
   harvest n=11.
2. h64 ep5-11 -> export raw int bin -> guarded held-out gate.
3. Inheritance compile + calibration + gate run.
4. D7+D4 slices S0-S6, then E2 S7-S9; F7+F1 screen in a light
   slot. Held-out e8 analyze only at 33/33; never change a
   runner binary mid-run.

# Wave 11 audit (2026-12-22)

Coordinator respawn (wave 12) after the wave-11 coordinator was
cancelled in a VM restart (~00:53 UTC) with four track reports
landed uncommitted. Four parallel light audits cross-checked those
reports against `docs/WAVE10_AUDIT.md` and source at `3f59bae`.
No heavy compute launched: three durable runners live, VM RAM
419-887 MiB available of 7.8 GiB, load high post-restart.
Screening numbers are hypotheses/upper bounds, never codec claims.

CI: exact-head run 50935438485 for `3f59bae` was still
in_progress at 01:02 UTC — NOT green. Prior `08ef2c9` run
50929460115 completed success. Remote only `main`, 0 PRs, 0 tags.

## Runners (verified against durable files, ~01:00 UTC)

1. Cumulative e8 held-out (`wave6-heldout`, binary pinned
   `2c671d4`, pre-h48/pre-C-deeper): 12/33 verified, byte sum
   21,863,060, encoding `86_cullah_jane_the_ripper`. The -0.617%
   same-12 partial is shortest-first biased and not verifiable
   from the runner dir — do not extrapolate or quote it.
2. e9 paired crops (`wave6-e9e10`, pin `2c671d4`): n=9 uniform
   16384, e9 337,978 B vs e8 341,514 B = -1.0354%, 9/9 wins,
   e9 wall mean 3,691 s. Correction to wave-11 report: at
   00:54 UTC the runner/summarizer switched to uniform 16384;
   the 32768 Kimiko rows are superseded/unpooled. Prelude
   16384: FLAC-8 50,240 B and e8 41,120 B verified, e9 encoding
   since 00:59 UTC. `57_kimiko...contrapunctus_1` has NO 16384
   rows and the stale queue would run only its e9, yielding
   paired n=10 plus an orphan. Decision: complete its
   flac8+e8+e9 triple at 16384 after prelude for a clean
   stratified n=11 (~1-1.3 h extra; preserves the 24/96 Kimiko
   stratum; exclusion would not be outcome-selective but must
   not be silent). Fix the queue before launching it; single
   flock-guarded worker only. No e10 row exists or is queued.
3. AI track, h64 (`wave7-ai`): validation raw -0.2698% (63/64)
   vs EMA -0.2679% vs h48 train-only -0.2543%; raw correctly
   selected. Final train+validation resumed epoch 4/12 at
   00:54 UTC; no final/int bin, held-out untouched. Gate
   arithmetic verified: integrate iff union bits <= 237,799,409
   (=-0.3303% of 238,587,464 adm bits; judge on bits, not the
   rounded percent) AND >=110/111 wins AND integer-exact
   verified. Guard gap is real: `final_heldout.sh` has no
   model allowlist/sentinel/lock/gate checks and must NOT be run
   as-is; use the wave-11 guarded checklist (allowlisted raw
   model, fixed tag, atomic TOUCHED sentinel with hash before
   int_eval, validation-only integer-exact check pre-touch,
   dry-test gate log-parsing on a dummy log first, union.py-only
   recovery after failure, no EMA fallback eval on gate fail).

Pool track: closed negative (LOO <=0.009%; N=50-141 charged
negative); revisit only as carrier for a passing asset.
Component track: B12 section-copy Komiku crop -9.159% e8
(full-track unmeasured, controls byte-identical); F8 below is
its affine extension, slice-only.

## Inheritance probe: committed labelled-unrun

`tools/inherit_extended_probe.cpp` +
`tools/inherit_extended_analyze.py` +
`tools/inherit_synthetic_logic_test.py` committed as
implement-ready preparation. Audit: header arithmetic, ring/
ages/dedupe, candidate construction mirroring shipped
`run_inherit`, aggregates/assertions all conform to spec;
synthetic logic test PASS (formulas only, does not exercise
the C++). NOT compiled or run on real dumps; first compile +
`--max-tracks 3` calibration mandatory before quoting any
number. Cautions: `gate_labelled` flag is overbroad (trust the
verification checklist, e.g. tracks_done=105, not the flag);
calibration takes first 3 tracks alphabetically so peak RSS
may be unsampled; gate denominator is scored usable kind-3
leaf bits, not whole-file — a pass (>=0.03% frame incremental)
only authorises the whole-file 20 s trial. WAVE10 bound stands:
<=~0.022% frame incremental on obsolete dumps34, undecided at
e8 frame size.

## E2 order-33: sound with 5 amendments frozen before coding

Representation (`order=16` + `hybrid_lags`, syntax order 33
kind-3 only, old decoders fail closed), full geometry
inheritance, `EntropyMeta.order=16`, snapshot-parallel mutually
exclusive E2/D7, and gate harmonization (all-33 binding kill)
all verified against source/FORMAT/pydecoder. Amendments:
(1) fine-mu + lag-aware gain finals only at len >=8192
(incumbent gates there; len 4096-8191 parity claim was false),
separate sparse gain function, done-flag handling specified;
(2) explicit clear/assign list (inherit_coeffs, cached_residuals,
cross/pitch/synth/section/template/x_prefix cleared;
run_inherit assigns hybrid_lags; validate_spec refuses flag
unless kind 3 and order 16 and 16 coeffs; same_spec, dump,
estimate header, measure-cache key gains the flag);
(3) warm-start: strip hybrid only for DDS seed, keep hybrid
warm as exact candidate or declare bias; "regression impossible"
overclaimed outside e6 — bug-stop = diagnose, not auto-kill;
(4) freeze mechanism rule denominators, performer mapping, arm
matrix, sequencing vs D7/D4 integration;
(5) trial-flag propagation to sparse-PCM inner, section-measure
A/B, epoch sub-encodes; forced off in dp_params; section cache
must not alias across flag values. Next: decoder-first, prove
flag-off byte-identity vs `3f59bae`, calibration smoke, then
all-33 gate run (kill if aggregate >-0.02%). No ratio claim
from crops.

## Brainstorm round 5 (F1-F8): hypotheses, corrections applied

Nothing measured; ranking is judgement, not computed EV.
Clean-room implementations of known generic methods where
applicable (Huber/IRLS, PCA basis, PARCOR lattice, ridge) —
no originality claim; prior-art/FTO check required before any
build, especially F5 (ALS PARCOR caveat in EXTREME.md).
Top: F1 entropy-loss (Huber/L1 IRLS) OLS refit, hypothesised
0.02-0.10% whole-file, encoder-only, zero decoder cost;
F3 bitplane traversal-order menu 0.01-0.05% (per-context
causality must be shown, not assumed); F7 shrinkage menu
0.00-0.03% near-zero build cost. Corrections: F2 screen must
fit basis per held-out frame and charge transmission
(8x16x~12b ~1,536 bits/frame can exceed its 0.06% ceiling);
F4 shape features cost ~+320 MACs/coded bit appended at h64
(~5 features, not +64) — replacement form mandatory, wait for
h64; F6 oracle-cluster framing false (encoder-feasible),
rebase on ADAPTATION.md measured ~0.005 pp/knob; F8 affine
section copy slice-only, control admission is a win not a kill.
Screens must use validation/D-series populations; held-out-33
touched once at exact trial (no selection on the gate
population). E6/E7 +0.00162 pp is a regression, not one-third
of the gate. Proposed queue does not match WAVE10 exactly
(adds D5/corpus, drops forensic hunts and D13/D14) — proposal
only. Nothing displaces the WAVE10 queue.

## Sequencing (one heavy job at a time, behind runners/RAM)

1. Prelude e9 finishes -> contrapunctus 16384 triple (queue
   fixed first) -> e9 harvest n=11 uniform 16384, pin 2c671d4,
   pre-h48 crop claim only.
2. h64 ep4-11 -> export raw int bin (expect 33,918 B, record
   sha256, quarantine EMA) -> validation integer-exact check ->
   guarded one-shot held-out vs bits gate above.
3. Inheritance probe compile + calibration, then gate run.
4. D7+D4 exact trial, then E2 implementation per amendments.
5. Held-out e8 analyze only at 33/33; never change binary
   mid-run. No builds while all three runners contend.

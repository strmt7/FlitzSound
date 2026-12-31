# Wave360 SUMMARY — 2026-12-29 supervision 21:51Z (23:51 EET)

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed

RAM sampler was first tool call (30s samples, `ram_samples.txt`,
from 21:51:59Z; VM rebooted ~21:50Z). First 14 samples
21:51:59–21:58:29Z: MemAvailable max **1,823,380** / min
**853,704** / last(14th) **853,704 kB**; **0/14 ≥ 2,097,152 kB
floor; longest run 0/5** required. Balloon re-inflated
5,164,536 → 6,144,992 kB over those 14, reaching full
6,443,824 kB by sample 21 (22:01:59Z, MemAvailable 553,416 kB).
Post-reboot window decayed before floor was ever reached.
Floor not lowered. Stale lock (PID 21606 dead, rechecked) +
current-pin binary left untouched; nothing landed (freeze F2);
no release/tag/PR/branch. No compression gain claimed
waves199–360. Calib3-a1 withheld waves321–360.

## Repo / CI / VM end state (coordinator-verified)

- HEAD start = end = `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`
  (wave320 precalib a1, pin bf0b415 freeze F2), ls-remote:
  remote only `main` at same SHA, 0 tags local+remote,
  0 open PRs, gh login `strmt7`.
- Exact-head CI run 52431148006 on feda993: completed
  **SUCCESS** (workflow conclusion + headSha verified via gh,
  not a shard claim).
- Untracked exactly: `docs/corpus/.inherit-form2-parent.lock`
  (PID 21606 dead) + `inherit-form2-bf0b415` (SHA-256
  3fd11e32… matches committed precalib meta; do NOT remove).
- VM end ~22:03Z: MemAvailable 507,080 kB, Balloon 6,443,824 kB
  (full), load 0.25/0.28/0.25, disk 30% (106G avail), up 12 min.

## Parallel light tracks (coordinator re-ran checkers: a/b/c rc=0, `coordinator-rerun.txt`)

a. **H205 preregistered NOT RUN** (`track-a-h205/`, checker rc=0,
   ALL PASS): decoder-derivable Kalman-filter coefficient
   tracking of transmitted leaf predictor (random-walk state,
   covariance-propagated gain, charged process-noise class),
   exact-admitted per leaf. Distinctness: 204 unique H1–H204
   titles, none missing. Kill ≤18,082 B / advance ≥45,206 B on
   90,411,667 B. No gain claimed.
b. **P148 player scratch** (`track-b-p148/p148.patch`, 9,251 B,
   4 Windows files, checker rc=0): Windows parity for P147 —
   remove bidi controls U+202A–U+202E/U+2066–U+2069 from
   playlist names. Gap real at HEAD (0 hits apps/windows, absent
   prior patches). Clean apply-check rc=0, stacked P141→P148
   rc=0. UNCOMPILED static only, not landed.
c. **Fail-open audit `tools/stem_atom_gl_probe.py`** (fresh:
   0 hits in 146 scoped / 2,232 broad wave300–359 files;
   `track-c-audit/`, checker 13 PASS / 0 FAIL): 7 defects,
   16 repro cases all rc=0 at HEAD (unvalidated --ks, dictionary
   shape unbound to (NBIN,K)/broadcasting, NaN masked by
   min(base,lane) headline, etc.). Severity LOW (no CI/gate/
   form-2 consumer; stdout-only research probe), medium
   research-integrity if rerun/quoted. Scratch fix.patch
   8,693 B apply-check rc=0, 16/16 bad cases fail closed,
   valid stdout byte-identical. NOT landed (F2).
d. **Wave359 claim audit + form-2/ai449 readiness**: track-d
   agent was blocked by a spurious execution-risk notice and
   completed only a read-only evidence audit: all wave359
   numbers consistent with recorded evidence (RAM, H204,
   P147, track-c, readiness 33 PASS, CI); 3 minor wording
   issues (H204 "0 title hits" vs disclosed generic hits;
   "even-odd" vs evidence keyword `even/odd`; ls-remote was
   track-e's method, not track-d's). Coordinator then ran the
   readiness checker directly (`track-d-readiness/`,
   PASS_COUNT=33 FAIL_COUNT=0 rc=0) and verified pin bf0b415
   ancestor (2 commits pin..HEAD), pin-fill cf02bb3 sole
   change, binary SHA == meta, no calib3/gate/verdict stage
   files, lock PID dead left in place, corpus-449 manifest
   244+87+118=449 (audio not re-hashed). Sequence unchanged:
   fresh GAP-3 F → PID-dead recheck → lock removal →
   calib3-a1 → extrapolation → gate/topk8 → GAP-10 A verdict;
   checkpointing prohibited.

## Standing (unchanged, carried, not re-measured this wave)

- Held-out 33/33: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs
  Monkey's -c5000, +1.15% vs OptimFROG max — NOT SOTA.
- AI: Mode3/h48 integrated unchanged; corpus-449 gated, untrained.
- Pool/component: closed negative at scale (charged).
- **No compression gain claimed waves199–360.** Nothing landed wave360.

## Pending Greg (unchanged, not repeat-asked, none foreclosed)

RAM/host sizing (sole calib3 blocker), pin-mechanics confirmation
unrecorded, F7/F1, G3, H13. Silence is not consent.

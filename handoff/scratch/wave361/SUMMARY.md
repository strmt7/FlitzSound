# Wave361 SUMMARY — 2026-12-29 supervision 22:21Z (2026-12-30 00:21 EET)

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed

RAM sampler was literal first tool call: 20 samples 30s apart,
22:22:00–22:31:30Z (`ram_samples.txt`). MemAvailable max 1,884,900 /
min 588,180 / last 588,180 kB; **0/20 ≥ 2,097,152 kB floor; longest
run 0/5** required (GAP-3 F). Balloon re-inflated 5,081,632 →
6,426,248 kB during sampling, full 6,443,824 kB by end check
22:32:04Z (MemAvailable 566,664 kB). Post-reboot window decayed
monotonically (one +5,904 kB uptick sample 12) before floor was ever
reached; parent snapshot 2,090,220 kB was already below floor.
Floor not lowered, gate floor (a) unchanged. Stale lock (PID 21606,
rechecked dead) + current-pin binary left in place untouched;
nothing landed (freeze F2); no release/tag/PR/branch. No compression
gain claimed waves199–361. Calib3-a1 withheld waves321–361.

## Repo / CI / VM end state (coordinator-verified)

- HEAD start = end = `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`
  (wave320 precalib a1, pin bf0b415 freeze F2), ls-remote: remote
  only `main` at same SHA (HEAD + refs/heads/main), 0 tags
  local+remote, 0 open PRs, gh login `strmt7`.
- Exact-head CI run 52431148006 on feda993: completed **SUCCESS**
  (workflow conclusion, headSha verified, 50/50 jobs success — not a
  shard claim). Latest runs all completed, none queued/in-progress/
  stacked.
- Untracked exactly: `docs/corpus/.inherit-form2-parent.lock` (5 B,
  PID 21606 dead — recheck immediately before removal at GAP-3 F)
  and `inherit-form2-bf0b415` binary.
- Disk 30% used, load 0.15 at end check.

## Tracks (scratch-only under wave361/, RAM-light, uncompiled)

- A `track_a_audit.md` (11,138 B): fail-open audit of form-2
  wrapper/validator/checklist at feda993, prior waves353–360 defects
  avoided. 4 NEW findings, scratch patch sketches only, nothing
  applied: (A, medium-low) untracked-shadow guard misses transitive
  imports + ABI-tagged extension suffixes; (B, low) dump header
  `version` accepts `true`/`1.0`; (C, low) checklist checker misses
  key-function replacement via decorator/`__code__` and CONSTANTS
  alias via subscript/argument; (D, very low) `\d` regexes admit
  non-ASCII decimal digits. Simulations on /tmp copies only.
- B `track_b_h206.md` (18,105 B): H206 preregistered NOT RUN —
  online decoder-derivable empirical-copula conditional-CDF
  recalibration of residual from previous residual's PIT rank,
  exact-admitted per leaf; kill ≤18,082 B / advance ≥45,206 B on
  frozen held-out 33 proxy (90,411,667 B). No gain claimed/measured,
  no training/dumps.
- C `track_c_p149.md` (12,110 B): P149 Android "Remove soft hyphens
  (U+00AD) from playlist names", explicit-click only, markdown
  sketch only, disclosed uncompiled/not apply-checked, no hardware
  claim; P150 Windows parity queued post-freeze.

## Next

On sustained ≥2 GiB + fresh GAP-3 F (5×30s ≥2,097,152 kB): recheck
lock PID dead → remove lock per protocol → calib3-a1 →
extrapolation → gate (2 GiB floor) → verdict append (GAP-10 A).
Blocker remains host balloon/RAM only.

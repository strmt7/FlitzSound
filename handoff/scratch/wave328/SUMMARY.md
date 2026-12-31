# Wave328 coordinator summary (2026-12-29 06:21 UTC supervision, run 06:24–06:32Z)

## Headline
calib3 WITHHELD — GAP-3 F not met (0/15 samples ≥ floor). Nothing landed,
no attempt consumed, floor not lowered. No compression gain claimed
waves 199–328. No release/tag.

## Verified state start=end (no discrepancy vs supervisor brief)
HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib a1,
pin bf0b415 freeze F2, parent cf02bb3 pin-fill), main...origin/main,
remote only refs/heads/main same SHA, 0 open PRs, 0 tags, gh strmt7
(gist/read:org/repo/workflow), exact-head CI 52431148006 completed
SUCCESS, 50 jobs, headSha=feda993, no stacked/in-progress runs.
Untracked only inherit-form2-bf0b415 + docs/corpus/.inherit-form2-parent.lock.
Disk 106G avail (30% used). VM rebooted ~06:20Z, up 11 min at end.

## RAM trace (sampler first tool call, ram_samples.txt)
15 samples 06:24:21–06:31:21Z, 30 s apart, END marker appended.
MemAvailable max 1,432,492 kB (68.3% of floor), min 551,064 kB,
0/15 ≥ 2,097,152 kB, longest run 0/5. Balloon 5,522,548 → 6,411,596 kB
(inflating toward ceiling). GAP-3 F fresh confirmation NOT met.
Next: fresh 5×30 s ≥2,097,152 kB → re-verify lock PID 21606 dead, remove
only docs/corpus/.inherit-form2-parent.lock (keep binary) → calib3-a1
exactly per protocol, checkpointing prohibited → extrapolation → gate at
max(2 GiB, S), fresh confirmation only after below-floor drop → GAP-10 A
verdict append post-final-stage, scratch-only patch until then.

## Light tracks (scratch only; coordinator re-ran all 6 checkers
## sequentially rc0, coordinator-rerun.txt)
(a) Wave327 audit: 16 PASS / 4 FAIL-as-worded / 0 material / 2 GAP of 22.
    No wave327/ dir or SUMMARY; only scratch/wave327/{ram.log,ram_sampler.sh}
    (16 samples as claimed, max 1,541,344, 0≥floor, Balloon
    5,378,404→6,373,012; sampler script expected 41+DONE, log truncated)
    + scratch/wave327-h/ (review-only). H138/ai449-449/P116 are wave326
    artefacts carried forward, not wave327 work; underlying states verify.
    Coordinator correction: track-a said canonical supervision.log ends at
    wave324 — that is the stale ~/workspace/flitzsound-work/supervision.log;
    canonical hidden_files log ends at wave326, still no wave327 line
    (gap real, not backfilled).
(b) H139–H142 preregistered NOT RUN, registry H1–H138 built 138/138 rows
    (registry_h1_h138.tsv), duplicates checked. Incumbent pinned both ways:
    Basis A e8 pre-h48 90,411,667 B kill ≤18,082 / advance ≥45,206;
    Basis B current h48 stack whole-file unmeasured — run must name one
    incumbent first. H139 GCD residual factorisation, H140 Re-Pair grammar
    dictionary (charged), H141 polyphase odd-subsequence kernels,
    H142 hashed trailing-tuple context. AI Mode3/h48 unchanged,
    corpus-449 gated untrained, pooled closed negative,
    component/pattern-library extended prereg-only.
(c) P117 Windows remove-empty-playlists +127/-0, 7,133 B, 4 files;
    clean + stacked P1–P116 116/116 apply rc0, 21/21 PASS, UNCOMPILED.
    Players scratch P1–P117 uncompiled, land post-form-2 in order.
(d) tools/corpus_splits.py fail-open (leakage-critical): missing/blank/
    non-NFC performer silently degrades performer-split to filename hash,
    duplicate file overwrites, etc. Scratch patch: 25/25 invalid refused,
    9/9 valid byte-identical incl. 11 real manifests (47,704 B).
    Caveat: freeze doc pins fallback semantics; landing needs decision
    at re-freeze, F2 bars landing now.
(e) ai449 licence-pair gap: licence text vs licence_url never cross-checked.
    Scratch patch stacked 323+324+325+326+328 apply rc0; 8/8 gap cases
    refuse post-patch, 6/6 valid accept, 449/449 frozen pairs pass,
    manifest self-test 1 accept/71 refusals, gate 3/32,
    frozen 449/244/87/118 verified. Untrained; B2-A/I2-A not foreclosed,
    still not in repo.
(f) Form-2 readiness 23 PASS/0 FAIL: pin bf0b415 in wrapper, precalib a1
    5 artefacts valid, lock PID 21606 dead (left in place), binary
    1,171,816 B SHA-256 3fd11e32… = meta, no calib3 stage files (attempt
    not consumed), GAP-3 F/gate-floor/GAP-10 A absent from repo
    (operator-enforced), checkpointing prohibited. RAM gate NOT MET
    reported separately.

## Standing / blockers
Held-out 33/33 carried: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs
Monkey's, +1.15% vs OptimFROG max, NOT SOTA. Blockers: RAM/host (sole
calib3 blocker), pin-mechanics confirmation unrecorded, F7/F1, G3, H13.
Pending Greg items not repeat-asked, not foreclosed; silence ≠ consent.

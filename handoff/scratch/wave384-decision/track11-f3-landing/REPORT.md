# Track 11 — F3 landing (wave384, 2026-12-30)

## 1. Pre-landing verification
- HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616, main only local+remote,
  remote HEAD/main same SHA, 0 tags, 0 open PRs, gh strmt7.
- Untracked only: inherit-form2-bf0b415 + docs/corpus/.inherit-form2-parent.lock (both kept).

## 2. Scoped diff inspection (coordinator, before landing)
Patch: 5 files, +328/-20, apply --check OK.
- docs/INHERIT_FORM2_CHECKLIST_W193.md +34 (status note)
- docs/INHERIT_FORM2_PROTOCOL.md +226 (F3 amendment section)
- tools/inherit_form2_checklist_check.py +11/-4 (R1)
- tools/inherit_form2_wrapper.py +41/-16 (9 floor sites, constants, pin reset None, docstrings)
- tools/inherit_form2_wrapper_test.py +16 (F3 assertions)
Verdict: floors-only + pin reset + floor-asserting test/checker + protocol/checklist
record. Hypothesis/gate/population/disclosures/attempt accounting explicitly
unchanged in protocol text; no code change to gate arithmetic, population,
constants other than pinned_commit reset. R1-R6 present in protocol section
(checklist checker/doc R1; 9 sites incl dry-run R2; honest provenance R3;
mid-stage OOM + MemAvailable/swap before/after R4; validator unmeasured R5;
compile n=1 proc_poll:10 missed-peak R6). No deviation found; proceeding.
Note: protocol text contains typo "new pinned7" (missing space) — cosmetic,
inherited from draft, not a scope deviation; left as reviewed.

## 3. Landing
(pending)
F3 landed: commit 7c74837ae71e644d7fe65a2014314488194a76a7 on main only,
canonical author/committer, pushed feda993..7c74837, remote only main
same SHA, untracked binary+lock kept. Local: wrapper synthetic test
PASS 94 checks; checklist checker 25/25, 4 blockers (pin unfilled,
F3 RAM environment, precalib, sign-off record). Zero `2 * GIB` in wrapper.
Exact-head CI run 52724717958 on 7c74837 queued 2026-12-30T09:49:43Z.

## 4. Exact-head CI
Run 52724717958, headSha 7c74837ae71e644d7fe65a2014314488194a76a7 (exact),
queued 09:49:43Z, completed success 10:22:47Z, jobs 50/50 success,
0 failed, 0 other. Exact-head workflow conclusion: SUCCESS.

## 5. RAM idle-window sampler (GAP-3 F at F3 compile floor 1,310,720 KiB)
Sampler 2026-12-30T10:22:58-10:32:58Z, 21 samples at 30 s, idle window:
MemAvailable 199,132-235,852 kB (max 235,852), 0/21 at/above 1,310,720 kB,
best consecutive 0, criterion NOT met. Balloon full 6,443,824 kB throughout;
SwapFree ~629,600-653,836 kB. Pin-fill NOT executed (would freeze landing);
no dry-run/precalib/calib stage run; stale lock and old binary untouched.
Supervision to execute pin-fill (pin=7c74837ae71e644d7fe65a2014314488194a76a7,
sole commit, pin line only) on a qualifying GAP-3 F window at F3 floors,
then dry-run, remove old inherit-form2-bf0b415 binary, precalib rerun
(stop/re-justify if compile RSS >~1 GiB), calib3-a1, gate, verdict.
Fallback pre-decided: sustained 1.25 GiB unreachable 48 h after pin-fill
-> compile floor 1.1 GiB by same amendment pattern.

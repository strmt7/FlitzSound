# Wave403 summary — player T2 + false-green interleave, all exact-head CI SUCCESS 50/50

Serial on main only, each push gated on exact-head CI workflow
conclusion success 50/50 (jobs API) before the next. No release/tag.

## 1. Player T2 P11–P34 — landed aa9270b..2942648 + fix 283cf3a, CI SUCCESS 50/50
24 commits, one per patch, one push, on T1 head 5fc81d5 (its CI
success verified first). Canonical paths from wave402 rehearsal
apply.json, sha256 recorded in each commit body, apply-check rc0
each. **Regenerated P28** (wave401 patch, sha256 f3dad114…)
replaces original wave234 P28, as instructed.
First T2 CI 52903414481 on 2942648 **failed**: 49/50 success,
app-android only — `MainActivity.kt:241 Unresolved reference
'arrayOfNotNull'` (P11). Fix-forward `283cf3a` (listOfNotNull()
.toTypedArray(), pushed patch commits unchanged); exact-head CI
52907068451 **success 50/50** incl. app-android/app-windows.
Compile-verified only, no hardware claim. Log: land-t2.log,
ci-t2.log, ci-t2fix.log.

## 2. False-green batch 1 — landed 74a5bb9, CI SUCCESS 50/50
wave338 0001 + wave344 pydecoder manifest validation, one commit
(order mandatory, wave344 alone fails). Interleaved after T2 CI
conclusion, never inside tranche push. Track verification
(track-falsegreen/REPORT.md): full conformance 30/30 rc0
(17 valid/13 invalid), repro matrix 23/23, baseline 0/0 false-green
confirmed patched to rc1. Exact-head CI 52910397284 success 50/50.

## 3. False-green batch 2 — landed 96e4b6d, CI SUCCESS 50/50
wave346 check_16kb_alignment + wave354 inherit_form2_checklist_check,
one commit, patched-file sha256s match track record. Residuals
wave348 F6, wave361/378/349-G5 remain open. Exact-head CI
52914039308 success 50/50.

## Benchmark pin/second-decoder — scratch only (track-benchmark-pin/)
Validator re-run 0 errors, 121 blockers (manifest 23 + pins 98),
frozen:false, --require-frozen refuses. Drafts validated:
second_decoder_confirm.py fail-closed runner (self-test PASS,
dry-validate refuses rc2 with 24 pin-null reasons only — manifest
side confirmation-ready, pinning sole blocker), tool-pins draft,
D-2ND-1 decision draft (adds ffmpeg/ffprobe confirmation-only pin;
fetch_corpus does not discharge confirmation; B3 on critical path),
8-step sequence in REPORT.md. No run dispatched, no ratios, nothing
downloaded, no TAK/ALS. Nothing discharges a blocker yet.

## Final state
Head 96e4b6d = origin/main = live remote, remote only main,
0 PRs/tags/releases, tree clean except pre-existing untracked
inherit-form2-3c5ddee. No compression gain claimed.

## Next
Wave404: player T3 P35–P48 (14 commits, largest Windows jump, lands
alone) gated exact-head CI; benchmark pin-freeze steps 1–3
(record D-2ND-1, artefact choices, pin FLAC 1.5.0 in CI) and
tool-queue §2 ai449 checker batch ready to interleave in CI gaps,
never inside a tranche push. No release/tag without Greg.

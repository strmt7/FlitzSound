# Wave 60 audit (2026-12-23)

Coordinator wave60, docs/spec only: held-out e8
runner undisturbed (22/33 verified throughout;
RAM tight). No builds/encodes/training, no
compression gain claimed. Three parallel read-only
child audits (AI §9.37; F7 §2.23; form-2 + stale
sweep), cross-checked by coordinator against
code/docs before landing (ai449_canonical surface,
fsync_dir directory open, probe 4-key unstable
sort, nlms2 legal_stage gating, ROADMAP/PLAN
stale lines spot-verified). Coined pins flagged
[COINED].

CI: prior head e889a70 run 51259253448 exact-head
conclusion observed via gh before this push (see
commit message); in_progress is not green and no
shard result was treated as green. This head's CI
is whatever its own exact-head run concludes.

## AI corpus-449 (§9.38)

§9.37 corrections: ai449_canonical exposes more
than canonical_bytes/check_closed (verified claim
is no parser function); three-leaves citation is
§9.31.4 not §9.32; §9.36.2 already stated H =
splits held-out stems; "exactly five" scopes to
absent coined tools; sealed-log never-renamed
supersedes §9.8; §9.9 vectors are hash-only,
parser vectors owed; directory-open ban gains
fsync-dir exception (literal ban failed shipped
write-once commit). Identity completion (same-
bytes hash+parse, type-strict deep-equal, dump
inputs/outputs closure, invocations/access-chain
hash-before-parse, sentinel failure classes),
parser placement in guard script + full canonical
acceptance + splits strictness, trace completion
(stat family, gate-artifact-only equality), sealed-
log seq/G0/G2/G8/G9 classes, snapshot/rename
completion (partial renames, G3 dump names
[COINED], rename grammar) pinned.

## F7/F1 (§2.24) + form-2

Calibration excerpt not uniformly 20s (79/4/1/3
of 87); excerpt grammar, derivation for 3
unspecified, header slot, totals-vs-replaced
sequencing OWED — header cannot freeze on
unreadable excerpt. Sanitisation rationale
corrected (inactive nlms2 0/0 legal). rss_scope
not new; results cost keys gain it [COINED].
full87 sums keyed. Pre-gate sequencing [COINED],
ratification + recording location OWED, effort
e8 not reopened. Null b/d mapping restored to
§2.11.6; completed-dump sha256/dump_file restored.
Repetition identity rescoped to scoring reps in
single results object. FORMAT owed sites extended.
Owner §2.7b/d/e/h still open; item-9 closed
(wave-42), not reopened.
Form-2: wave-59 21-field/warmup/swap verified;
G5 attempt naming, row-order/duplicate rejection
(seg_len tiebreak unimplemented, top_tracks tie
alphabetical), strict-JSON holes, stdout literals
enumerated, swap adoption completed (store key +
recipient + exactly-one-first header), warmup
residuals, histogram ties pinned. Owner
fix-vs-freeze + scope still OPEN.

## Stale sweep

No live doc claimed e889a70 green or a held-out
count other than 22/33; pool/component/AI status
correct. Wave-58 pointers in README/BENCHMARKS/
EXTREME/PLAN/ROADMAP corrected to wave 59
(22/33 unchanged). Historical wave audits and
dated protocol sections left unchanged.

## Tracks by name

AI/neural: h48 -0.3203% exact held-out leaf bits
111/111, whole-file unmeasured; h64 gate FAILED,
mlp48 kept; corpus-449 untrained, blocked B1-B3.
Pooled/library: closed negative to N=141,
reaffirmed. Component/pattern: negative,
bar-template/B12 exceptions unchanged, B12
full-track unmeasured. Held-out e8 cumulative:
22/33 verified, runner active, not a complete
standing; not SOTA (behind OptimFROG max/
Sac --high on prior complete runs). Players:
streaming both platforms compile-verified in CI
only, no hardware verification, WASAPI exclusive
not implemented. GPU: encoder-search optional,
CPU exact verify, Lavapipe CI correctness only,
no speed claims.

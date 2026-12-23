# Wave 62 audit (2026-12-23)

Coordinator wave62, docs/spec only: held-out e8
runner undisturbed (22/33 verified throughout;
RAM tight). No builds/encodes/training, no
compression gain claimed. Three parallel read-only
child audits (AI §9.39; F7 §2.25; form-2 + stale
sweep), cross-checked by coordinator against
code/docs before landing (corpus_splits.py:18
strip, Komiku 670320/44100=15.2s, FORMAT.md:561,
wav.cpp whole-file read_wav, probe prepare_frame
contributors/extent, wave56 inline correction).
Coined pins flagged [COINED].

CI: prior head b887fa5 run 51269725360 exact-head
conclusion observed via gh before this push (see
commit message); in_progress is not green and no
shard result was treated as green. This head's CI
is whatever its own exact-head run concludes.

## AI corpus-449 (§9.40)

Retractions: "12 non-ASCII performers" -> 12
tracks / 9 unique strings, strip cite :18;
hash_verify/sentinel_create deep-equal normal-mode
only; "no smoke" scoped to parser/trace (writer
hash vectors excepted). Corrections/completions:
role/fit combinations (§9.34 as amended, G7 splits
supersession), corpus-manifest enumeration source
+ synthetic home, full sentinel_create verification,
hash_verify position/retry, access-partial grammar,
parser vectors + writer round-trip, splits strip
codepoints/size basis, trace libc+syscall forms /
open flags / CLOEXEC / /proc / fork / mmap family /
dev-ino disjointness / TOCTOU disclosure, failure
precedence + running ID|null + result-partial scope,
snapshot valid-timestamp/symlink/alias widening,
writer partial-rename owed. Blockers restated:
B1, B2+§9.18.3(a), B3, env-null smoke, I2 flags,
threads. AI unchanged: h48 -0.3203% exact held-out
leaf bits 111/111, whole-file unmeasured; h64 gate
FAILED, mlp48 kept; corpus-449 untrained, B1-B3
blocked. Parser/trace specified, not measured.

## F7/F1 (§2.26)

Retractions: PLAN/ROADMAP staleness clause (false
at b887fa5), totals-vs-replaced "resolves/
completed", excerpt "headers" (read_wav whole-file,
sample_rate>0 assert), content-identity scope.
Corrections: supersession list completed;
frozen-33 kind cannot express 15.2s track, kind/
length OWED, gate preflight pinned; frozen-header
null invalid; manifest stem + excerpt_path root;
replaced[] selection-walk only, length asserts all
87, screen blocked by any manifest_mismatch;
dump-assert sources + excerpt_sha256 definition;
full87 sums completed; FORMAT.md:561 owed.
Derivation 3+33 still OWED; screen cannot run;
owner §2.7b/d/e/h open; lengths unmeasured.

## Form-2 + stale sweep

Retraction: wave-61 "closes G3" -- G3 enumerated,
not closed. Reconstruction contributors are all
dump leaves, x extent over all leaves, preliminary
len(primary)>=1024, replay_mismatch survivors
only, age-null per-leaf rows only, hist+warmup<
order must abort, G2 bounds required for validator
replication. G1/G2/G6 + G3 residuals owed; owner
fix-vs-freeze + scope OPEN; probe never compiled/
run; execution gated recorded held-out 33/33.

Stale sweep: held-out pointers wave-61 -> wave-62
audit (22/33 unchanged, runner active); PLAN/
ROADMAP/EXTREME extended through wave62 / §9.40 /
§2.26 / WAVE62_AUDIT; wave-56 inline correction
named in PLAN/ROADMAP; corpus-449 untrained named
in live queue; EXTREME historical rows 8/9 tagged
SUPERSEDED. No live doc claimed another held-out
count or b887fa5 CI green.

## Named tracks

- AI/neural: above; corpus-449 freeze §9.40,
  untrained, B1-B3 blocked.
- POOL/library: closed negative to N=141;
  carrier / same-album-full-track revisit only.
- Component/pattern: negative; bar-template +
  B12 exceptions, B12 full-track unmeasured.
- Form-2: above; G3 enumerated not closed,
  G1/G2/G6 owed.
- F7/F1: above; §2.26, screen cannot run.

# Wave 61 audit (2026-12-23)

Coordinator wave61, docs/spec only: held-out e8
runner undisturbed (22/33 verified throughout;
RAM tight). No builds/encodes/training, no
compression gain claimed. Three parallel read-only
child audits (AI §9.38; F7 §2.24; form-2 + stale
sweep), cross-checked by coordinator against
code/docs before landing (fsync_dir O_RDONLY at
ai449_gate.hpp:257, FORMAT.md:740 mode-2 second-
stream site, manifest excerpt-field absence in
real-v1/extra/extra2/extra3/extra4, stale PLAN/
ROADMAP pointers spot-verified). Coined pins
flagged [COINED].

CI: prior head bf6effe run 51264102042 exact-head
conclusion observed via gh before this push (see
commit message); in_progress is not green and no
shard result was treated as green. This head's CI
is whatever its own exact-head run concludes.

## AI corpus-449 (§9.39)

§9.38 corrections: fsync exception must match
shipped O_RDONLY open (no O_DIRECTORY in code);
writer parent/partial-candidate stats allowed;
canonical is no *insignificant* whitespace with
§9.22.1 escapes; identity gains path rule, spec-35
vocabulary, §9.34 combinations; G3 companions
exactly dump-<split>.bin.leaves.csv. Completions:
dump-manifest exact input/output sets (§9.31.4),
access-chain sentinel_create termination +
invocations shape, three canonical + two splits
parsers with decoded-value surrogate/control rule
(corpus_splits ensure_ascii escapes), trace
verdicts for §9.38.4 syscalls + symlink/fd
provenance, failure ordering (running -> O_EXCL
log -> fsync), killed sentinel ID|null, G8
margin failure completed not killed, G9 substages,
snapshot partial grammar/lstat-only/hardlink
refusal. AI track unchanged: h48 -0.3203% exact
held-out leaf bits 111/111, whole-file unmeasured;
h64 gate FAILED, mlp48 kept; corpus-449 untrained,
B1-B3 blocked. Parser/trace specified, not
measured; no smoke has run.

## F7/F1 (§2.25)

Excerpt-identity/totals thread completed:
validation-87 manifested excerpts exactly
<manifest>-excerpts/<stem>.wav + 79/4/1 suffixes,
3 unspecified (real-v1/extra/extra2, no excerpt
field in those manifests); frozen-33 all
extra3/extra4 with no manifested excerpt —
derivation OWED for 3+33, pattern must not be
extrapolated. Header excerpt_path/kind slots
[COINED], sequencing resolves totals-vs-replaced
(pre-freeze unreadable unreachable), length
asserts fail-closed unmeasured, FORMAT.md:740
added to owed correction sites, full87 sums /
repetition-halt / sidecar scope pinned. Screen
still cannot run; owner §2.7b/d/e/h open; saving/
dump/DP/excerpt lengths unmeasured.

## Form-2 + stale sweep

Wave-60 corrections: integral-float rejection
scoped to int-typed fields (genuine %.6f/0.0 pct
values integral); histogram tie precise
(codebook_wins_base iff codebook < base, form0-tie
below base wins); top_tracks alphabetical only
under validator row-order check [COINED]; age
null iff bits null. G3 usable scope enumerated
as coded (preliminary/guard/hole/primary-replay
stages) + validator coverage partition [COINED];
G1/G2/G6 still owed, owner fix-vs-freeze + scope
OPEN, probe never compiled/run, execution gated
recorded held-out 33/33.

Stale sweep: held-out pointers wave-59 -> wave-61
audit (22/33 unchanged, runner active); PLAN/
ROADMAP/EXTREME lists extended through wave61 /
§9.39 / §2.25 / WAVE61_AUDIT (they had lagged at
wave58/§9.36/§2.22). No live doc claimed another
held-out count or bf6effe CI green.

## Named tracks

- AI/neural: above; corpus-449 freeze §9.39,
  untrained, B1-B3 blocked.
- POOL/library: closed negative to N=141;
  carrier / same-album-full-track revisit only.
- Component/pattern: negative; bar-template +
  B12 exceptions, B12 full-track unmeasured.
- Form-2: above; G3 closed, G1/G2/G6 owed.
- F7/F1: above; §2.25, screen cannot run.

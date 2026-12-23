# Wave 58 audit (2026-12-23)

Coordinator wave58, docs/spec only: held-out e8
runner undisturbed (22/33 verified throughout;
RAM tight). No builds/encodes/training, no
compression gain claimed. Three parallel read-only
child audits (AI §9.35; F7 §2.21; form-2 + stale
sweep), cross-checked by coordinator against
code/docs before landing (AI leaves-identity/
absent-tool/partial-rename text, F7 calibration
tie-break/§3-§4 staleness, form-2 finish()/sorted
citations, stale pointers spot-verified). Coined
pins flagged [COINED]; one child-proposed leaves
filename was not grounded and was dropped in
favour of the §9.34 table path.

CI: prior head eaa46fe run 51247897029 observed
via gh 2026-12-23 status=completed
conclusion=success (exact-head) before this push.
This head's CI is whatever its own exact-head run
concludes; in_progress is not green.

## AI corpus-449 (§9.36)

§9.35 corrections: leaves identity was sentinel
sealed_leaves_sha256 (rows-only, header excluded)
paired with file bytes -- no such file; identity
is now the dump-manifest inputs leaves entry,
sealed hash verified separately. Citation §9.31.8
did not exist (§9.29.8); absent tools also include
parent/comparator; guard/intermediates was already
§9.29.1 tree; env pinned only conditional on
smoke. Identity completion (bundle/model field
mapping, path/role/fit equality, H stem set, sort
tiebreak, manifest read), per-INV R/V enumeration
(G3 no sentinel, bundle G6-cand331 only, must-open
exit-0 only, lstat, no listing/mkdir), executor
completion (hashed snapshot incl. dotfiles, reason
precedence, spawn/signal, per-INV killed stage,
sealed_log_partial, writer-destructor partials vs
operator renames incl. crash-resume). AI unchanged:
h48 -0.3203% exact held-out leaf bits 111/111,
whole-file unmeasured; h64 FAILED, mlp48 kept;
corpus-449 untrained; B1-B3/I2/threads blocked.

## F7/F1 (§2.22)

§3 Arms/Sequencing and §4 blocker lists were stale
vs §2.21 item 7; superseded explicitly. Calibration
rule string regains tie-break; replaced order/
preflight scope/manifest field set/amended-header
path pinned. Pre-gate: failed pre-gate never
unblocks by having run; owed mechanics extended.
Diagnostics entry-existence scoped to non-halt;
sort tuples/orders pinned; full87 sums = A+B.
Halt counting before_saving-only, completed dump
defined, per-stage header rule, asserts.failures
content pinned. rss_scope declared pre-execution,
never relabelled. Cascade sanitisation mechanism
pinned (signsig check any kind). Layout freeze
NOT discharged; screen cannot run; owner b/d/e/h
unchanged; saving unmeasured.

## Form-2 + stale sweep

Citation corrections (finish() :56-70, sorted
:527-542, warmup :7382). Warmup equality is
code-grounded, not coined; abort-default/disclose
choice must be recorded pre-compile, scoped to
scored usable leaves; dump warmup also sets
cross/entropy offsets. Bias formula is exact
charge component only (denominator dilution and
arm-switching separate) -- wave-57 unqualified
"exactly" superseded. Swap inference scope pinned
(channels==2, contiguous two-block intervals,
provenance incl. sparse-lane path, recipient
change in owner scope); kind-1 predicate
predictor_kind>=2. G4 types/order/strata keys and
stdout/per-leaf enumeration; G5 pointer names
binary-producing attempt. Owner fix-vs-freeze +
scope still OPEN; blanks/gate unchanged; execution
gated 33/33. Stale sweep: no false numbers (22/33,
corpus 449 correct); wave-55/57 pointers updated
to wave-58 across README/BENCHMARKS/EXTREME/PLAN/
ROADMAP/NEURAL/POOL/LIBRARY_MODEL, incl. ROADMAP/
PLAN/NEURAL §9.34-era pointers child audit found.

## Tracks by name

AI: above, blocked B1-B3, no training. Pool:
closed negative to N=141, reaffirmed wave58.
Component: negative, bar-template/B12 exceptions
unchanged, B12 full-track unmeasured. Held-out
e8 cumulative: 22/33 verified, runner active,
not a complete standing; not SOTA (behind
OptimFROG max/Sac --high on prior complete runs).

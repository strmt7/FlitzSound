# Track 6 (wave349) — ai449/core checker residual hunt, new angle (scratch only)

Repo read-only at `feda993` (main), freeze F2, nothing landed. No training,
dumps, encode, calib, or real-data claim. All probes synthetic in `/tmp`;
re-runnable via `check_track6.py` beside this file (stdlib, 30 repros/counts,
rc 0 observed). Distinct from wave348 track6 F1–F6 (performer confusable
fold, gate denominator/CE vacuity, top-level/licence values, audio/manifest
inconsistencies, row/canonical vacuity, 16 KiB expected-set): this wave took
directory-component folding, output-line injection, OK-line input binding,
C++-header parser fidelity, the form-2 checklist checker's AST scan, and
flag/path-spelling parsing.

## Frozen-449 binding check (verified, no bypass)

`ai449_manifest_check.py --expect-449 docs/corpus/*-manifest.json` (11
manifests) re-run read-only: rc 0, `tracks=449 train=244 validation=87
heldout=118`, `splits_sha256=a7b500f7…39335a1`,
`manifests_sha256=635c2a4e…943bb3` — counts and both pinned hashes match.
Bypass attempts all fail closed: `./`-prefixed spellings of the same 11
paths refuse (the freeze §2 formula hashes the path string, so the frozen
hash binds the canonical spelling); audio `--expect-tracks 4_49` and
`--expect-tracks ٤٤٩` (Arabic-Indic digits — Python `int()` accepts both)
parse as 449 and hit the frozen-manifests-hash refusal (rc 1), so exotic
int spellings cannot dodge the 449 gate; duplicate `--expect-tracks`
refuses (rc 2). No frozen-corpus bypass found; every finding below is
subset/mapping/dry-run/API scope only.

## Findings

### G1 (low, mapping/subset): audio fold-collision check ignores directory components

`ai449_audio_verify` fold-checks (NFKC + confusables + casefold) manifest
names, mapping targets, and on-disk files as whole paths, but never the
directory components against each other or against files — despite the
docstring promising refusal of "case-insensitive or Unicode-normalisation
collisions between names". Accepted in probes (2-track synthetic root):

- mapping `a.flac→A/x.flac`, `b.flac→a/y.flac` (dirs `A`/`a` merge on
  case-insensitive filesystems);
- mapping `a.flac→b`, `b.flac→B/c.flac` (file `b` vs dir `B` cannot
  coexist on Windows at all);
- mapping into NFC `café/` vs NFD `café/` dirs.

Content is still hash-bound, so this is a layout-ambiguity/portability
gap in exactly the class the tool claims to refuse, not a content bypass.
Frozen impact: none (flat root, no mapping, no directories). Related
minor: mapping target extension is unchecked — `a.flac→evil.sh` verifies
if bytes match; a downstream extension-trusting reader would misclassify.
Fix direction: fold-check every path component (dirs included) pairwise,
and optionally require target extension == manifest extension.

### G2 (low, log parsing): audio OK/FAIL lines print unsanitised names

Problem details and the OK line's `root=%s` are printed raw. An extra
on-disk file named `x\nai449_audio_verify: OK tracks=449 bytes=1` makes
the FAIL report (stderr, rc still 1) contain a literal fake OK line; a
root directory named `r\nai449_audio_verify: OK tracks=449` verifying a
1-track tree prints a real OK line with an embedded fake `tracks=449`
line. Exit codes are correct throughout, so this bites only a caller
that greps merged output for `OK tracks=449` instead of checking rc +
the full line. Manifest/gate/row OK lines print only counts/hashes and
are not affected. Fix direction: `%r`-quote root and problem details
(or refuse control chars in on-disk names, as manifest names already do).

### G3 (low, dry-run): gate OK line binds no input identity

`ai449_gate_check` prints aggregate results plus `result_sha256` over the
result dict only — no leaves/arm file hashes, unlike row check
(`rows_sha256`/`bundle_sha256`/`header_sha256`) and manifest/audio
(`manifests_sha256`). Probe: two different leaves files (different track
stems, same numbers) produce byte-identical result dicts and digests, so
an OK line cannot be tied to the inputs that produced it after the fact.
Also accepted: `--arm-a` and `--arm-b` naming the same path (margin 0) —
harmless arithmetic, but a caller typo (candidate passed twice) prints a
clean OK rather than a refusal. Fix direction: print SHA-256 of the three
input files in the OK line; optionally refuse identical arm paths.

### G4 (low, dry-run): row logit-header parser accepts uncompilable C++

`ai449_row_check.load_logit_table` tokenises with Python `int()` after
replacing commas with spaces, so a synthetic shape-valid table is
accepted with underscore digits (`49_149`), no commas at all
(space-separated), or Arabic-Indic digits — none of which compile as a
C++ initializer, so the checker can validate rows against a table the
compiler never sees in that form. `#include "other_table.hpp"` is also
accepted unresolved: an included competing `kLogitQ12`/macro is invisible
to the single-mention count. Mitigations already present: shape checks
and `header_sha256` in the OK line (wave348 F5 covers shaped-but-different
tables); the shipped header is unaffected. Fix direction: canonical-token
regex (`-?(0|[1-9][0-9]*)`, comma-separated) and refuse `#include` or
resolve it.

### G5 (low, core checker): checklist AST scan misses alias/mutation spellings

`tools/inherit_form2_checklist_check.py` claims to refuse rebinding/
mutation of wrapper critical globals, but its alias scan covers only
`CONSTANTS` in Assign/AnnAssign/NamedExpr/For positions and its mutator
scan only name-rooted chains. Synthetic wrappers (in `/tmp`, checker
`ROOT` monkeypatched) accepted with no raise:

- `STAGES = []; s = STAGES; s.append(1)` (alias scan is CONSTANTS-only,
  other mutable critical globals unprotected);
- `def f(c=CONSTANTS): c.update(...)` and the lambda-default form
  (defaults not scanned);
- `CONSTANTS.get('calib3').append(1)` (mutator root is a Call, not a Name);
- `[CONSTANTS][0].update(...)` (root is a List).

Control `c = CONSTANTS` refuses as intended. Severity bounded: any such
spelling is a visible wrapper diff, the checklist is explicitly only the
mechanical half beside a human sign-off blocker, and the wrapper is
frozen under F2 — this is a checker-guarantee gap, not a live gate hole.
Fix direction: extend alias detection to all mutable critical globals and
to defaults/Call/List roots, or state the scan's limits in the docstring.

### G6 (low): flag/path-spelling parsing inconsistencies

- `ai449_manifest_check` accepts duplicate `--allow-subset` (rc 0);
  audio/gate/row all refuse duplicate singleton flags. Its usage error
  exits rc 1 (`sys.exit("usage…")`), where siblings use rc 2 — a caller
  distinguishing usage from refusal by rc alone misclassifies it.
- Subset `manifests_sha256` depends on path spelling (`m.json` vs
  `./m.json` over identical bytes give different OK-line hashes, by the
  freeze §2 formula). Cross-tool binding therefore silently requires
  byte-identical path spellings; the frozen check fails closed on any
  other spelling (verified above), so this is fragility, not a bypass.

### Note (code inspection, not probed): row checker memory at frozen scale

`ai449_row_check` reads the whole row file into memory (`_MAX_BYTES=None`,
chunk list + joined bytes + per-row tuple list held simultaneously) and
gradient-checks every row in Python. Against its own comment that frozen
row files are 3.8–5.2 GB (~47–65M rows), a real file needs well over
10 GB RAM — the dry-run checker cannot actually check a frozen-size row
file on this VM class. Streaming parse + sampled/batched gradient check
would be needed before first real use; no correctness claim affected.

## Held-up areas (probed this wave)

- Frozen-449 counts/hashes and the 449 audio gate under exotic int
  spellings and path respellings (above).
- Duplicate JSON key via `\u0074racks` escape refused by the manifest
  strict loader; gate `_int` refuses unicode-digit integers.
- Checklist direct-alias control refuses (G5 is spelling coverage, not
  absence of the check).

## Recommendation (for coordinator, not landed)

Nothing here touches the frozen 449 or the form-2 gate; no scratch patch
— all items are low severity and the tree is under freeze F2. If these
checkers are promoted post-freeze, cheapest first: G2 `%r`-quoting, G3
input hashes in the gate OK line, G1 component-wise fold check, G6
duplicate-flag/rc alignment; G4/G5 are parser-fidelity hardening. Fix
directions are in each finding.

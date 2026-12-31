# Wave378 Track A audit — form-2 wrapper/validator fail-open continuation (scratch only)

Repo `~/workspace/flitzsound-work/FlitzSound`, HEAD verified
`feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`, freeze F2 in force.
Nothing landed/committed/pushed, no repo file modified (status before/after:
only pre-existing untracked `docs/corpus/.inherit-form2-parent.lock` +
`inherit-form2-bf0b415`, left untouched), no compile/training/calib3/gate run.
**No compression gain claimed; no gate reading taken.**

Targets: `tools/inherit_form2_wrapper.py`, `tools/inherit_form2_checklist_check.py`,
`docs/INHERIT_FORM2_PROTOCOL.md` (stability/redaction clauses).

## Prior audits checked (non-duplication)

Wave377 report + `check.py` read in full; its F1–F6 (lock unlink identity,
stderr hardlink truncation, non-key helper rebinding, wall0/peak1,
precalib per-leaf symlink window, hardlinked dumps) are not repeated.
Headings of wave333–377 audit reports scanned; wave339/340 dry-run
blindness, wave350 precalib-stage, wave351 cross-stage/derive_attempt,
wave354 checklist deletion/values, wave361 transitive-shadow/header-version/
decorator-`__code__`/Unicode-digit findings are not repeated. Greps for
`after last invocation` re-verification, `getattr`/`builtins` checklist
bypasses, and `1e999`/inf wall handling in prior wave reports found none
of the findings below.

Checker: `check.py` / `check.out` in this directory (imports a scratch copy
of the wrapper; synthetic trees under `work/`; rc 0). T1 uses synthetic
deps with `_validation_bases`/`_valid_precalib_record` stubbed in the
scratch module copy only; all other parent logic is the real code.

## Findings

### F1 (LOW-MEDIUM, verified synthetic): splits/dump-set hashes are never re-verified after the last invocation, contrary to the protocol stability clause — inputs mutated during the run still yield a valid attempt

Protocol `docs/INHERIT_FORM2_PROTOCOL.md:536` ("splits/dump-set hashes
re-verified after last invocation") and `:582-585` ("Stability: splits
SHA, dump-set SHA, dumpdir exact population re-verified immediately
before every stage and after last invocation; mismatch before =
pre-invocation abort, after = invalid"). The parent validates once,
before invocation (`validator_fn` call, `tools/inherit_form2_wrapper.py`
~:2565), and its post-invocation stability re-verify (~:2783-2793) checks
only binary SHA, HEAD, and tree porcelain — splits/dumpdir are outside
the repo, so porcelain cannot see them, and `validator_fn` is never
called again. `_precalib_inner` has the same shape (manifest/dump-set
bound pre-invocation ~:3700, post checks binary/HEAD/tree only
~:3880-3886).

Verified in scratch (T1, synthetic calib3 with mock measure): baseline
`rc=0 validator_calls=1 splits_now='ORIGINAL' attempt_valid=True`;
mutated run, where the mock probe rewrites the splits file mid-run and
leaves it mutated: `rc=0 validator_calls=1
splits_now='MUTATED-DURING-PROBE' attempt_valid=True`. So an input set
that no longer matches the recorded `splits_sha256`/`dump_set_sha256`
at attempt end is recorded as a valid, first-valid-binds attempt.
Prerequisite is a local write to splits/dumpdir during the (potentially
long) probe window — another process, a sync tool, or operator error;
no repo write needed. A mutate-and-restore inside the window would
evade even the protocol's after-check, but the plain
mutate-and-leave case is exactly what the clause exists to catch, and
it is unimplemented. Patch sketch (post-freeze only): after the
analyzer, re-run the population/hash verification (splits SHA +
dump-set SHA + exact population; precalib: manifest + staged dump-set)
and add a reason / finish(3) on mismatch, per protocol.

### F2 (LOW, verified synthetic): checklist checker exec/mutator ban is name-shaped — `builtins.exec`, `getattr(...)(...)` mutation, and key-function assignment all pass 25/25 while changing runtime semantics

`tools/inherit_form2_checklist_check.py` bans bare-name
`exec/eval/globals/vars/setattr/delattr` calls (~:163-168), mutator
methods rooted at a critical global (~:169-185), module-level stores of
critical globals (~:218-224), and duplicate `def`s of key functions
(~:225-232). It does not cover: attribute-form exec, `getattr`-fetched
mutators, or assignment-rebinding of a key function (module-store
counting applies only to `_CRITICAL_GLOBALS`; key functions are only
def-counted). Verified in scratch trees (T2, baseline control 25/25
rc 0), each mutation appended to a wrapper copy, checker still
`25/25 checks pass` rc 0, with runtime effect confirmed by importing
the mutated copy:

- `import builtins` + `builtins.exec('GIB = 1')` → runtime `GIB=1`
  (every `2 * GIB` floor trivial).
- `getattr(CONSTANTS, 'update')({'dump_count': 1})` → runtime
  `CONSTANTS['dump_count']=1` while the checker compares the untouched
  literal (105) against the amendment.
- `validity_checklist = lambda *a, **k: (True, [], [])` → key function
  replaced by assignment (distinct from wave377 F3 non-key helpers and
  wave361 decorator/`__code__` on listed names).

Prerequisite is landing such code in the wrapper; severity low, same
false-green CI surface as wave354/361/377. Patch sketch: ban
`getattr`/`builtins` attribute exec/eval forms and any call whose func
is a `getattr` result, and extend module-store counting to
`_KEY_FUNCTIONS` (exactly one store, the `def` itself), or invert to an
allowlist of permitted module-level stores/defs/calls.

### F3 (LOW, verified unit-level): non-finite `wall_s` via exponent overflow (`1e999` → inf) passes `_check_invocation` and the precalib meta check; `serialize_meta` then emits invalid JSON

`strict_loads` (`tools/inherit_form2_wrapper.py:434-439`) rejects the
`NaN`/`Infinity` literals via `parse_constant`, but JSON `1e999`
overflows to float `inf` without touching `parse_constant`.
`_is_num` (:1337) accepts any float and `_check_invocation` (:1587)
only rejects `float(wall_s) < 0`, so `inf` (and NaN, if constructed)
passes. Held-out meta readback is protected by the six-decimal text
regex in `check_meta` (control T3: `wall_s: 1e999` text rejected), but
precalib meta is parsed with bare `strict_loads` and checked by
`_check_precalib_meta` with no raw-text wall check (~:3551-3555), and
`serialize_meta` (:1669-1683) validates via `check_meta(meta)` without
text, then formats the placeholder as `f"{inf:.6f}"` = `inf`.
Verified (T3): `strict_loads_1e999 inf`, `check_invocation_accepts
True`, `precalib_meta_wall_inf_accepted True`, serialized meta contains
`"wall_s": inf,` and no longer re-parses (`Abort strict JSON:
Expecting value`). Consequences: a corrupted/crafted precalib meta
with infinite wall satisfies `_valid_precalib_record`'s meta binding
(wall is not consumed downstream for precalib, so impact is schema
integrity, not the gate floor — distinct from wave377 F4 wall=0), and
a non-finite wall reaching `serialize_meta` writes an unparseable
completion-marker meta, silently voiding an otherwise valid attempt
instead of failing at validation. Patch sketch: in `_check_invocation`
require `math.isfinite(float(wall_s))` (and consider an upper bound);
apply the same raw-text/six-decimal or finiteness check to precalib
meta.

### F4 (VERY LOW, verified acceptance): meta argv redaction check misses embedded absolute paths outside its root list, quoted/`file://` forms, `~/`, and Windows paths

`_check_invocation` (`tools/inherit_form2_wrapper.py:1578`) rejects an
argv element only if it starts with `/` or matches
`(^|[\s:=])/(home|tmp|usr|var)/`. Verified (T4): bare `/home/greg/x`,
`/root/x`, `/mnt/data/x` and `--out=/home/greg/x` REJECT (controls),
but `--out=/root/x`, `--out=/mnt/data/x`, `--out=/opt/x`,
`"/home/greg/x"`, `file:///home/greg/x`, `(/home/greg/x)`,
`a,/home/greg/x`, `~/x`, and `C:\Users\greg\x` all ACCEPT. Protocol
requires "No absolute/personal path in committed meta"
(`docs/INHERIT_FORM2_PROTOCOL.md` wave-47 clarification). Mitigation:
prior-artefact reuse binds argv exactly to the pinned redacted forms,
and the provisional meta in `validity_checklist` is parent-constructed,
so this is a schema-validator gap rather than a live leak path in the
current flow — hence very low. Patch sketch: reject any argv element
containing `/(home|root|tmp|usr|var|etc|opt|mnt|media|srv|Volumes)/`
anywhere, a leading `~/`, or a drive-letter pattern, or invert to an
allowlist of argv shapes (exact binding already exists for priors).

## Coverage / non-findings

Also inspected, no new defect claimed: `parse_memavailable_kib`
(Unicode-digit `isdigit()`/`int()` — malformed values abort or raise,
fail-closed; duplicate-line first-wins needs a spoofed `/proc`),
`check_constants_complete` `str()` coercion of hex fields (int with 40
digits passes the shape check but downstream slicing/equality fails
closed), `check_label` accepting `.`/`a//b` (labels are exact-compared
to constants), `serialize_meta` placeholder collision via a crafted
`compiler_version` (emitted meta then fails readback — fail-closed),
`measure_child` checkpoint substring denylist (spec-internal; probe
argv is pinned by the parent), `_descendant_rss_kib` PID-reuse
inflation (sampled-peak direction is fail-closed for floors),
`reporting_audit` unknown-stage verdict (caller passes pinned stages;
wrong-arm still overrides), per-leaf track-name shape (self-consistent
fabrication is the disclosed `_prior_factory` tamper gap), and
`dry_run` scope (wave339/340, not repeated). Wave377 F1–F6 stand as
documented there.

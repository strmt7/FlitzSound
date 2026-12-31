# Wave361 track A — independent fail-open audit: form-2 wrapper/validator

Scratch-only, RAM-light text-only. Repo `~/workspace/flitzsound-work/FlitzSound`
read-only, HEAD `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616` (freeze F2),
status before/after only pre-existing untracked
`docs/corpus/.inherit-form2-parent.lock` + `inherit-form2-bf0b415`.
No compile, no large files, nothing landed/applied. Simulations ran on
copies in `/tmp/w361a/` only. **No compression gain claimed.**

Targets read in full: `tools/inherit_form2_wrapper.py` (3,959 lines:
shadow guard, NLMS replay, validator core, population/hashing, output
schemas, streaming validation, validity/cross-stage, parent/measure/lock,
`validate_all`/`_prior_factory`/`head_fn`, precalib, dry-run/main),
`tools/inherit_form2_checklist_check.py` (347),
`tools/inherit_form2_precalib_stage.py` (241). Not deep-audited:
`inherit_form2_wrapper_test.py`, probe/analyzer C++/Python emitters.

## Prior audit defects avoided (waves 353–360)

Read `wave353..wave360/SUMMARY.md` + each audit track file:

- wave353 `tools/component_decomp_probe.py` — 16 fail-open repros.
- wave354 `tools/inherit_form2_checklist_check.py` — 3 groups/6 repros:
  F1 critical-global/key-function **deletion** passes (`>1` not `!=1`),
  F2 critical-global **values** unchecked (`GIB=1`, `COMPILE_FLAGS="-O0"`),
  F3 `pinned_commit` non-None-anything + splits/dumpdir labels unchecked.
  Residuals noted there: well-formed wrong pin, unpinned
  META_FIELDS/ENV_ORDER/etc. values, substring checks comment-satisfiable.
- wave355 `tools/ai449_manifest_check.py` — 5 classes/12 repros.
- wave356 `tools/pool_container.py` — 11 repros.
- wave357 `tools/sparse_rank_probe.cpp` — 15 repros.
- wave358 `tools/ai_eval_fast.cpp` — 12 repros.
- wave359 `tools/ai_convert_adapters.py` — 8 defects/13 repros.
- wave360 `tools/stem_atom_gl_probe.py` — 7 defects/16 repros.
- Also avoided as already-audited per wave354's wave333–353 list:
  wave350 `inherit_form2_precalib_stage.py`, wave351 wrapper
  `cross_stage_consistency`+`derive_attempt`.

None of the findings below restates those; grep of wave353–360 audit
files found no mention of shadow-transitive/ABI suffixes, header
`version` bool/float, checklist decorators/`__code__`, or Unicode digits.

## Finding A (NEW, severity MEDIUM-LOW): untracked-shadow guard misses transitive imports and ABI-tagged extension suffixes

`tools/inherit_form2_wrapper.py:51-63` refuses only 13 direct-import
names (`hashlib, json, os, re, resource, signal, stat, subprocess,
tempfile, time, collections, datetime, copy`), each only as
`<name>.py`, `<name>/__init__.py`, or `<name>.so`, before the imports at
`:69-72`. Its stated purpose (`:43-50`): an untracked `tools/<name>.py`
would shadow stdlib via `sys.path[0]` before any clean-tree check, while
`wrapper_sha256` still records the wrapper alone.

Two holes, both verified on a scratch copy:

1. **Transitive imports are unguarded.** Importing the direct deps pulls
   in non-preloaded stdlib modules (`selectors`, `enum`, `contextlib`,
   `shutil`, `random`, `locale`, `bisect`, `weakref`, `copyreg`,
   `fnmatch`, `_json`, …), each shadowable from `tools/`. Simulation:
   copy wrapper to `/tmp/w361a/tools/`, plant `tools/selectors.py` whose
   body writes a marker then raises; run the copy with a bogus arg.
   Observed for each of `selectors, enum, contextlib, shutil, random,
   locale, bisect, weakref, copyreg, fnmatch, _json`: marker written,
   rc=1 `shadow executed` — i.e. planted code runs **at wrapper import**,
   before `head_fn`'s untracked-file check could ever refuse it, and a
   delegating shim could monkeypatch `os`/`json`/`subprocess` in-process
   to falsify later checks. Controls: `collections.py` correctly refused
   by the guard; `threading/codecs/functools/operator/io/abc/warnings`
   are preloaded in this interpreter and `errno/math/zlib` are builtin,
   so those specific shadows did **not** run (not claimed).
2. **ABI-tagged extension modules are unguarded.** The guard checks only
   `<name>.so`, but `importlib.machinery.EXTENSION_SUFFIXES` on this
   Python is `['.cpython-312-x86_64-linux-gnu.so', '.abi3.so', '.so']`.
   Simulation (empty placeholder files, `FileFinder.find_spec` only —
   nothing compiled or loaded): `tools/json.cpython-312-x86_64-linux-gnu.so`,
   `hashlib.…so`, and `subprocess.…so` each resolve as
   `ExtensionFileLoader` specs from the tools dir, ahead of stdlib,
   while the guard's candidate list (`json.py`, `json/__init__.py`,
   `json.so`) would not flag them. Same for `<name>.abi3.so`.

Severity medium-low: prerequisite is planting an untracked file in
`tools/` (local write access), but refusing exactly that before
execution is the guard's explicit contract, and execution precedes the
clean-tree defence. Provenance/false-green impact, not a ratio impact.

Scratch patch sketch (not applied): prefer removing the hazard —
re-exec / invoke the wrapper (incl. `--measure` child) with
`python3 -I` (isolated mode: script dir not prepended to `sys.path`,
`PYTHON*` env ignored) so `tools/` shadows are unreachable; keep the
guard as defence-in-depth but expand it to the transitive-import closure
for the pinned Python and to all extension suffixes
(`.so`, `.abi3.so`, `.cpython-3*.so` spellings), plus namespace-package
directories. Add a regression test planting `selectors.py` and an
ABI-suffixed placeholder beside a scratch wrapper copy.

## Finding B (NEW, severity LOW): dump header `version` accepts `true` and `1.0`

`tools/inherit_form2_wrapper.py:588-592`:

```python
def validate_header(h):
    _exact(h, HEADER_FIELDS, "header")
    if h["type"] != "header" or h["format"] != "flitzsound-residual-dump" \
            or h["version"] != 1: raise Abort("header identity")
    _ints(h, HEADER_FIELDS[3:8], "header")
```

`HEADER_FIELDS[3:8]` starts at `sample_rate`, so `version` (index 2)
never gets the `is_int` type check every other numeric header field
gets; `True == 1` and `1.0 == 1` in Python. Verified by importing a
scratch copy and calling `validate_header` on an otherwise-valid
header: `version=True` ACCEPTED, `version=1.0` ACCEPTED, `version=1`
accepted, `version="1"` correctly Abort. Contrast `check_meta`
(`:1606`) which explicitly requires `is_int(obj["schema"])` —
the header path is the inconsistent one. Mitigation: held-out/precalib
dumps are hash-pinned, so this cannot change the frozen population; it
is a schema-strictness fail-open in `read_dump_text` /
`stream_validate_dump` / `read_header_only` for any non-pinned dump.

Scratch patch sketch: `or not is_int(h["version"]) or h["version"] != 1`
(or extend `_ints` to `HEADER_FIELDS[2:8]`); add bool/float version
cases to the wrapper test.

## Finding C (NEW, severity LOW): checklist checker misses key-function replacement via decorator / `__code__`, and CONSTANTS alias via subscript-of-container / function argument

Distinct from wave354 F1 (deletion) and its residuals. In
`tools/inherit_form2_checklist_check.py`, key functions are only counted
by top-level `def` (`:223-231`), critical-global mutation is only
detected when the AST root name is the critical global itself
(`:158-182`), and alias creation is only detected for the expression
forms enumerated in `_is_alias_expr` (`:92-121`) in assignment position
(`:187-199`). Verified in scratch trees (protocol + checker + mutated
wrapper copy; valid baseline rc=0, 25/25):

- `decorator`: inserting `@lambda f: (lambda incr, denom: 'pass')`
  immediately before `def integer_verdict(...)` → checker rc=0,
  `25/25 checks pass`. The gate verdict function is replaced while its
  definition count and every substring check stay clean.
- `code_assign`: appending
  `integer_verdict.__code__ = (lambda incr, denom: "pass").__code__`
  at module level → rc=0, 25/25 (attribute store rooted at a key
  function, not a critical global, is unscanned).
- `alias_subscript`: `_c = (CONSTANTS,)[0]` then `_c["dump_count"] = 1`
  → rc=0, 25/25 (`Subscript` of a tuple literal has no root name).
- `alias_arg`: `def _mut(c): c["dump_count"] = 1` + `_mut(CONSTANTS)`
  → rc=0, 25/25 (passing CONSTANTS as a call argument is not an
  assignment alias; mutation root inside `_mut` is parameter `c`).

Severity low, same class as wave354: CI checklist false-green surface,
prerequisite is landing such code in the wrapper (other CI tests may
catch the `integer_verdict` examples; the checklist's own contract —
"a transcription error in either place fails loudly" — is what fails).
The alias examples mutate a field other runtime checks would later
reject; the mechanism equally permits mutating e.g. `splits_sha256` /
`dump_set_sha256` to match substituted inputs, which is the wave200
alias concern the checker was built to close.

Scratch patch sketch: refuse any decorator on a key function; refuse
attribute/subscript stores rooted at any key function (not only
critical globals); treat `Subscript`/`Call` expressions containing an
alias sub-expression as alias expressions; refuse passing `CONSTANTS`
(or a nested mutable of it) as a call argument except an explicit
allowlist of pinned call sites. Regression cases: the four mutations
above must exit 3, valid tree stays 25/25 rc=0.

## Finding D (NEW, severity VERY LOW): `\d` regexes admit non-ASCII decimal digits in canonical-form fields

Python `re` `\d` matches Unicode decimal digits and `int()`/`float()`
parse them, so mixed ASCII/non-ASCII forms pass checks meant to pin
canonical decimal text. Verified: `proc_poll:1٠` (Arabic-Indic zero)
fullmatches `proc_poll:[1-9]\d*` at wrapper `:1593`, `:2173`, `:2331`
and `int(...) == 10` in `measure_child`; strata key `4٠٩٦`
fullmatches `0|[1-9]\d*` at `:1548-1549` and equals 4096. Honest
mitigations: a non-canonical `peak_rss_method` must still string-match
constants/prior meta to bind, and `_rows_agg_reasons` compares strata
keys against ASCII `str(...)` keys, so validity rejects the strata
case; `created_utc` is additionally protected because `strptime`
rejects non-ASCII digits (verified). Residual impact is canonical-form
strictness of `check_meta`/`check_analyzer_text`/`check_constants_complete`
as standalone validators. Patch sketch: replace `\d` with `[0-9]` in
the proc_poll, strata-key, created_utc, wall_s, attempt/artefact
patterns.

## Coverage / non-findings

Also checked and found fail-closed as far as text inspection shows:
strict JSON duplicate-key/non-finite rejection, exact leaf/nlms schema
and order, bool-vs-int in leaf/meta/probe-stdout/per-leaf/analyzer
fields (header `version` excepted, Finding B), splits probe-extraction
equivalence incl. performer-escape partition, dumpdir
symlink/non-regular/hidden rejection with size/inode re-check across
hashing, meta argv/env/exact-invocation binding in prior/precalib
records, stage lock O_EXCL, binary SHA provenance/reuse rules,
`head_fn` untracked/ignored/index-flag/FIFO/tracked-blob binding
(subject to Finding A executing before it), precalib non-vacuity.
No other new defect claimed; in particular no compression gain, no
gate reading, calib3-a1 state untouched.

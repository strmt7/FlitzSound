# Wave350 Track6 — CI test-harness dispatch/coverage checker residual

Scratch only, nothing landed, repo unmodified (only pre-existing untracked
`docs/corpus/.inherit-form2-parent.lock` + `inherit-form2-bf0b415`).
HEAD feda993. Synthetic repros only; no test binary built/run.

## Angle choice (distinctness)

Wave345–349 deep targets: `train_correction_table.py` (345),
`check_16kb_alignment.py` (346), `pydecoder.py --check-conformance` (347),
`benchmark.py` (348 t4), ai449/core checkers (348/349 t6, G1–G6),
`d7d4_gate_check.py` (349 t4). This track instead audits the CI
shard-coverage "checker" surface: `.github/workflows/ci.yml` matrices +
`tests/test_codec.cpp` `main()` dispatch (2546–2600) + `quick()` env gate
(line 37) + `tests/fuzz_decode.cpp` argument parsing (332–339). None of
these was a deep target in waves 345–349.

## Headline

**Severity: LOW–MEDIUM (false-green CI coverage, latent).** Today's three
matrices are exactly correct (positive control below), so no coverage is
currently lost. But nothing enforces that invariant: a single-character
typo in a shard's `groups:` string, beside other valid groups, silently
drops that group from that job while CI stays green — precisely the
failure mode the ci.yml comments claim cannot happen ("union … exactly
once", ci.yml:24, 221). Same shape in the fuzz-smoke count and the
quick-mode env gate.

## Findings (all reproduced synthetically, checker 24/24 rc0)

- **F1 (medium-low) Unknown group name beside a valid one is silently
  dropped, rc 0.** Dispatch sets `wanted` only on exact `strcmp` match
  and fails (`return 2`) only when `ran == 0`. So
  `flitzsound_tests hardening crafted wavv` runs 2 groups, prints
  "all N checks passed (2 groups)", rc 0 — `wav` coverage lost, shard
  green. Empty-string and case-typo (`HASHES`) args likewise ignored.
  Control: all-unknown args do fail closed (rc 2) — the residual is the
  partial-typo case, which is exactly what a matrix edit produces.
- **F2 (low) Duplicate group arg silently deduplicated.** Group loop
  runs each registry entry at most once; `hashes hashes hashes` rc 0,
  one run, no complaint. Masks exactly-once drift across/within shards.
- **F3 (low) Whole group + its own sub-shard both run, rc 0**
  (`round_trips round_trips:1` double-runs part 1). Benign for
  correctness, but shows dispatch validates nothing about the arg set.
- **F4 (low) `FLITZSOUND_TEST_QUICK` is a presence test, value unchecked**
  (test_codec.cpp:37 `getenv(...) != nullptr`). `=0`, `=false`, `=`
  (empty), `=no` all enable quick mode — i.e. an operator/CI edit
  intending to *disable* quick silently shrinks fixtures (efforts
  {0,3} vs {0,3,6}, smaller shapes, some checks skipped) while output
  still says "all checks passed" with no quick/full marker in the
  summary line. Current ci.yml sets it only to `"1"` (sanitizers +
  windows, 2 sites) and core-linux leaves it unset, so no current
  miscoverage; the trap is for the next editor.
- **F5 (low) Fuzz-smoke iteration count unvalidated.**
  `std::atoi(argv[1])` / `atoi(argv[3])` (fuzz_decode.cpp:332,339):
  `0`, `-5`, `abc`, `` → ≤0 iterations in both campaigns, then prints
  "fuzz smoke: 0 iterations (seed …), no crash" and returns 0.
  `2x00` → 2 iterations. CI invokes `flitzsound_fuzz_smoke 2000`
  (core-linux) / `200` (sanitizers, windows) and never asserts the
  printed count, so a mangled count in a future ci.yml edit is a
  green no-op. Seed arg `strtoul` likewise unchecked (garbage → seed 0,
  different campaign, still green) — cosmetic.
- **F6 (low) Shard-union invariant is comment-only.** No `run:` step in
  ci.yml verifies matrix union vs the registry, duplicates, or unknown
  names. Combined with F1/F2, coverage can only be lost silently.
- **F0 (cosmetic, evidence of drift) ci.yml comments say "all 26
  groups"** (lines 24, 221); registry actually has **27** whole groups
  (+10 sub-shards). The comment count already drifted from reality
  once, undetected — same class as F6.

## Positive control (current state is correct)

Parsed from source by the checker, not assumed:
- Registry: 27 whole groups + 10 sub-shards (`round_trips:1-6`,
  `epoch:1-4`), no duplicates.
- core-linux: 35 group tokens; union (sub-shards standing in for
  `round_trips`/`epoch`) = all 27 whole groups, sub-shard set exact,
  no duplicates, no unknowns.
- core-linux-sanitizers and core-windows: 27 tokens each = whole
  registry exactly once, no duplicates/unknowns.
So exact-head CI green at feda993 does represent full group coverage
in all three jobs today. Sub-shard partition bodies
(`test_round_trips` parts 1–6, `test_epoch_trial` parts 1–4) were
read: part guards cover each block exactly once by construction
(`part==0 || part==k`); not machine-verified here beyond reading.

## Frozen bindings / no-bypass

`tests/test_codec.cpp`, `tests/fuzz_decode.cpp`, `.github/workflows/ci.yml`
do not appear in `tools/inherit_form2_wrapper.py`,
`tools/inherit_form2_checklist_check.py`, or
`docs/INHERIT_FORM2_PROTOCOL.md` (grep: no hits), so this angle neither
touches nor bypasses form-2/ai449 frozen bindings. No gate reading, no
attempt consumed. Landing anything here still waits for post-freeze
sequencing like other scratch patches.

## Scratch patch (optional, not landed)

`track6_ci_harness.patch` (67 lines, `git apply --check -p1` OK against
clean HEAD; patched TUs pass `g++ -std=c++20 -fsyntax-only`, not built
or run):
1. `main()`: reject unknown or duplicate group args with rc 2 + message
   (closes F1/F2; F3 whole+subshard left allowed deliberately).
2. `quick()`: require value exactly `"1"` (closes F4; ci.yml already
   sets `"1"`).
3. Fuzz `main()`: reject non-positive iteration counts, rc 2 (F5).
4. ci.yml comments 26 → 27 (F0).
Not in patch (recommendation): a tiny CI step asserting matrix union =
registry (closes F6 structurally) — e.g. reuse this track's parser as
`tools/check_ci_shards.py` on the core shard; and print quick/full in
the test summary line. Valid-path behaviour unchanged by construction
(current matrices/env/counts all pass the new checks), but that is
argued from the positive control, not from a built run.

## Checker

`check_track6.py` — parses registry + ci.yml matrices from the repo,
simulates dispatch/quick/atoi semantics with source-shape anchors,
asserts F0–F6 repros + positive controls. **24 passed, 0 failed, rc 0.**

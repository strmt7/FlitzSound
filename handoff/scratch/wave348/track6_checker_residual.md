# Track 6 (wave348) — ai449/core checker residual hunt (scratch only)

Repo read-only at `feda993` (main). No landing/release/tag, no training, no
calib, no real-data claim. All probes synthetic in `/tmp/track6w348/`
(probe.py, probe2.py); nothing in the repo was modified.

## Coverage

Inspected in full:

- `tools/ai449_manifest_check.py` (629 lines)
- `tools/ai449_audio_verify.py` (928 lines)
- `tools/ai449_row_check.py` (552 lines)
- `tools/ai449_gate_check.py` (454 lines)
- `tools/ai449_canonical.py` (262 lines)
- `tools/check_16kb_alignment.py` (46 lines, core/Android checker)
- `tools/corpus_splits.py` (35 lines; known-unsafe, superseded by the
  manifest checker — not re-reported)
- `docs/AI_CORPUS449_FREEZE.md` §9.3/§9.4 excerpts (leaves_v2 schema,
  `planes=max_plane+1`, per-track denominator = split-manifest track count)
- `tools/d7d4_gate_check.py`: header/schema skim only (not full audit)

Baseline: all five ai449 `--self-test` runs pass (manifest 1 accept/45
refusals; audio 2/30; row 2/23; gate 3/23; canonical 5 vectors + R8 matrix).

Probe method: imported the checkers and fed synthetic temp manifests/CSVs/
row files/headers under `/tmp` only, checking accept vs refuse for inputs
outside each self-test matrix.

## Findings

Severity is bounded by each tool's stated scope: manifest findings bite
only in `--allow-subset`/future-corpus use (the frozen 449 is pinned by
counts + both SHA-256 values under `--expect-449`); gate/row findings bite
only if a caller treats the dry-run OK as more than arithmetic/format
evidence (both print input hashes / `join=none` for caller binding).

### F1 (medium, subset/new-corpus): performer confusable fold is incomplete — split straddle reproduced

`ai449_manifest_check._CONFUSABLES` covers Cyrillic/Greek look-alikes and a
few Latin letters, but other visual homoglyphs fold to themselves, so one
performer under two spellings hashes to two splits and is accepted:

- `"John Smith"` vs `"Jօhn Smith"` (U+0585 Armenian օ): accepted,
  counts train=1, heldout=1.
- `"Anna"` vs `"Ꭺnna"` (U+13AA Cherokee Ꭺ): accepted, train=1, heldout=1.
- `"Anna"` vs `"ɑnna"` (U+0251): accepted, train=1, validation=1.

Related vacuity: punctuation-only performer `"!!!"` with artist `"???"` is
accepted — both fold to `""`, so the performer/artist agreement check
passes vacuously and the split is hashed from punctuation.

Frozen-corpus impact: none today (non-ASCII performer chars in the frozen
manifests are only é, ü, Cyrillic Л/а/р/с, ’, and Hangul; `--expect-449`
hash-pins the bytes). Risk is a future corpus round or subset preflight
relying on the fold for performer-disjointness. Fix direction: refuse
performers whose fold is empty, and either extend the confusable table
(Armenian/Cherokee/IPA/small-cap look-alikes) or refuse mixed-script
performer names outside an allowlist of scripts present in the corpus.

### F2 (medium, dry-run): gate checker track denominator and CE cap can miscount / go vacuous

`ai449_gate_check.py` validated arithmetic correctly in probes, but:

- Per-track denominator counts only tracks present in `leaves_v2.csv`.
  Freeze §9.4 pins the denominator to the split-manifest track count
  (zero-non-empty-leaf track counts as a U=0 tie). The checker takes no
  manifest/track-count input, so an absent track silently shrinks
  `tracks`/`ties` (probe: single <256 leaf → `tracks=1, ties=1`, arm CSVs
  header-only accepted). Wins/losses are unaffected; ties/denominator are.
- Track stems are barely validated (only `""`, `.`, `..`, `"\\/`
  refused): `"t1"` and `"t1 "` (trailing space) in one file are counted as
  2 tracks. A stem is a file stem, so trailing-space/control-char stems
  should refuse like the manifest checker's bare-name rule.
- `planes` and `stream` are unbounded: probe `planes=1000000000,
  stream=99` accepted, making the ideal-mode cap
  `15e6 * planes * n` vacuous (arm values ~1e15 accepted). Freeze implies
  `planes <= 63` (`max_plane > 62` throws). Note the margin itself cannot
  be inflated this way (`U` takes `min(current, …)`); only the unit-error
  cap is defeated.
- `leaf_id` encoding `(ti+1)*1000000 + ordinal` (§9.2) is not checked;
  arbitrary positive unique ids pass.
- `_read_regular` is weaker than its siblings: `lstat` then plain
  `open(path, "rb")`, size-only comparison — no `O_NOFOLLOW`, no `fstat`
  inode/ctime binding, no size cap. A same-size swap (or symlink swap)
  between `lstat` and `open` is not detected (code inspection; race not
  reproduced live), and an arbitrarily large CSV is read whole into memory.

### F3 (low, subset): manifest top-level values and licence semantics unvalidated

Closed key sets are enforced, but values are not: a manifest with
`splits={"train":999,"heldout":"all"}`, `corpus=123`, `fetched=null`,
`note=["x"]` is accepted — the same downstream-reader smuggle class the
unknown-key refusal (wave203) targeted, one level down. Likewise
`licence="proprietary-all-rights-reserved"`, `title=""`,
`source_url="heldout"` pass, and `licence_url` accepts userinfo/backslash
host spoofs (`https://creativecommons.org@evil.invalid\@x`). Metadata
truth is explicitly B2's job and `--expect-449` pins the frozen bytes, so
this matters only if subset OK is read as licence evidence.

### F4 (low): audio verifier inconsistencies vs manifest checker

- Manifest `file=".flac"` is accepted by `ai449_audio_verify` (and
  verified against a `.flac` file under root) but refused by
  `ai449_manifest_check` (empty stem / leading dot). `_check_relpath`
  also allows leading-space components (`dir/ a.flac`).
- Root symlink refusal is bypassed in form by `root=<link>/../root`
  (accepted, verifies the real tree). Symlinked ancestors are explicitly
  allowed by design in the code comment, and the inventory re-check
  bounds the race, so this is a guarantee-wording gap, not a content
  bypass: the OK line can name a root reached through a symlink.

### F5 (low, dry-run/API): row + canonical vacuity a caller must bind

- `ai449_row_check --logit-header` accepts a shaped-but-different table:
  a 0.9×-scaled `kLogitQ12` (table[32767]=38328 vs real 42587, monotone/
  antisymmetric/shape bounds intact) loads fine. Mitigation exists
  (`header_sha256` printed) but nothing pins it to the shipped header.
- A 1-row file with no `--bundle-rows` prints OK (`join=none` labelled).
  No expected row/leaf count input exists, so population completeness is
  entirely the caller's binding.
- `ai449_canonical.canonical_bytes((1,2)) == canonical_bytes([1,2])`:
  tuple/list hash collision (API-only; strict JSON parsing never yields
  tuples).
- `validate_checkpoint_meta(..., gate_export=True)` accepts
  `checkpoint={}`, `invocation={}`, `rows=[]`, `epoch_completed=0`.
  Deep ID/INV validation is documented as not done here; flagged so the
  validator is not mistaken for a sufficient gate-export check.

### F6 (low, core): check_16kb_alignment has no expected-set pin

`tools/check_16kb_alignment.py` passes if *any* `libflitzsound_jni.so`
under `apps/android/app/build` has all LOAD alignments ≥16 KiB. No ABI
set or count is pinned, so a missing ABI (or a single stale `.so` from an
old build) passes. Probe: one fake `.so` in a temp tree + stub `readelf`
on PATH → exit 0. (`readelf` from PATH is normal build-tool trust; the
finding is the absent expected-set, not the stub.)

## No-finding / held-up areas

- Frozen-449 binding: `--expect-449` counts + splits/manifests SHA-256,
  audio `--expect-tracks 449` frozen-manifests-hash requirement, duplicate
  keys/paths/sha256, symlink/FIFO refusal, TOCTOU re-reads in manifest and
  audio checkers — no bypass found in probes (root-alias form in F4
  excepted).
- Gate arithmetic: thresholds, `current_ubits` recomputation, <256
  handling, exact-mode multiples — probes matched hand computation;
  inflated arm CE cannot inflate margin (min with current).
- Row format: pad/range/feat[64]/join refusals held; gradient check
  behaved at extremes in self-test.
- Canonical JSON: int64/bool/surrogate/depth refusals held; §9.9 vectors
  pass.

## Recommendation (for coordinator, not landed)

Prioritise F1 (fold completeness / empty-fold refusal) and F2
(track-count input or explicit denominator disclaimer in OK line, stem
validation, `planes<=63`, `O_NOFOLLOW`+`fstat` read) if these checkers are
ever promoted beyond dry-run/subset scope; F3–F6 are hardening notes.
No change made in this track.

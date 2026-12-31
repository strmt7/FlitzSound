# Wave404 — artefact-choice decisions (step 2 prep, scratch)

Provenance for every decision below: Muse decision under Greg's
2026-12-30 delegation of FlitzSound technical decisions; not Greg's
personal choices. Nothing was downloaded for this track. TAK/ALS stay
manual-only NOT_RUN, never downloaded, not a freeze blocker.
Evidence base: wave390/wave391 competitor registry checks (2026-12-30),
wave401/wave403 pin reports, landed `bench/competitor-pins.draft.json`
+ `docs/PUBLIC_BENCHMARK.md` (head `96e4b6d`, validator re-run this
track: 121 blockers, unchanged). Where the evidence does not settle a
field, it is flagged FRESH-VERIFY below — no URL, hash, licence, or
argv is asserted from memory.

## ALAC — DECIDED: Apple reference source, pinned by commit

- Choice: the Apple ALAC reference source (archived, no releases —
  wave391), built in CI from a pinned commit, over qaac `refalac`.
- Rationale: the protocol's standing rule is reference encoders, never
  reimplementations presented as reference (PUBLIC_BENCHMARK.md on
  ffmpeg rows). `refalac` is a third-party wrapper; the reference
  source is the artefact whose output the row claims to measure.
  "Archived, no releases" is handled by pinning a full commit SHA,
  the same treatment as Sac, instead of a version string.
- FRESH-VERIFY before pinning (none of this is in existing reports):
  exact official repository URL and commit; licence text and its
  SHA-256 (do not assume a licence name); build command on the CI
  Linux runner; encoder/decoder CLI names and argv; output container
  and its accounting (whole file incl. header/padding per the row's
  existing container_accounting); 16/24-bit and mono/stereo scope —
  unsupported shapes become retained UNSUPPORTED rows, not drops.
- No silent fallback: if the reference build fails pilot, switching
  to `refalac` needs a new recorded decision before any quotable run,
  not a pin edit. Until chosen-artefact rows are pinned and run:
  freeze refused, SOTA wording barred (unchanged).

## TTA — DECIDED: ttaenc (3.4.1 line), built from pinned source

- Choice: `ttaenc` over the TTA 2.3 Windows binary and over libtta.
- Rationale: the benchmark runs in Linux CI; a Windows binary cannot
  be the CI artefact. libtta is a library — driving it needs our own
  wrapper, which makes container bytes partly our code and breaks the
  reference-CLI accounting every other row uses. ttaenc is the
  reference CLI form.
- FRESH-VERIFY: exact current ttaenc version (3.4.1 per wave391
  check, re-confirm at freeze), official source URL (https), archive
  SHA-256, licence text + SHA-256, build command, encode/decode/
  version argv against pinned `--help`, bit-depth/channel scope.
- Same no-silent-fallback and freeze/SOTA consequences as ALAC.

## OptimFROG 5.100 — DECIDED: https-first; no http exception granted now

- Choice: pin from an https URL if the official package is reachable
  over https at freeze execution. No `http_exception` is recorded by
  this decision.
- Rationale: landed pins already encode the rule (`https_required`,
  `http_exception: null`; validate-pins refuses http with a null
  exception — G6). Granting an exception now would be empty: the
  exception object requires decision + date + the package SHA-256,
  and the hash cannot exist before the fetch it is meant to pin.
- Conditional route, pre-agreed so freeze does not stall: if https
  is genuinely unavailable from the official site at freeze, the
  coordinator records the exception in the same commit that fills the
  pin, with (a) the http URL, (b) date, (c) archive SHA-256 taken
  from two independent fetches agreeing byte-for-byte, (d) statement
  that no https official source existed at that date. A third-party
  https mirror is NOT a substitute for the official package unless a
  further recorded decision says so (provenance beats transport).
- FRESH-VERIFY: https availability on the official domain, exact
  package filename/layout (binary name inside package), licence text
  + SHA-256 from inside the package, argv spelling in pilot
  (`--preset normal/high/max`, `argv_verified: false` today).
  Fetch-at-runtime unmodified, never vendored; bundling would require
  author notification (PUBLIC_BENCHMARK.md).

## Monkey's Audio — DECIDED: current SDK at freeze, licence file is a hard gate

- Choice: pin the exact current SDK version on freeze day (13.74 at
  the 2026-12-30 check; cadence was 13.70–13.74 within
  2026-12-17..28, so the version in the draft must be re-checked,
  not trusted), fetch-at-runtime, never vendored.
- Licence: the BSD-3-Clause claim is UNVERIFIED until the licence
  file inside the pinned SDK archive is read and its SHA-256 recorded
  as `licence_text_sha256`. FRESH-VERIFY, hard gate: if the archive
  contains no such licence file, or different terms, stop — do not
  fill the pin, do not treat fetch-at-runtime as settled, and record
  the finding for a new decision. (Reading the licence requires the
  CI fetch; this track downloaded nothing.)
- FRESH-VERIFY also: official https URL, archive SHA-256, binary
  name/layout inside the SDK, `mac` argv + version_output in pilot.

## Sac — DECIDED: pin a master commit at freeze, not the v0.7.18 release

- Choice: build from a pinned master commit (full 40-hex SHA recorded
  at freeze execution), not release v0.7.18 (2025-04-14); master was
  pushed 2026-11-30, so master ≠ release (wave391).
- Rationale: competitor rows must be current/strongest documented
  settings; pinning a 20-month-old release while master is active
  would tilt the comparison in FlitzSound's favour, exactly the bias
  the wave384 audit flagged. Reproducibility is preserved by the
  commit pin + recorded compiler/flags/CPU (fp64), same as ALAC.
- FRESH-VERIFY: the actual master HEAD commit at freeze (not known
  now, do not pre-fill), source archive/tarball URL for that commit
  and its SHA-256, licence text from that tree (MIT per
  PUBLIC_BENCHMARK.md; still capture `licence_text_sha256` from the
  pinned tree), build command/flags, `--version` output (fills the
  null `version` on all 4 Sac rows), argv in pilot. 16-bit
  mono/stereo scope: other strata are explicit UNSUPPORTED rows.

## Net effect on blockers

These decisions discharge zero validator blockers by themselves
(121 stands). They unblock the pin-filling work: ALAC/TTA rows can
move from `unresolved_blocker` only when their artefacts are actually
pinned (url/sha256/licence/binary/version/version_output + argv),
and the OptimFROG/Monkey's/Sac rows only when fetched/built in CI.

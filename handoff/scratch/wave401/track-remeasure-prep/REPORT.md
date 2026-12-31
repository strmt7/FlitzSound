# Wave401 — Current-head e8 re-measurement + e9 probe readiness, post-preview clean break (scratch only)

Date 2026-12-31. **Nothing executed, repo untouched** (read-only `git log`/
grep only; no encodes, no builds). Inputs: wave385 track6
`RUNBOOK-remeasure-e8.md` + `PREREG-e9-probe.md` + REPORT, wave385 track3
preview, wave391 preview sequence, wave394 landing order, wave395–400
SUMMARYs. This report updates the wave385 runbook/preregistration for what
has since landed; where it conflicts with wave385, this report governs
preparation, but the e9 selection/decision rule is **not** changed.

## 0. What changed since the runbook was written

- Form-2 verdict **KILL** recorded (wave396, head `1539150`, exact-head CI
  success 50/50); freeze lifted. Runbook gate 1 is satisfied.
- Preview clean break landed: Tranche A `5e6854e` (TableVersion, CLI
  profiles, conformance 17/13, CI 50/50), B `abe5641` (+ fix-forwards to
  `fb5fe27`), C `64001fb`, benchmark harness `0290105` (wave397–400, all
  exact-head CI success 50/50).
- Head at writing `ff2ada5` (wave401 ai449 commit B; coordinator landing
  serially, CI running). **The pin is therefore not yet fixable** — see §1.
- MemAvailable at writing ~472 MB (4 vCPU, balloon-full class VM). RAM
  preflight (§4) does not pass now; this is preparation only.

## 1. Exact sequence

1. **Wait for serial landing to quiesce on codec paths.** Pin = full
   40-char SHA of the head the coordinator declares measurement-ready
   (after ai449 C and any other queued `core/`/`cli/` landing), with
   exact-head CI conclusion **success** for that SHA (shard/partial/
   superseded ≠ green). Record in run-dir `PIN.txt` before any encode:
   SHA, `git log -1`, CI run id + conclusion, binary `sha256sum`,
   `--version` line (must read `flitzsound 0.1.0 (preview; format 0.1,
   C ABI 1, learned tables v1)`), `learned_table_id.py --check` rc0
   (v1, hash `7acc9b41…c4c746` — unchanged since `7c74837`, wave391/397).
   Any codec-affecting landing after pinning voids the run as a single
   measurement (rows retained, labelled, never pooled across pins).
   Non-codec landings (apps/docs) during the run are tolerable only if
   the pinned binary is untouched; the incumbent name still cites the pin.
2. **Build once**, clean worktree at pin, Release, `-j1` (RAM; `-j2` only
   if preflight headroom is proven, wave397 precedent). That exact binary
   for every file in all three measurements below. No rebuild mid-run.
3. **Preflight A (input identity, adapted for clean break).** For each of
   the frozen 33 excerpts (22×16-bit, 11×24-bit, 20 s, one 15.2 s; receipt
   `docs/corpus/competitors-heldout-2026-12-15.json`), canonical-PCM
   SHA-256 of the excerpt WAV must equal the receipt `pcm_sha256`, reusing
   the wave6 `checkpoint_runner.py` hash recipe. **Wave385's proof step is
   obsolete:** it decoded a retained wave6 `.fls`, but the post-clean-break
   binary decode-refuses pre-preview files (missing TableVersion). Prove
   the recipe instead on the WAV side against the receipt for all 33
   before encoding. Any mismatch: halt, do not encode.
4. **Preflight B (checkpoint + CLI semantics on pin binary)**, on a short
   validation/synthetic excerpt, never held-out: (a) `--checkpoint-limit-
   trials 1` stepping vs uninterrupted `cmp` byte-identical at e5 and e8,
   exit 3 on limit, 0 on completion; (b) overwrite refusal: re-invoking
   encode onto an existing output refuses without `--force` (preview CLI
   hardening) — the wrapper must therefore skip-and-verify an existing
   output, never `--force` blindly and never delete a manifest to force
   adoption; (c) `info` on a fresh encode shows format 0.1 / learned
   tables v1. Disk: ~90 MB `.fls` + per-file checkpoint dirs + transient
   decoded WAVs (~5 MB/file).
5. **Balanced e5 33/33 first (shakedown + owed headline number).** Wave391
   C6: no unqualified ratio headline until a current-stack e5 whole-file
   re-measure exists. Running e5 first validates the whole pipeline
   (wrapper, flock, checkpoint loop, decode-SHA, RSS recording) at ~1% of
   e8 cost before committing days to e8. Same commands/rules as §2 with
   `--effort 5`. Label rows `effort:5, profile:"balanced"`.
6. **Archival e8 33/33** per §2. On 33/33 verified, name the single
   incumbent `incumbent-e8-<pin7>`; the pre-h48 incumbent (pin `2c671d4`,
   90,411,667 B) is retired as gate reference at that moment, not before,
   and never pooled with the new total. All later lane gates
   (D7/D4/D5/F7/F1/E2/H) cite incumbent name + pin; thresholds stay
   absolute bytes.
7. **e9 probe on the preregistered stratified 11** (§3), same pin/binary,
   only after step 6 completes (denominator = incumbent e8 rows for those
   11). Selection, slices, and decision rule exactly as preregistered —
   no substitutions, no additions, bumbler not re-added.
8. **Report/land** (separate coordinator step): BENCHMARKS.md update with
   §5 reporting rules; checkpoint dirs deletable only after the report
   lands; `results.jsonl` + `PIN.txt` retained durably.

Order within each measurement: 16-bit files first (slice completes
early), Kimiko 96 kHz/24-bit (53–59) last (dominated prior cost).

## 2. Commands and checkpointing (per file, one worker)

Run dir `~/workspace/flitzsound-work/remeasure-<pin7>/` with `PIN.txt`,
`results.jsonl`, `ckpt-<effort>-<stem>/`, `out/<effort>-<stem>.fls`.
Fresh checkpoint dirs only — pre-clean-break checkpoints fail closed on
resume (fingerprint now binds `learned_table_version` + table hash) and
must not be reused or "repaired".

```sh
BIN=$RUNDIR/flitzsound            # pinned binary, sha256 in PIN.txt
while :; do
  nice -n 10 "$BIN" encode --effort 8 \
    --checkpoint-dir "$RUNDIR/ckpt-e8-$STEM" \
    --checkpoint-limit-trials 1 \
    "$EXCERPT_WAV" "$RUNDIR/out/e8-$STEM.fls"
  rc=$?; [ $rc -eq 0 ] && break; [ $rc -eq 3 ] || break  # other rc: §6
done
"$BIN" test   "$RUNDIR/out/e8-$STEM.fls"
"$BIN" decode "$RUNDIR/out/e8-$STEM.fls" "$RUNDIR/out/e8-$STEM.dec.wav"
# canonical-PCM SHA-256 of .dec.wav (wave6 recipe) == receipt pcm_sha256
stat -c %s "$RUNDIR/out/e8-$STEM.fls"   # complete tagless bytes
```

- **Explicit `--effort` is mandatory.** Default is now Balanced=e5
  (`EncodeOptions.effort = 5`, CLI `--profile`/`--effort` mutually
  exclusive); a bare `encode` would silently measure e5. `--profile
  archival` (=e8) is equivalent but `--effort 8` keeps the manifest and
  rows unambiguous; record the profile name in the row, not the command.
- No `--tag`, `--picture`, `--gpu`, `--try-echo`, `--try-phase4`,
  `--frame-samples` override (auto geometry is part of the measurement:
  e8 131,072 @44.1 kHz, 262,144 @48 kHz, 524,288 @96 kHz), no
  `--no-section-history`, no `--force` in the loop (see preflight B).
- Identical command on every resume; manifest fingerprint enforces it —
  a mismatch is a halt, not something to work around. One encoder per
  checkpoint dir, one file at a time, flock wrapper, relaunch idempotently
  after VM restart. Trial-limit 1 (effort ≤8) bounds restart loss to ≤1
  exact-admission trial. Checkpoint manifest v2 additionally binds
  format/encoder-search versions and lane flags.
- e9 exception: trial checkpointing is effort ≤8 only; e9 resumes at
  **frame boundaries** (`--checkpoint-dir` without
  `--checkpoint-limit-trials`). A kill loses ≤1 frame, which at e9 frame
  cost can be hours — relaunch promptly.
- Recording: append one fsynced JSON row per verified file
  `{stem, pin, binary_sha256, effort, profile, bytes, pcm_sha256,
  verified:true, wall_s, cpu_s, peak_rss_kb}` only after both `test` and
  external decode-SHA pass. Verified rows never redone; duplicate stem
  resolved in favour of the verified row matching pin+binary SHA,
  duplicates retained and excluded from totals by this pre-stated rule.
- No CI encode sharding: held-out audio is local-only, never committed or
  uploaded. CI's role is exact-head green at the pin only.

## 3. e9 probe (preregistration unchanged, readiness notes)

- Question/priors as preregistered: crops −0.933% vs e8 (11/11,
  non-representative) vs one older-stack full-excerpt point −0.020%.
- The 11: 99_andy_g_cohen_monkeybars, 76_komiku_we_need_a_plan,
  44_komiku_opening (15.2 s), 81_cullah_soul_hip_hop,
  84_cullah_my_heart_it_aint_easy, 92_jesse_spillane_green_monster,
  89_jesse_spillane_torchlight_tango (7×16-bit); 101_musopen_brahms_
  symphony1_iii, 104_musopen_smetana_vltava, 53_kimiko_ishizaka_
  prelude_no_1, 57_kimiko_ishizaka_contrapunctus_1 (4×24-bit).
  Denominator S11 = incumbent e8 bytes over these 11 (expected ≈28–29 MB
  by receipt-era scale reference only); S11-16/S11-24 reported separately.
- Zero format/decode cost must be verified, not assumed: every e9 `.fls`
  passes `test` + decode-SHA on the incumbent binary; `info` shows format
  0.1, tables v1, same frame geometry as e8 rows; decode wall time per
  file recorded vs e8 rows (claim "zero decode cost" only within noise);
  if e9 emits any kind/flag e8 cannot, report as format-surface finding
  and withdraw the claim. Note post-clean-break `info` also exposes
  `table_version` — record it in e9 rows.
- **Decision rule (pre-stated, G = (S11 − e9_bytes_11)/S11, computed once
  at 11/11 verified; partials decide nothing):**
  - G ≥ 0.30% (≥ ~85.8 kB at S11≈28.6 MB): search slope real; e9/e10
    headline archival tier; e10 full-excerpt probe on same 11 separately
    preregistered **before** new format lanes; queue re-order decision.
  - 0.10% ≤ G < 0.30% (~28.6–85.8 kB): ship e9 as archival tier, no e10
    budget work, queue proceeds as ordered.
  - G < 0.10% (< ~28.6 kB), incl. ≤0: kill DDS-budget work (no e10 probe,
    no budget sweeps); e9 available but unpromoted. Negative G reported
    as-is + triggers DDS admission-monotonicity bug check before any e9
    claim anywhere.
  - Slice guard: total G ≥0.10% but a slice regresses ⇒ promotion only
    for the winning slice's tier naming, regression headline-reported.
    Per-track regressions always listed; no per-track effort selection
    from n=11.

## 4. RAM / time budget on this VM

- One heavy worker only; never beside a build, training, or another
  encode. Start a file only with **MemAvailable ≥1.5 GiB sustained over
  5 consecutive 30 s samples**; pause between files below 1 GiB
  (checkpointing makes pausing free). At writing MemAvailable ~472 MB —
  execution today would be irresponsible. F3/F4 floors (compile 1.25 GiB,
  probe 256 MiB) are form-2 floors, not encode measurements; e5/e8/e9
  encode RSS is unmeasured, so record peak RSS (`/usr/bin/time -v`) on
  the first file of each slice/effort and revise the floor **only upward**
  on evidence. Balloon inflation has no guest fix; waiting for a
  deflation window (e.g. post-restart, wave396 precedent) is the mechanism.
- Time (job-seconds, contended ~1.5-shared-CPU VM, ~2 h restart windows;
  ratios/context only, never quoted as hardware speed):
  - e5 33/33: documented ~90 s/20 s excerpt (2026-12-15 stack; pop 27 s /
    Haydn 137.6 s after speed round) ⇒ order 10^3–10^4 job-seconds,
    hours of wall clock. Cheap shakedown.
  - e8 33/33: prior run logged 112,941 job-seconds for 26 files under
    extreme contention, Kimiko remainder ~30 h pure encode estimated ⇒
    budget order 2–3×10^5 job-seconds, wall **days**. Checkpoint/resume
    is the mechanism, not speed.
  - e9 11/11: anchors do not reconcile (crop extrapolation 6–10×10^5
    CPU-s vs bumbler anchor 12,433 s wall under contention) ⇒ planning
    budget order 10^5–10^6 CPU-s, wall days-to-weeks, frame-boundary
    resume. Staged cheapest-first with cost re-forecast after file 1 and
    after the first 24-bit file; if file-1 CPU implies >10^6 CPU-s total,
    halt and re-decide scope explicitly (accept / defer behind
    corpus-449 / abandon with partial labelled) — never silently shrink
    the 11, which would void the preregistration.

## 5. Clean-break comparability vs frozen 90,411,667 B, and preset reporting

What TableVersion changes (Tranche A `5e6854e`):

- Every file carries a critical `TableVersion` block (`0x80000006`,
  u32 version=1 + 32-byte SHA-256 table hash): **+44 B/file**, i.e.
  **+1,452 B over the 33** (0.0016% of 90,411,667 B) and +484 B over the
  e9-11. Learned tables themselves did not move (v1 hash unchanged since
  `7c74837`); format stays labelled 0.1, block presence distinguishes
  preview files.
- Pre-preview `.fls` are decode-refused by the new binary; old decoders
  refuse preview files at the header (unknown critical block); old
  checkpoints fail closed. None of this affects byte comparability —
  same PCM, same receipt competitor bytes — but it kills two wave385
  assumptions (preflight-A decode proof, checkpoint reuse), both adapted
  in §1/§2.
- **Charging rule (pre-stated):** headline totals are gross shipped bytes
  including the +44 B/file; the header cost is never subtracted to flatter
  the delta. A header-adjusted figure (gross − 1,452 B) may be footnoted
  for attribution only. The +44 B cancels exactly in e9-vs-e8 differences
  (both sides carry it); it inflates S11 by 484 B, negligible against the
  0.10%/0.30% gates.
- Attribution vs pin `2c671d4` (185 commits to current head): delta is the
  h48-era whole-file effect, **not** h48 alone unless every
  codec-affecting landing between pins is listed. Known codec-path
  landings to enumerate in the report: h48 bundle `546ab4a` (−0.3203%
  leaf bits, whole-file unknown — the quantity this run exists to
  measure), checkpoint hardening waves 115–193 (must be byte-neutral;
  preflight B is the evidence), preview Tranche A (+44 B/file, leniency
  tightening — tag/mask rules inert for tagless encodes with WAV-importer
  mask handling, but state it), Tranche B version/CLI surface. If any
  other codec-affecting commit is found in the pin-to-pin diff, it joins
  the list before any attribution sentence is written.
- Conformance-regen drift (wave397: 9/17 valid exactly +44 B, others
  −2,652…+38 B from encoder-search improvements since vector generation)
  is a warning that payload bytes can move for search reasons unrelated
  to h48; per-track rows, not just the total, are the evidence.

Preset reporting (adopted wave385 track3 / wave391 C6, landed):

| Preset | Effort | Status in this measurement |
|---|---|---|
| Fast | e3 | Provisional (e2-vs-e3 unevidenced); **no number claimed** here; speed receipt on named CI hardware still owed |
| Balanced (default) | e5 | Step 5 re-measure; only headline-eligible ratio once 33/33 verified |
| Archival | e8 | Step 6 incumbent; labelled archival/internal, never the default headline |
| expert archival-plus | e9/e10 | e9 probe only; unpromoted unless §3 rule promotes it |

Reporting rules for every total: 16-bit slice (22) and 24-bit slice (11)
separately, pooled total never quoted without slices; per-track table vs
carried competitor bytes on identical PCM with verbatim version labels —
FLAC-8 (FFmpeg 8.1.2), Monkey's 13.61 SDK `-c5000`, OptimFROG 5.100
`--preset max`, Sac master `efca0f2` `--high` (16-bit only); competitors
not re-run here (public protocol v1 owns that); wins/medians per
competitor and per slice; sign convention negative = smaller; label
"internal milestone, adaptive validation, not a release headline". The
retired −5.36% vs FLAC-8 (e8, pre-h48 pin) stays retired as a headline
regardless of the new e8 result.

**e8 kill/advance hook (wave385 track8 Step 1, restated with clean-break
ambiguity zone):** if gross whole-file gain vs 90,411,667 B is <0.05%
(<45,206 B), the AI-stack slope assumption weakens and D7+D4 move ahead of
corpus-449 in the queue. If gross gain falls in [0.0484%, 0.05%) — i.e.
the +1,452 B header alone decides the hook — report both gross and
header-adjusted gains and let the coordinator decide explicitly; do not
silently pick the favourable convention.

## 6. Failure / retain rules and risks

- Decode-SHA or `test` failure on any file: **halt the whole run**,
  retain `.fls`/checkpoint/logs, no partial total quoted, no track
  dropped or substituted. A lossless failure is a codec bug until proven
  otherwise.
- Encode exit ∉ {0,3}: retain checkpoint + stderr; one retry of the
  identical command after RAM preflight re-passes; second failure halts
  for diagnosis. Overwrite-refusal exits are wrapper bugs (preflight B),
  fixed in the wrapper, never by adding `--force` to the loop.
- VM restart/kill: relaunch identical command; loss ≤1 trial (e5/e8) or
  ≤1 frame (e9).
- Pin/binary change mid-run: run void as single measurement (§1).
- Principal risks, in order: (1) pin drift while coordinator landings
  continue — mitigated by §1 step 1, the single largest readiness gap
  today; (2) RAM balloon starvation stretching wall-clock to weeks and
  tempting floor-lowering — floors move up only, on measured RSS;
  (3) e9 frame-boundary resume × unknown per-frame cost — §4 halt rule;
  (4) attribution confounding (§5) producing an over-claimed h48 number;
  (5) held-out adaptive burn — frozen 33 remains internal-only, public
  claims wait for protocol v1 full tracks; (6) silent default-effort or
  profile mix-ups — explicit `--effort`, profile recorded per row,
  `--version`/table-id pinned in `PIN.txt`.

**Readiness verdict:** preparation complete; execution blocked only on
(a) coordinator declaring the pin after serial landings quiesce with
exact-head CI success, and (b) RAM preflight passing. No compression gain
claimed; no release/tag implication.

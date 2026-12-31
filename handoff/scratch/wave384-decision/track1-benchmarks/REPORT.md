# Track 1 — Benchmark acceptability audit (wave384-decision)

Date: 2026-12-30. Scope: audit only. No held-out audio/dumps were read, no
TAK/ALS or other unverified-licence binary was downloaded, nothing was landed
(freeze F2), and no gate was lowered. Greg delegated technical decisions to
Muse on 2026-12-30; §4 therefore *adopts* a protocol rather than proposing
options for him to choose between. That delegation does not authorise a
release/tag.

Evidence audited: `docs/BENCHMARKS.md`, `docs/COMPETITORS.md`, README headline,
and the carried standing: frozen held-out 33 × 20 s excerpts, e8, binary pin
`2c671d4` (pre-h48), 90,411,667 B; −5.36% vs FLAC-8 (33/33), −0.99% vs
Monkey's Audio `-c5000` (28/33), +1.15% vs OptimFROG `--preset max` (5/33);
16-bit slice 43,496,159 B (−7.77% FLAC-8, +6.41% vs Sac `--high`, 0/22);
24-bit slice 46,915,508 B (−3.00% FLAC-8, +0.88% OptimFROG, 0/11).
Corpus-449 is licence-verified (244/87/118 train/validation/held-out) but
untrained and not yet used for a full-track public benchmark. Encoder is
archival-slow at e6+; decode was 24.8× realtime (pop, 16-bit) / 14.7×
(Haydn, 24-bit) on the throttled VM in the 2026-12-16 round.

## 1. Direct verdict

**Partially — internally rigorous, not yet widely acceptable as a public or
release claim. The numbers are realistic; the benchmark that produced them is
not a recognised public benchmark.**

Three separable judgements:

1. **Internal validity: strong, above community norm.** Identical canonical
   PCM, SHA-256 decode verification for every file/codec, complete-byte
   accounting, tagless outputs, frozen performer-disjoint held-out split,
   per-slice reporting, retained losses, machine-readable receipts, licence
   ledger, and explicit "not SOTA" wording. Most published codec comparisons
   do less. This part is genuinely good and should be kept.
2. **External / widely-accepted validity: no.** There is no universally
   accepted lossless-audio benchmark suite (a 2026 codec paper states this
   explicitly), but there *is* a recognised practice: ktf/Martijn van
   Beurden's comparison (revision 6, 2023-08-29) as summarised by
   Hydrogenaudio — separate CDDA / hi-res / multichannel corpora, dozens of
   full sources, a full effort sweep per codec, per-source results, MD5
   verification, encode *and* decode time normalised by playback duration.
   Our headline is 33 excerpts totalling **11 minutes of audio**, mixed
   16/24-bit pooled into one number, from a CC-catalogue-heavy corpus nobody
   else uses, at a stale pre-h48 pin, against partly stale competitor
   versions, with two of the strongest archival competitors (TAK, ALS)
   missing and Sac run below its top profiles. A Hydrogenaudio/encode.su
   reviewer would accept it as an honest internal milestone and reject it as
   evidence for any general claim.
3. **Realism of the numbers: yes, plausible and honestly signed.** The
   ordering (Sac ≪ OptimFROG < FlitzSound e8 < Monkey's `-c5000` < FLAC-8)
   and magnitudes are consistent with Hydrogenaudio/ktf defaults (FLAC
   52.0%, TAK 50.5%, Monkey's 50.7%, OptimFROG 49.6% of PCM on CDDA) and
   with Sac's own table (mean bits/sample: Sac `--best` 8.303, OptimFROG
   max 8.493, ALS `-b -p -z3` 8.718, Monkey's `-c5000` 8.817, FLAC
   `-8pe -P0` 9.330 on 16 stereo 44.1 kHz files). Nothing in our result
   requires disbelief; what it cannot do is generalise beyond its corpus.
   Corpus choice alone moves absolute ratios by ~5 points between
   Hydrogenaudio revisions, and a ktf corpus change moved sizes ~8% and
   swapped a ranking — larger than every margin we currently claim except
   vs FLAC.

**Consequence for release readiness (benchmark dimension only): not
release-ready.** A release claim needs the §4 protocol executed at the
release pin. The frozen-33 number stays as an internal regression milestone,
labelled exactly as scoped, and must not be the headline of a release.

## 2. Gap table vs accepted practice

| # | Dimension | Accepted practice (source) | FlitzSound today | Gap severity |
|---|---|---|---|---|
| 1 | Recognised corpus | ktf rev.6: 64 CDDA sources, 10 hi-res, separate multichannel; Hydrogenaudio summarises it as the balanced reference. No universal suite exists, so stratification + disclosure is the norm. | Own CC corpus; headline 33 excerpts. Corpus-449 (449 tracks, 28.30 h, licence-verified) exists but unused for headline. | **High** |
| 2 | Full tracks vs excerpts | ktf tests full sources/tracks; MPEG-4 ALS used 51 × 30 s and SQAM ~21–37 s items, both understood as diagnostic/screening, not library estimates. Excerpts bias via position, silence, adaptation warm-up, overhead amortisation, lost long-range repetition. | 20 s excerpts from 0:30 only; e9 evidence is 16,384-frame (~0.35 s) crops, already correctly labelled non-extrapolable. No full-track headline (B12: 1/699 frames). | **High** |
| 3 | Stratification | Separate CDDA / hi-res / multichannel; never pool unlike formats. ALS data show % of PCM varies hugely by rate/depth (46.0% at 48/16 vs 21.1% at 192/16 vs 37.8% at 192/24). | Headline pools 22×16-bit + 11×24-bit (incl. 96 kHz) into one −5.36%. Slices are reported, which mitigates, but the pooled number is the one quoted. | **High** |
| 4 | Competitor completeness | Archival class = Sac, OptimFROG max, Monkey's `-c5000`, ALS high-order, TAK `-p4m`, WavPack `-hhx6`. Missing a class member voids "best/SOTA" wording. | TAK and ALS missing (licence-blocked, correctly not downloaded); Sac only `--normal/--high`, not `--veryhigh/--best`; WavPack was FFmpeg level 5, not reference `-hhx6`; ALAC/TTA absent from held-out run. | **High** for any SOTA claim; medium for scoped claim |
| 5 | Competitor versions/settings | Exact version + command line; authors' current binaries (ktf); top *two* settings because max ≠ always smallest (Monkey's `-c4000` sometimes beats `-c5000`). | Monkey's 13.61 (current 13.74, 2026-12-28; rapid cadence — pin exact); Sac master `efca0f2` labelled v0.7.28 vs latest release v0.7.18 — pin by commit; FLAC/WavPack via FFmpeg 8.1.2, not FLAC 1.5.0 reference `-8`/`-8pe -P0`; single top setting each. | Medium–high |
| 6 | Effort/Pareto reporting | Full setting sweep, size-vs-encode-time and size-vs-decode-time Pareto frontier; defaults table alone is consumer guidance, not technical evidence. | e5/e6/e8 points exist across runs but not one same-pin sweep with speed; e9/e10 full-excerpt unmeasured. | Medium |
| 7 | Speed measurement | Named CPU/OS/RAM, timer, wall *and* CPU time, single vs multithread separately, repeats with variance, RAM-disk or disclosed storage, ×realtime. ktf rev.6: i3-10100T, Win11, turbo off, wall time, no parallel jobs. | Contended throttled VM (~1.5 shared CPUs), parallel agents, restarts; times explicitly "ratios only". Decode 14.7–24.8× realtime is VM-only, 2026-12-16 stack. No named-hardware, phone, or Windows numbers. | **High** for release |
| 8 | Memory | Absent from Squash and ktf — a known omission a modern benchmark should not repeat: peak encode/decode RSS, model/table size. | Not reported. Relevant: balloon/RAM is our own blocker; decoder memory matters for players. | Medium |
| 9 | Statistics | Byte-weighted total (storage estimand) *and* per-source mean (ktf, unweighted) *and* geometric mean/median/IQR/win-loss/worst case; paired analysis; cluster bootstrap by artist/album; multiplicity control. | Total bytes + wins + median in places; no CI, no geometric mean, no cluster treatment, no multiplicity statement. 28/33 wins vs Monkey's is consistent (sign-test p≈3×10⁻⁵) but the *size* margin (−0.99%) has no interval. | Medium |
| 10 | Held-out integrity | Freeze before test; a set that influences design decisions becomes validation data; group-disjoint splits; disclose evaluation count. | Performer-disjoint frozen split is excellent, but the same 33 excerpts have been re-measured across many stack iterations and used to judge lanes — functionally adaptive validation, however honestly reported. Corpus-449 held-out 118 is the remaining untouched confirmation set; it must stay that way until the final frozen run. | Medium–high |
| 11 | Reproducibility artefacts | Corpus manifest + hashes + licence, per-track CSV/JSON, one-command script, binary hashes, raw data (Squash: CC0 raw CSV; ACM artifact standards: GitHub alone ≠ archival availability). | Receipts JSON + manifests exist in-repo; audio not redistributable/committed, so exact rerun by outsiders is not possible from the repo alone. No one-command public benchmark. | Medium–high |
| 12 | Current-stack currency | Benchmark the artefact you ship, at its commit. | Headline pin `2c671d4` predates h48 (−0.3203% leaf bits, whole-file unmeasured) and all later lanes; current head has *no* whole-file held-out number. | **High** |
| 13 | Coverage: channels/depths/rates | Mono/stereo/multichannel, 8–32-bit, 44.1–192+ kHz, speech, silence/noise/sparse-LSB edge cases reported separately (FLAC decoder testbench is CC0 correctness suite, not ratio corpus). | Stereo music 16/24-bit mainly; speech only in earlier rounds; multichannel, mono, 32-bit, DSD unbenchmarked (and largely unsupported — must be stated, not silently omitted). | Medium |
| 14 | Metadata/container accounting | State tags/padding/seek-table inclusion; FLAC padding and WavPack RIFF-chunk storage distort near-ties if unhandled. | Tagless complete bytes — good; but real-world tagged/picture files and seek-table cost not benchmarked. | Low–medium |
| 15 | Licence discipline | Bundle only what licences allow: FLAC/Monkey's/WavPack/Sac (BSD/GPL/MIT) fine; OptimFROG unmodified + notification email; TAK/ALS do not redistribute on current evidence. | Correctly conservative: nothing unclear downloaded, OptimFROG not redistributed, TAK/ALS blocked with reasons recorded. This is a strength — keep it. | None (strength) |
| 16 | Squash benchmark | General-purpose library benchmark (Silesia/Canterbury/enwik8), no audio corpus/codecs, stale (Squash 0.7.0, 2015), size-only verification in benchmark, no memory. | Not used by us — correct. Do not cite Squash for audio claims; borrow only its discipline (all levels, raw data, Pareto). | None |

Sources (accessed 2026-12-30): ktf rev.6 CDDA
http://audiograaf.nl/losslesstest/Lossless%20audio%20codec%20comparison%20-%20revision%206%20-%20cdda.html ;
ktf rev.6 hi-res
http://audiograaf.nl/losslesstest/Lossless%20audio%20codec%20comparison%20-%20revision%206%20-%20hires.html ;
ktf rev.6 main/method
http://www.audiograaf.nl/losslesstest/Lossless%20audio%20codec%20comparison%20-%20revision%206%20-%20main.html ;
ktf rev.6 multichannel
http://www.audiograaf.nl/losslesstest/Lossless%20audio%20codec%20comparison%20-%20revision%206%20-%20multichannel.html ;
Hydrogenaudio lossless comparison
https://wiki.hydrogenaudio.org/index.php?title=Lossless_comparison&diff=prev&oldid=37275 ;
Squash benchmark https://quixdb.github.io/squash-benchmark/ ;
Squash corpus https://github.com/nemequ/squash-corpus ;
FLAC 1.5.0 https://xiph.org/flac/changelog.html and
https://github.com/xiph/flac/releases ;
WavPack 5.9.0 / settings https://www.wavpack.com/changelog.txt ,
https://www.wavpack.com/wavpack_doc.html ,
https://wiki.hydrogenaudio.org/index.php?title=WavPack ;
Monkey's versions/licence https://www.monkeysaudio.com/versionhistory.html ;
OptimFROG licence/changes http://losslessaudio.org/License.php ,
http://losslessaudio.org/Changes.php ;
Sac https://github.com/slmdev/sac ,
https://github.com/slmdev/sac/releases/tag/v0.7.18 ,
https://hydrogenaudio.org/index.php/topic,127096.msg1056330.html ;
TAK https://wiki.hydrogenaudio.org/index.php?title=TAK ;
ALS https://en.wikipedia.org/wiki/MPEG-4_ALS ,
https://www.via-la.com/licensing-programs/mpeg-audio/ ;
MUSDB18/HQ https://sigsep.github.io/datasets/musdb.html ;
EBU SQAM https://www.datocms-assets.com/50449/1631221935-tech3253.pdf ;
ALS evaluation https://www.ntt-review.jp/archive/ntttechnical.php?contents=ntr200712sp3.pdf&mode=show_pdf ;
leakage taxonomy https://pmc.ncbi.nlm.nih.gov:443/articles/PMC10499856/ ;
ACM artifact standards https://www.sigsac.org/ccs/CCS2026/call-for/call-for-artifacts.html .

## 3. What is already right (keep, do not dilute)

- Bit-exact verification by canonical-PCM SHA-256 on every encode/decode,
  verify-by-readback, complete-byte accounting, sign convention stated.
- Frozen, performer-disjoint splits; licence-verified real data only;
  lossy-sourced/padded material labelled as its own slice; synthetic smoke
  results explicitly barred from quotation.
- Receipts binding corpus, commit, versions, environment; losing results
  retained; crop results labelled non-extrapolable; "not SOTA" stated
  wherever the number appears.
- Licence conservatism on TAK/ALS/OptimFROG redistribution.

The problem is not honesty or rigour. It is **scope, currency, completeness,
and reproducibility by outsiders** — exactly the things a release claim is
judged on.

## 4. Adopted protocol: FlitzSound Public Benchmark Protocol v1 (decision)

Adopted by Muse under Greg's 2026-12-30 delegation. This replaces any
implied plan to headline the frozen-33 excerpt number at release. Freeze F2
still governs landing; this protocol executes after form-2 completes, and
its corpus/competitor preparation (manifests, scripts in scratch) may
proceed in parallel light tracks.

### 4.1 Estimands and strata (predeclared, no pooling)

- **Primary headline stratum:** full-length, native-PCM, stereo music,
  16-bit, 44.1/48 kHz. This is the CDDA-comparable claim.
- **Secondary strata, always separate:** 24-bit/44.1–48 kHz stereo;
  24-bit/88.2–96 kHz; 24-bit/176.4–192 kHz (if corpus supports ≥10
  independent performers, else diagnostic-only); mono; speech
  (LibriSpeech/VCTK-style, speaker-clustered); lossy-sourced decoded PCM
  (labelled); synthetic edge cases (pass/fail + bytes, never averaged into
  music); multichannel/DSD only if/when supported, else listed as
  unsupported.
- No pooled grand percentage across strata in any public material. A
  library-weighted composite is allowed only with declared target-library
  weights, alongside the strata.

### 4.2 Corpora

1. **Internal regression (existing):** frozen held-out 33 × 20 s. Keep for
   lane gating and continuity. Label: internal milestone, adaptive
   validation. Never a release headline.
2. **Public development benchmark:** corpus-449 **validation 87**, full
   tracks, licence manifest + SHA-256 per track published in-repo; audio
   fetched by script from pinned URLs (CC0/CC-BY only in the public tier).
   Used for protocol debugging, competitor runs, and speed work. Results
   labelled validation.
3. **Release confirmation (one shot):** corpus-449 **held-out 118**, full
   tracks, untouched until encoder, presets, competitors, settings,
   exclusions, and statistics are frozen and recorded. Evaluated once for
   the primary claim; any rerun after a code change is disclosed as a new
   evaluation. This is the only number that may headline a release.
4. **External reference (context, never pooled):** ktf rev.6 published
   results and Sac's README table, cited as other-corpus context. We do not
   claim ktf-corpus performance unless we obtain and run that material
   lawfully.
5. Edge-case suite: seeded synthetic set (silence, DC, sines/chirps, noise,
   impulses, anti-phase, identical channels, sparse-LSB/lossyWAV-like,
   wasted-bits, clipped, odd lengths, empty/1-sample) + FLAC decoder
   testbench-style correctness vectors. Reported separately.

Full-track feasibility on this VM/CI (decided, not aspirational): e8
full-track on 118 tracks is not feasible on the throttled VM alone
(11 min of excerpts already took ~10⁵ job-seconds under contention).
Therefore: (a) product presets are named **Fast / Balanced / Archival**
mapped to fixed efforts before the freeze; (b) Balanced is benchmarked on
*all* full tracks; (c) Archival is benchmarked on a predeclared stratified
subset of ≥24 full tracks (≥12 primary-stratum) using checkpoint/resume and
CI matrix sharding, with the subset rule frozen before any result is seen;
(d) excerpt results for Archival on the remainder are reported as excerpt
scope, never merged with full-track totals; (e) competitor archival
settings (Sac `--veryhigh`, OptimFROG max) follow the same subset rule.
CI runners are named hardware for speed; the VM is labelled throttled and
used for size (deterministic) and ratios only.

### 4.3 Competitors, versions, settings (pinned at freeze)

Run top-two settings where max≠smallest is documented; keep the smaller,
report both.

- FLAC 1.5.0 reference: `-5`, `-8`, `-8pe -P0` (padding policy stated).
- WavPack 5.9.0 reference: `-h`, `-hhx4`, `-hhx6` (not FFmpeg encoder).
- Monkey's Audio: exact current SDK pinned by version+SHA at freeze
  (13.74 at audit date): `-c3000`, `-c4000`, `-c5000`.
- OptimFROG 5.100: `--preset normal`, `high`, `max`. Local use only; no
  redistribution; notification email if ever bundled with open-source
  software.
- Sac: pinned commit (not version string), `--normal`, `--high` on all
  16-bit; `--veryhigh` on the Archival subset; `--best` only if subset
  budget allows, else explicitly listed as not run. 16-bit mono/stereo
  scope stated wherever Sac appears. Compiler/flags/CPU recorded (fp64).
- ALAC (refalac) and TTA: default/max as available, for completeness of the
  practical class.
- TAK `-p4e/-p4m` and MPEG-4 ALS (`-b -p -z3` and `-a -b -o1023`/`-7`):
  **decision — remain not downloaded** until author/licence terms are
  confirmed outside the package or written permission is obtained. Muse
  will seek that permission as a background track; until then every public
  comparison states "TAK and MPEG-4 ALS not run (licence terms
  unverified)" and no SOTA/best wording is used. Published ktf/Sac numbers
  for TAK/ALS may be cited as context, never pooled.
- FlitzSound: Fast/Balanced/Archival at the release-candidate commit,
  single-thread size; multithread size reported separately if it differs.

### 4.4 Metrics, speed, memory

Per stratum × codec × setting: total coded bytes; % of canonical PCM;
bits/sample/channel; paired % vs each competitor. Speed: encode and decode
wall + CPU time, ×realtime and MB/s, single-thread primary, multithread
secondary, median of ≥3 repeats on named CI hardware (CPU model, cores,
RAM, OS, compiler, SIMD), storage disclosed; peak RSS encode/decode
(`/usr/bin/time -v` or platform equivalent); decoder seek latency to first
sample and streaming/join behaviour stated; model/table bytes charged
(file-only and decoder-shipped accounting both stated if a trained model
ships). Tagless primary; one tagged+picture variant reported separately so
real-world overhead is visible.

### 4.5 Statistics

Primary: byte-weighted total saving vs each competitor, per stratum.
Secondary: geometric-mean paired ratio, median/IQR paired %, win/tie/loss,
worst regression with track named. Uncertainty: cluster bootstrap
(≥10,000 resamples, cluster = performer/album) 95% CI on the primary
statistic; sign/Wilcoxon as supplements. Multiplicity: Holm across the
confirmatory competitor family in the primary stratum; secondary strata
exploratory. Predeclare exclusions (none after seeing results), failure/
timeout handling (counted, never silently dropped), and the Archival subset
rule. Publish per-track CSV/JSON so every headline can be recomputed.

### 4.6 Reproducibility artefacts (release gate)

One-command benchmark script; corpus manifest with pinned URLs, licences,
canonical-PCM SHA-256, split assignments; competitor version/binary hashes
and exact command lines; raw per-track results; aggregation code;
environment record; format spec sufficient for an independent decoder;
conformance vectors incl. malformed inputs. Archive the release benchmark
bundle with a persistent identifier in addition to GitHub. If any element
is missing, the claim is downgraded to the scoped form in §5.

### 4.7 Release benchmark gate (all required)

1. Release-candidate commit frozen; headline numbers measured at that commit
   (no pre-h48-style stale pin).
2. Held-out 118 full-track primary stratum complete for Balanced;
   Archival subset complete; every file decode-verified.
3. Competitor set §4.3 complete or missing members disclosed with SOTA
   wording barred.
4. Speed/memory on named hardware; decode ≥ realtime on a named phone-class
   ARM target or the limitation stated in the headline scope.
5. Statistics §4.5 and artefacts §4.6 published with the claim.

## 5. Claims: what may / may not be said publicly today

### May say (scoped, with artefacts)

- "Research codec, format v0.1 not frozen; do not archive sole copies."
- "On our frozen internal held-out set of 33 × 20 s excerpts (22×16-bit,
  11×24-bit; performer-disjoint; licence-verified CC material), e8 at pin
  `2c671d4` (pre-h48) totalled 90,411,667 B: 5.36% smaller than FLAC-8
  (FFmpeg), 0.99% smaller than Monkey's Audio 13.61 `-c5000`, 1.15% larger
  than OptimFROG 5.100 `--preset max`; on the 16-bit slice 6.41% larger
  than Sac `--high` (0/22). Every file round-tripped to identical
  canonical-PCM SHA-256. Encoder is archival-slow; decode was 14.7–24.8×
  realtime on a throttled VM (2026-12-16 stack). TAK and MPEG-4 ALS were
  not run (licence terms unverified). This is an internal milestone, not a
  general benchmark."
- "Ahead of FLAC-8 and Monkey's `-c5000` on that set; behind OptimFROG max
  overall and Sac on 16-bit; not state of the art."
- AI/pool/component status by name with their measured negatives and gates.

### May not say

- "World's best / state-of-the-art lossless codec", "significantly
  surpasses FLAC and newer algorithms", "beats FLAC" unscoped, or any
  pooled claim implying CDDA/hi-res/multichannel generality.
- Any current-head ratio (unmeasured whole-file), h48 whole-file gain
  (leaf-bits only), e9/e10 full-track gain (crops only), or corpus-449
  performance (untrained/unrun).
- Speed claims on named hardware, phone/Windows realtime claims, GPU speed
  claims (Lavapipe = correctness only), or encode-speed comparisons from
  contended-VM wall times as if they were hardware numbers.
- "Archival-ready", "streaming/player-ready" as benchmark conclusions;
  format-stability or sole-copy-storage encouragement while v0.1 is
  unfrozen.
- Comparisons implying TAK/ALS/Sac-`--best`/WavPack-`-hhx6` were beaten or
  run when they were not; Squash-benchmark-based audio claims.

## 6. Bottom line for Greg's question

Are we using widely acceptable and realistic benchmarks? **Realistic: yes.
Widely acceptable: not yet.** Our internal discipline is stronger than most
published comparisons, but the headline evidence — 11 minutes of mixed-format
excerpts, stale pin, incomplete archival competitor set, contended-VM
speeds, no outsider-reproducible corpus — would not be accepted by the
Hydrogenaudio/ktf community as a public benchmark, and must not headline a
release. The fix is known and feasible: full tracks, stratified, current
competitors at documented settings, named-hardware speed/memory, paired
statistics with cluster intervals, reproducible artefacts, and one untouched
held-out confirmation. That protocol is adopted above (§4) and becomes a
release gate (§4.7).

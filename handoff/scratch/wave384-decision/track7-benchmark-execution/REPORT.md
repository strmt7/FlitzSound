# Track 7 — Benchmark execution engineering (wave384, 2026-12-30)

Scratch only. Nothing landed (freeze F2), no heavy encodes run, no held-out
audio/dumps read, nothing downloaded. Prototype:
`prototype/bench_public.py` (self-test PASS, see §7) and
`prototype/benchmark-workflow.yml` (CI sketch).

## 0. Decision summary

Adopt a **two-tier public benchmark**, executed primarily in GitHub Actions
CI, not on this VM:

- **Tier P (public, reproducible):** full tracks, CC0/CC-BY only, manifest
  with per-file licence ledger + SHA-256, fetched hash-pinned in CI.
  Anyone can rerun it. This is the only tier allowed to support public
  ratio/speed claims.
- **Tier L (local, recognised-but-restricted):** EBU SQAM and similar
  test-only material, run locally by an operator who downloaded it
  themselves; aggregates only, never redistributed, never fetched by CI.
  Supports "also measured on SQAM" statements, not headline claims.
- The existing frozen held-out 33×20 s remains an **internal** regression
  milestone. `docs/BENCHMARKS.md` rules 1–7 are already sound; what is
  missing is execution: full tracks, current competitor binaries (not
  ffmpeg's reimplementations), speed/RSS methodology, and CI sharding.

Why CI: public-repo standard runners give 4 CPU / 16 GB RAM / 14 GB SSD
with a 6 h job cap and free unlimited minutes on public repositories
(https://docs.github.com/en/actions/reference/runners/github-hosted-runners).
This VM (~1.5 shared CPUs, balloon-inflated, MemAvailable usually
0.5–1.2 GB) cannot produce fair speed numbers and barely produces ratio
numbers at max effort. CI runners are also shared/noisy — §5 handles that;
ratio (bytes) is environment-independent, speed is reported as
runner-labelled medians, never as absolute hardware claims.

## 1. Corpus acquisition and licence verification

### 1.1 What "recognised" corpora actually allow

| Corpus | Recognised? | Licence reality | Tier |
|---|---|---|---|
| Hydrogenaudio lossless comparison pool | Yes — HA wiki is the community reference; Martijn van Beurden's comparison (balanced pool, hi-res/multichannel sections, rev. 6 2023) is the most-cited modern study (https://wiki.hydrogenaudio.org/index.php?title=Lossless_comparison&diff=prev&oldid=37275) | Pool is commercial music; **no redistribution licence**. Cannot ship or fetch in CI. | L at best, and only if operator owns the discs; otherwise cite published numbers as context, clearly labelled not-ours |
| EBU SQAM (Tech 3253) | Yes — standard test material since 1988 | Download page: "not to use this material for commercial purposes other than as a R&D tool" (https://qc.ebu.io/testmaterials/523/); MPEG mirror: "used only for the testing and evaluation of sound systems… not… for any commercial application" (https://sound.media.mit.edu/resources/mpeg4/audio/sqam/). Redistribution not granted. | L |
| Squash Compression Corpus | Yes for general compression; **not an audio corpus** — mixed data types, per-file licence names | Per-file licences stated (rare and commendable) | Not applicable as music corpus; borrow its per-file-licence-ledger practice |
| Musopen public-domain recordings | Known, classical only | Per-item public domain / CC0 (e.g. Kickstarter recordings CC0 1.0); Musopen's own site content is copyrighted — verify **per item**, never blanket (https://commons.wikimedia.org/wiki/File:Mozart_-_Die_Zauberfl%C3%B6te,_K620_-_Overture_(Musopen_Symphony).flac) | P (classical slice) |
| LibriSpeech | Standard speech corpus | CC BY 4.0 | P (speech slice, labelled) |
| Free Music Archive | Large, genre-diverse | Per-track CC variants incl. NC/ND; metadata CC BY 4.0; **audio is predominantly MP3-sourced** (https://freemusicarchive.org/License_Guide, https://archives.ismir.net/ismir2017/paper/000075.pdf). Lossy-sourced audio is disqualifying for a lossless headline corpus. | Reject for headline; optional labelled lossy-source slice |
| Existing corpus-449 | Ours; licence-verified per item, 449 tracks, 261 performers, splits 244/87/118 | Already verified; audio not committed | Source pool for Tier P selection (below) |

### 1.2 Tier P construction (decision)

Build Tier P as a **frozen selection of 60 full tracks** drawn from
already licence-verified material plus Musopen/LibriSpeech slices:

- 40 music tracks from corpus-449's **validation** split only (never
  held-out 118 — that stays sealed for AI/generalisation; never train 244
  for public claims, to avoid "tuned on the benchmark" criticism), filtered
  to CC0/CC-BY items whose licence permits redistribution, stratified by
  genre/depth/rate: target 20× 16-bit/44.1–48 kHz, 20× 24-bit/48–96 kHz.
  If validation CC0/CC-BY count is insufficient, top up from Musopen CC0
  classical and newly verified CC-BY Bandcamp/Jamendo FLAC releases using
  the existing corpus licence-verification procedure — same bar as
  corpus-449 (reject NC/ND/SA, MP3-only, float, upsampled/padded unless
  labelled slice).
- 10 speech (LibriSpeech CC BY 4.0, full chapters trimmed to track-length
  files at natural boundaries), 10 classical (Musopen CC0).
- Full tracks only. No excerpts. Duration target 3–6 min each; total
  ≈ 4–5 h audio, ≈ 3–4 GB WAV. That fits CI cache/artefact limits if
  fetched per-shard (14 GB SSD); do not cache the whole corpus in every job.
- Manifest `bench/corpus-public.json`: per track `id, source_url, sha256
  (of distributed file), pcm_sha256, licence (SPDX), licence_url,
  attribution, cluster (album/performer), slice, channels, rate, bits,
  frames`. Harness **fails closed** if licence ∉ {CC0-1.0, CC-BY-3.0/4.0,
  public-domain} unless `non_redistributable: true` (Tier L), if hash
  mismatches, or if attribution missing for CC-BY. Prototype implements
  this (`load_manifest`).
- Freeze rule: once published, Tier P v1 never changes. Additions become
  v2 with both reported during transition. Presets frozen before first run.

## 2. Competitor matrix: versions, settings, licences

Pin **artefacts by SHA-256**, not version labels (Monkey's program vs SDK
numbering already diverges in our own notes). At pin time, record official
download URL, archive hash, binary hash, `--version` output verbatim, and
the licence text hash. Re-verify licence from the pinned artefact itself.

| Codec | Setting (headline / max) | Licence (verified 2026-12-30) | CI class |
|---|---|---|---|
| FLAC 1.5.0 | `-5` default-class, `-8` max; also `--lax` off, no seektable games — stock file | Tools GPL, libFLAC Xiph BSD; source+binary freely available (https://xiph.org/flac/download.html, https://www.xiph.org/downloads/) | redistributable; build from pinned tarball in CI |
| WavPack 5.9.0 | default, `-hx` max (pure lossless, no hybrid correction file) | BSD-3-Clause (https://github.com/dbry/WavPack) | redistributable; build from pinned source |
| Monkey's Audio (current SDK) | `-c2000` normal, `-c5000` insane | Switched to BSD-3-Clause at 10.18 (2023) per project history; **verify licence file inside pinned SDK before CI use** — older SDK terms were restrictive (https://en.wikipedia.org/wiki/Monkey's_Audio) | fetch-at-runtime until licence file verified, then redistributable |
| OptimFROG 5.100 | `--mode normal`, `--mode max` | Proprietary freeware: free for personal/non-commercial/commercial use; redistribution only unmodified under original name; bundling encoder with other software requires author notification email (http://losslessaudio.org/License.php) | fetch-at-runtime: CI downloads unmodified release package from official site, hash-pinned; never vendor. Send notification email if ever bundled with FlitzSound |
| Sac v0.7.18 (pin exact release) | default, `--high` | MIT (added v0.7.11) (https://github.com/slmdev/sac/releases/tag/v0.7.11) | redistributable; build from pinned tag. Note: 16-bit/stereo limits — report N/A slices explicitly, never extrapolate |
| TAK 2.3.x | `-p2`, `-p4` | Closed-source freeware; no official licence text located from primary source (secondary: "free for non-commercial use", https://fileformats.archiveteam.org/wiki/TAK). **Unverified ⇒ manual-only.** | manual-only: operator-supplied binary locally (Wine/Windows), hash+version recorded, row labelled "local, not CI-reproducible". Never downloaded by CI, never vendored |
| MPEG-4 ALS (RM23) | default, max (`-7` class settings per RM docs at pin time) | ISO/IEC reference software: free licence for use in products claiming conformance, patent warning, copyright not released for non-conforming products (https://sound.media.mit.edu/resources/mpeg4/audio/ftp/, https://cdn.standards.iteh.ai/samples/43465/bc7a5bd6294a4e13bb440123471be78f/ISO-IEC-14496-5-2001-Amd-10-2007.pdf) | manual-only: same treatment as TAK. FFmpeg ALS **decoder** exists (LGPL) for verification; no open encoder |
| ALAC / TTA | stock | via FFmpeg (LGPL/GPL depending build) | Optional context rows only; ffmpeg reimplementations must be labelled "FFmpeg x.y", never presented as reference encoders. Current `tools/benchmark.py` does this labelling — keep it, but headline rows must be reference binaries |

FlitzSound rows: **default effort** (whatever ships as default — headline,
speed-comparable) and **max effort** (archival, ratio-comparable), plus
decode. If default effort is not yet a product decision, that decision is
a release blocker for benchmark purposes: benchmarks need a default.

Effort-matching rule: never compare FlitzSound max vs FLAC default in a
headline. Tables are grouped by class (default-class, max-class) with
encode ×realtime printed in the same table as bytes.

## 3. Harness design

Prototype `bench_public.py` implements the core; landing task wires
`plan/run/fetch-competitors/aggregate` subcommands. Key properties:

1. **Canonical input:** decode each distributed file to WAV once
   (ffmpeg, pinned), verify PCM SHA-256 against manifest, encode from
   that WAV for every codec. Tags/art stripped for headline rows;
   whole-file-with-tags reported separately if at all (BENCHMARKS.md
   rule 2). Complete encoded file bytes counted, always.
2. **Verification:** every decode hashed (canonical PCM SHA-256) and
   compared. Failure ⇒ row retained as FAILED with stderr tail; aggregate
   **fails** if any planned row is missing. No silent drops — this is the
   single most credibility-critical property.
3. **Registry-driven codecs:** argv templates, version probe, licence
   class (§2). `manual-only` codecs are absent in CI by design and appear
   as NOT RUN with reason.
4. **Repeats:** 3 encodes/decodes per (codec, track) for speed; size from
   first verified run (sizes must be identical across repeats — assert;
   nondeterministic size is itself a reported finding). Order interleaved
   ABBA across codecs per track to cancel thermal/cache drift.
5. **Sharding:** plan step estimates per-shard minutes from duration ×
   codec speed class, caps shards at ~240 min, matrix ≤ 256 jobs.
   Each shard uploads JSONL; aggregate merges. Checkpoint = artefact per
   shard; rerun only failed shards.
6. **Results schema (JSONL, one row per codec×track):**
   `{schema, run_id, codec, codec_version, binary_sha256, argv, track_id,
   cluster, slice, pcm_bytes, encoded_bytes, pct_of_pcm, encode_s[3],
   decode_s[3], encode_xrt_median, decode_xrt_median, peak_rss_kib,
   verified_lossless, errors[], runner_label, cpu_model, threads}`.
7. **Reproducibility manifest:** corpus manifest hash, FlitzSound commit,
   compiler+flags, competitor binary hashes + official URLs + licence
   text hashes, runner image version, kernel, CPU model, env vars that
   affect threading. Published alongside results; results without it are
   not quotable.

## 4. Speed and memory methodology (fair on shared runners)

- Headline speed: **single-threaded** (`taskset -c 0`, `OMP_NUM_THREADS=1`
  etc. per codec), median of 3, ×realtime. Native-multithread rows are
  separate and labelled with thread count. GPU rows only with named
  physical GPU — none in standard CI, so no GPU benchmark claims from CI.
- Peak RSS: `os.wait4` rusage `ru_maxrss` of the exact child (prototype
  implements; `RUSAGE_CHILDREN` delta is wrong under parallelism).
  On Windows/manual rows use Job Object peak working set; label method.
- Cache state: inputs on local SSD/tmpfs, one warmup decode of input
  before timing (page cache warm for all codecs equally); encoded output
  to tmpfs where size permits to avoid disk variance, else SSD, recorded.
- Noise control: ABBA interleaving, median not mean, report IQR; if
  encode IQR/median > 15% the speed row is flagged noisy and rerun once.
  CI speed numbers are **comparative within the run**, never absolute
  product claims; absolute speed claims require named bare-metal hardware
  (Greg's fast machine later, same harness, `runner_label: bare-metal`).
- This VM: ratio-only spot checks at default effort on single tracks;
  no speed/RSS publication from the VM (balloon + shared CPU invalidate).

## 5. Statistics and reporting

- **Primary:** byte-weighted total per slice and overall, % vs FLAC-8
  (max class) and vs FLAC-5 (default class), sign convention per
  BENCHMARKS.md.
- **Secondary:** per-track paired ratios — geometric mean with
  **cluster-bootstrap 95% CI** (cluster = album/performer, 2000 resamples,
  fixed seed; prototype implements), median ratio, win/tie/loss counts,
  worst-case track named. No grand average without slices
  (16-bit / 24-bit / speech / classical separately, always).
- No significance theatre: CIs describe corpus sampling uncertainty, not
  codec superiority in general; wording template: "on Tier P v1 (60 full
  tracks, list+hashes), X was A% smaller than Y in total bytes
  (geomean ratio r, 95% CI […], wins w/60, worst track +z%)."
- Publish: results JSONL, manifest, harness source, CI run URL, and a
  rendered table. Negative slices in the same table, same font size.

## 6. Feasibility and cost

- **CI (public repo):** free, 4 CPU/16 GB/14 GB SSD per job, 6 h cap,
  ≤256 matrix jobs, ~20 concurrent on free plan. Corpus fetch 3–4 GB per
  shard is the main cost — mitigate by per-shard track subsets (fetch only
  shard's tracks) + actions/cache keyed by manifest hash.
- **Time estimate (order of magnitude, to be calibrated by a 3-track
  pilot):** competitor max-class encodes of 4–5 h audio: minutes to ~1 h
  total across shards. FlitzSound default effort: unknown until default
  is decided — pilot must measure. FlitzSound max effort: archival-slow
  (held-out 33×20 s took days on this VM; CI is ~3–5× faster per core and
  parallel across shards, but 60 full tracks ≈ 16× the audio of the
  33-excerpt set). Budget max-class FlitzSound as the long pole: shard by
  single track, cap shard 240 min, expect wall-clock hours, not days,
  with 20-way parallelism — **pilot first**: 3 tracks × all codecs,
  extrapolate, then freeze shard sizing. If max effort cannot finish
  60 tracks within a 35-day workflow window at acceptable shard count,
  reduce max-class corpus to a frozen 20-track subset and say so —
  never silently drop slow tracks.
- **VM:** pilot/ratio spot-checks only. Disk fine (106 GB free), RAM/CPU
  disqualify speed work.
- **Manual rows (TAK/ALS):** operator time on Windows/Wine, same harness,
  results merged with `runner_label: manual` and excluded from CI
  reproducibility claim.

## 7. Prototype evidence

`prototype/bench_public.py --self-test` PASS (2026-12-30, this VM):
fake-codec (`cp`) round-trip on synthetic WAV verified bit-exact,
wait4 peak-RSS captured, ×realtime computed, paired stats + cluster
bootstrap produced sane output on a 3-row fixture. This proves plumbing,
schema and stats only — no codec, corpus or speed claim. Existing
`tools/benchmark.py` remains the internal tool; gaps it has that the
prototype closes: ffmpeg-only competitors, no RSS, no repeats/medians,
no licence ledger, no cluster stats, no sharding, no repro manifest.

## 8. Execution plan (post-freeze, in order)

1. Decide FlitzSound default effort (release decision, Track 2 input).
2. Freeze Tier P v1 manifest (60 tracks, licence ledger) — reuse
   corpus-449 validation CC0/CC-BY subset + Musopen/LibriSpeech.
3. Pin competitor artefacts (URLs+hashes+licence texts); verify Monkey's
   BSD-3 in pinned SDK; send OptimFROG notification only if bundling.
4. Land harness (`tools/bench_public.py`) + workflow; pilot 3 tracks in
   CI; calibrate shard sizing and max-effort budget.
5. Full Tier P run in CI; manual TAK/ALS rows locally; SQAM Tier L run.
6. Publish results + manifest + JSONL; update BENCHMARKS.md headline to
   Tier P; demote 33-excerpt numbers to internal-history section.
7. Rerun Tier P at every release candidate; corpus version bumps only
   with both-version reporting.

Risks: max-effort runtime (mitigated by pilot+sharding+subset rule);
competitor download URL rot (hash-pin + cache; licence class prevents
vendoring fixes for OptimFROG — accept and record); corpus licence
challenge (per-file ledger + attribution + takedown = corpus v2);
CI speed noise (comparative-only wording).

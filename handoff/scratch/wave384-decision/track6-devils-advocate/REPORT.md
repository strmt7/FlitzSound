# Track 6 — Devil's advocate / external reviewer

Date: 2026-12-30. Head reviewed: `feda993` (README, BENCHMARKS, COMPETITORS,
ROADMAP, FORMAT head). No code landed/edited, no competitor binary downloaded,
no held-out audio read. External sources accessed 2026-12-30, listed at end.

## Verdict in one paragraph

If FlitzSound were announced tomorrow **with the README as written**, a
Hydrogenaudio/Squash/HN sceptic would find it unusually honest — the README
itself says "not SOTA", names the codecs still ahead, discloses archival-slow
encoding, untested players and an unfrozen 0.1 format. That honesty is the
project's biggest credibility asset and must not be traded away. If it were
announced with the *goal* language ("world's best", "super intuitive, super
elegant", AI/pooled/GPU framing) as if achieved, it would be dismantled in
one thread: on the project's own frozen corpus it loses to a 2016 closed
binary (OptimFROG max, +1.15% overall) and loses badly on 16-bit to an
open research codec (Sac `--high`, +6.41% on the 16-bit slice, 0/22 tracks),
while encoding roughly two orders of magnitude slower than Monkey's Audio
and decoding at 15–25× realtime on a throttled VM versus FLAC/TAK-class
hundreds×. The defensible announcement today is a **research-grade,
pre-release codec that beats FLAC-8 and Monkey's `-c5000` on one frozen
excerpt corpus at archival effort** — nothing stronger survives contact
with the numbers already in the repo.

## The actual 2025–2026 landscape (what a sceptic will compare against)

| Codec | State in 2025–26 | Ratio position | Speed / licence notes |
|---|---|---|---|
| **Sac** (slmdev) | Actively developed research codec, MIT; release v0.7.18 (2025-04), master moving. 1–16-bit mono/stereo only, fp64 platform sensitivity, author warns testing-only. | Best known on 16-bit stereo. Author corpus: `--best` 8.303 bits/sample vs OptimFROG max 8.493, ALS RM23 8.718, Monkey's `-c5000` 8.817, FLAC `-8pe` 9.330. Hydrogenaudio thread title itself: "state-of-the-art lossless audio compression". | `--best` encode ~4.6 h for 16 files/51 MB (i7-13700H); `--normal` already beats everything else per author, ~3× slower encode than OFR max. Decode slow. |
| **OptimFROG 5.100** | Unchanged since 2016-09-02, closed binary, free use, redistribution restricted. | Still the general-purpose ratio champion at `--preset max` in ktf/van Beurden revision 6 and HA table (54.6% vs FLAC 57.0% at defaults, older corpus). Supports float, hybrid. | Slow encode, very slow decode; no third-party decoder; no hardware support. |
| **Monkey's Audio** | Very actively versioned (SDK 13.73/13.74 by Dec 2026 in package records); BSD-3-Clause since 10.18 (2023-08); CLI single-file multithreading since v11 (2025); 32-bit int/float, multichannel, >4 GiB. | ~55.1% in HA default table; `-c5000` is the practical high-ratio point FlitzSound e8 beats by 0.99% on held-out 33. | Fast encode for its ratio; decode slow-ish; real ecosystem (foobar2000, JRiver, FiiO DAPs). |
| **TAK 2.3.3** | Closed freeware, Windows/Wine, unchanged since 2022; FFmpeg decodes it. | Monkey's-High/OptimFROG-Normal class ratio (≈56.0% HA table) with decode second only to FLAC (1/7–1/10 CPU of Monkey's/OFR per HA wiki, ktf rev 6). | The Pareto-frontier codec: most users' rational choice if ratio+speed both matter. **Unmeasured by FlitzSound.** |
| **MPEG-4 ALS RM23** | Reference software unmaintained since 2009; ISO conforming-product licence + unresolved patent warning. | Between OFR and Monkey's in Sac's table (8.718 bps); ktf includes it. | Nobody ships it; measuring it is for completeness, not market relevance. **Unmeasured by FlitzSound.** |
| **FLAC 1.5.0** | Released 2025-02-11: multithreaded encoding, chained Ogg decode; format now RFC 9639 (Dec 2024). | Ratio baseline everyone beats; `-8pe`/lax/blocksize tuning squeezes more than stock `-8`. | Very fast both ways, hardware everywhere, BSD/GPL, the compatibility king. |
| **WavPack 5.8/5.9** | 5.8.0 Jan 2025 (multicore CLI by default, new DNS), 5.9.0 Jan 2026. BSD. | ≈FLAC ratio at defaults (57.1%), better at `-hh -x4`; hybrid/lossy, DSD, multichannel, float. | Fast, feature-complete, the archivist's alternative. |
| **Neural/LM research** | Long et al., arXiv:2603.08683 (Interspeech 2026): LM lossless beats FLAC, SOTA at 8/16-bit in their setup, gains shrink sharply at 24-bit; bit depth is the limiter. Lossy neural codecs (EnCodec etc.) are a different game and irrelevant to bit-exact claims. | No deployable neural lossless codec beats Sac/OFR on CD audio at sane decode cost. | Decode cost is the wall — exactly FlitzSound's MACs/sample constraint. |
| New entrants | Hobby/research projects (e.g. 8Z-AC/avFLAC-style FLAC-format optimisers) claim clip-level wins over OFR on tiny corpora — the community discounts these precisely because of corpus size, which is the standard FlitzSound will be held to. | — | — |

Takeaway: the frontier did not stand still in a way that helps us. FLAC and
WavPack got multithreading, Monkey's got BSD + multithreading + float, Sac
kept improving on 16-bit. "Beats FLAC" in 2026 is table stakes; the ratio
crown is Sac (16-bit) / OptimFROG (general), and the *usable* crown is TAK.

## The attack, point by point

### 1. Benchmark corpus — the weakest flank
- **33 excerpts × 20 s is not a widely acceptable benchmark.** ktf revision 6
  uses 64 full CDDA sources plus separate hi-res/multichannel sets, every
  preset of every codec, per-source unweighted averages, named hardware
  (Win11, i3-10100T), MD5-verified, scripts published. HA's table, Sac's
  16-file corpus and van Beurden are the reference points people quote.
  FlitzSound's headline rests on 11 minutes of audio.
- **Excerpts, fixed offset.** 20 s from 0:30 systematically misses intros,
  silences, fades, applause, track-boundary effects — exactly where
  long-frame/section lanes and wasted-bits behave differently on full
  tracks. The repo itself proves excerpt≠full-track: e8 is −20.57% vs
  FLAC-8 on 0.35 s crops but −5.36% on 20 s excerpts at the same pin.
  A sceptic extrapolates that curve and asks what full albums give.
  Nobody knows, because **no full-track held-out measurement exists**.
- **Corpus composition.** Licence-verified CC0/CC-BY catalogue material is
  admirable and necessary, but it skews classical, historical transfers,
  Jamendo indie and piano; modern commercial pop/rock/metal production,
  loudness-war masters, electronic/EDM, jazz trio, speech/podcast,
  multichannel, float and DSD are thin or absent. Sac/OFR gaps are
  genre-dependent (OFR "exceptionally well on diffuse sources", ktf);
  a corpus where FlitzSound wins 33/33 vs FLAC-8 invites the
  cherry-picking accusation even though splits were performer-disjoint.
- **Held-out is burned.** The same 33 excerpts have been re-measured after
  every lane for two weeks and used to accept/reject design decisions.
  That is adaptive analysis: the set is now a development set with a
  held-out label. Performer-disjointness does not fix selection-on-results.
  The 118-track corpus-449 heldout split exists but has never been run;
  until a *fresh, untouched* set is measured once with frozen settings,
  generalisation claims are unproven.
- **Not reproducible by an outsider.** Audio is not committed (correctly,
  for licensing), manifests pin URLs+hashes, but downloads rot, some
  sources are historical transfers with murky provenance chains, and there
  is no one-command script that fetches corpus + competitor encoders and
  reproduces the headline table. Receipts exist for one matched run
  (2026-12-15 JSON); the cumulative 90,411,667 B total's per-file receipt
  trail is spread across wave audits. HN will ask "can I run this?" and
  the honest answer today is "not easily, and not the competitors".

### 2. Competitor settings — asymmetric in our favour
- FLAC via **FFmpeg `-8`**, not reference FLAC 1.5.0 `-8pe -P0`, lax mode,
  or blocksize-tuned encodes (Sac's own table uses `-8pe`; HA threads show
  FLAC with small blocks beating Sac/OFR on pathological material).
- WavPack via FFmpeg level 5, not native `-hh -x4` (its ratio point).
- Monkey's **13.61**, not current 13.73+; `-c5000` only, no multithreaded
  wall-time comparison (v11+ CLI threads a single file).
- Sac **`--high`**, not `--veryhigh/--extrahigh/--best`, and a master
  commit, not the v0.7.18 release. Even so it wins 22/22 on 16-bit.
  Quoting "behind Sac" without "and we didn't run its best modes" will be
  read as soft-pedalling; quoting the gap at `--best` would be worse.
- OptimFROG `--preset max` but not `--experimental`/advanced options.
- **TAK and ALS missing.** The licence caution is principled and documented
  (COMPETITORS.md is genuinely good), but externally it reads as: "the
  codec most likely to dominate you on the Pareto frontier (TAK) is the
  one you haven't measured." TAK decode speed alone reframes the product:
  near-FLAC decode at Monkey's-High ratio vs FlitzSound e8's hours-long
  encode and ~15–25× decode. ALS matters less (dead ecosystem) but its
  absence breaks any "beat all newer codecs" sentence.
- Effort asymmetry: headline e8 is **not the default** (default e6, which
  historically lost to Monkey's `-c5000` total) and e9/e10 full-excerpt
  ratios are unmeasured (crops only). A user downloading the CLI gets e6.

### 3. Speed — disqualifying for general use, unmeasured properly
- Encode: ~330× Monkey's `-c5000` wall time in the matched run (contention
  caveats noted in-repo, but order of magnitude is the story). Extrapolated,
  an album at e8 is an overnight job. Sac `--best` is also absurd, but Sac
  never claimed to be a product; FlitzSound ships players.
- Decode 24.8×/14.7× realtime (pop/Haydn e6, throttled VM, parallel frames)
  vs HA "very fast" = >300×. On a phone that is battery, heat, seek latency
  and gapless risk. No named-hardware numbers exist for any platform —
  every speed figure is "throttled VM, ratios only", which a reviewer
  cannot compare against ktf's named-machine tables.
- No Pareto curve: one archival point (e8) plus e5/e6 fragments. The
  community judges codecs as curves (size vs encode/decode time, all
  presets). FlitzSound currently presents a point, at the extreme end.

### 4. Format novelty and adoptability
- Technically it is a **portfolio of known techniques** — OLS/autocorrelation
  LPC, NLMS/sign-sign cascades, cross-channel FIR, bitplane context coding
  with SSE/mixers — recognisably the Sac/OFR lineage, competently combined
  with exact-size admission. That is engineering, not a new primitive, and
  the measured result (behind OFR/Sac) matches that assessment. Claims of
  architectural breakthrough would not survive a codec-design read.
- Complexity vs FLAC: huge decoder surface (many predictor kinds, section
  history, synth programs, mode-3 bundles, forms refused by current
  decoders), no subset/profile concept, no in-band table version for the
  h48 change, streaming files lack PCM hash and seek table. Every lane is
  attack surface; fuzzing so far is smoke-scale (20k mutations) versus
  FLAC's decades + OSS-Fuzz. A security-minded reviewer will say so.
- **Format 0.1, may break**: files written today may be unreadable by 1.0.
  No archivist touches that; announcing a "format" before freeze invites
  the correct response "come back at 1.0 with conformance vectors".
  (Conformance set exists but is small; pydecoder parity is a real asset.)
- **AGPL-3.0-or-later** for codec+players: kills embedding in foobar2000
  components, commercial players, most mobile apps, and any FFmpeg
  inclusion path (which is how formats actually spread — TAK/APE/ALS are
  all FFmpeg-decodable). FLAC/WavPack/Monkey's/Sac are BSD/MIT. Without a
  permissive reference decoder, adoption ceiling is "the author's own
  players". This is a decision, not a defect — but it must be owned in
  the announcement, not discovered in the LICENSE file.
- `.fls` collides with **FL Studio project files** in the wild; file
  association and search results will be a mess. Minor, but HN will find it.
- Missing table stakes a reviewer will enumerate: multichannel, 32-bit
  float, WAVE-chunk restore, ReplayGain/tag standard story, cue sheets,
  error resilience/resync behaviour on corruption (fail-closed is good for
  integrity, bad for "play the damaged file"), seeking in streaming files.

### 5. AI, pooled, GPU claims — currently liabilities if foregrounded
- "AI": integrated gain is a trained correction table + h48 MLP union at
  −0.32% **leaf-admission bits on crops, whole-file unmeasured**; h64
  failed its gate; corpus-449 (449 tracks) has **no trained model**.
  Calling this an AI codec next to arXiv:2603.08683 invites ridicule;
  calling it "small trained context models, measured honestly, mostly
  negative results" earns respect. Internal findings (non-causal feature
  in a screening tool, leakage paths in training tools, all scratch-fixed)
  mean any future AI claim needs the guarded heldout-118 protocol exactly
  as pre-registered — one shot, no re-runs.
- "Pooled/library compression": **closed negative at scale** (N=50–141,
  charged negative). Any announcement copy hinting at pool gains would be
  false. The honest sentence is a strength: tested, killed, numbers kept.
- "GPU acceleration": Vulkan encoder-search ranking, Lavapipe-verified in
  CI, **no physical-GPU measurement on any platform**, decode never GPU.
  Foregrounding GPU in a headline today is vapour; one line in features
  with the caveat is fine.

### 6. Player claims
- Compile/CI-verified only; **no real Android device, USB DAC, or Windows 11
  runtime verification**; unsigned AAB/MSIX; no store presence; WASAPI
  exclusive is probe-only; bit-perfect labelling has known audit findings
  (routing unverified, false "converting" on format-changing gapless);
  queue persistence/seek defects found in static audits; common-format
  support is OS-decoder-dependent with FFmpeg not bundled (Android WMA
  absent, extension sets diverge 17 vs 10); a 158-patch uncompiled scratch
  queue sits behind the freeze. "Super intuitive, super elegant" is
  unfalsifiable marketing until a human runs it on hardware and screenshots/
  video exist. The README's current caveats are exactly right; any launch
  post must keep them verbatim.

### 7. What is genuinely strong (lead with this)
- Measurement discipline most hobby codecs lack: complete-byte accounting,
  decode SHA-256 verification per file/codec, frozen performer-disjoint
  splits, retained losses, sign conventions, scope notes, "not SOTA" in
  the README. This is Squash/HA-grade hygiene and reviewers notice.
- Beating Monkey's `-c5000` total (28/33) and FLAC-8 33/33 at e8, even on
  excerpts, is a real result — Monkey's-class ratio from a two-week-old
  open codebase is not nothing.
- Integer-only deterministic decode, CRC-32C/frame, PCM SHA-256,
  verify-by-readback encode, independent Python decoder from the spec,
  conformance vectors, C ABI, streaming+seek APIs, checkpoint/resume
  byte-identical encodes. The engineering substrate is serious.
- Licence-verified corpus with provenance ledger and rejected-material
  notes — better practice than most published comparisons.

## Are the benchmarks "widely acceptable and realistic"? (Greg's question)

**Methodology: yes. Corpus and coverage: no, not yet.**
The rules in BENCHMARKS.md (identical PCM, count every byte, paired stats,
per-slice, frozen presets, receipts, retain losses) are exactly what HA/ktf
reviewers demand. But the *evidence base* — 33×20 s CC-catalogue excerpts,
reused for development, FFmpeg FLAC/WavPack baselines, no TAK/ALS, Sac not
at best modes, no full tracks, no named hardware, no Pareto curve, no
outsider-reproducible run — would not be accepted as a general ratio claim
by Hydrogenaudio, Squash, or any codec author. It is a credible internal
development benchmark and a promising pilot result. Widely acceptable
requires, at minimum: full tracks; ≥60 diverse sources incl. modern
commercial-style production (or a public standard set plus the CC corpus);
CDDA and hi-res reported separately; all presets as a size/speed Pareto
curve on named hardware; reference FLAC `-8pe`, native WavPack `-hh -x4`,
current Monkey's, Sac release at `--normal/--high/--best` (16-bit slice),
OptimFROG max+experimental, TAK (licence resolved) and ALS (or an explicit
"not measured, here is why" that survives scrutiny); one untouched
held-out set measured once; and a published reproduction script/receipts.

## Credible claim set (defensible tomorrow, verbatim-safe)

1. "FlitzSound is a pre-release (format 0.1, may change) lossless codec and
   basic Windows 11/Android players, AGPL-3.0-or-later. No release yet."
2. "On a frozen set of 33 licence-verified 20-second excerpts (22×16-bit,
   11×24-bit, performer-disjoint held-out split), effort 8 encoded to
   90,411,667 bytes total: 5.36% smaller than FFmpeg FLAC-8 (33/33 tracks)
   and 0.99% smaller than Monkey's Audio 13.61 `-c5000` (28/33), complete
   file bytes, every decode verified bit-exact by PCM SHA-256."
3. "It is **not** state of the art: OptimFROG 5.100 `--preset max` is 1.15%
   smaller overall on the same excerpts, and Sac `--high` is 6.41% smaller
   on the 16-bit slice (22/22). TAK and MPEG-4 ALS are unmeasured for
   documented licence reasons."
4. "Encoding at high effort is archival-slow (orders of magnitude slower
   than Monkey's); decoding measured 15–25× realtime on a throttled VM.
   No named-hardware speed claims yet."
5. "Small trained context models contribute a measured fraction of a
   percent (leaf-bit scope, whole-file unmeasured); a 449-track
   licence-verified corpus exists but no corpus-449 model is trained.
   Pooled/library compression was tested to N=141 and closed negative."
6. "Players play `.fls` and OS-supported formats at a basic level,
   compile/CI-verified only, unsigned, not yet verified on real hardware;
   no bit-perfect or WASAPI-exclusive claim is made."
7. "GPU support is optional encoder-search ranking, correctness-verified
   on software Vulkan; no physical-GPU speed claim."

Anything beyond this — "world's best", "best-in-class", "AI-powered",
"GPU-accelerated", "elegant player" as achievement rather than goal —
is currently indefensible and will damage the credibility the honest
numbers earned.

## What must be true before "best-in-class" language is defensible

All of, not some of:
1. **Ratio**: beat OptimFROG max *and* Sac (16-bit slice, release build,
   `--high` minimum, `--best` on a subset) *and* TAK/ALS or a publicly
   accepted reason they don't count — on full tracks, diverse corpus
   (≥60 sources, CDDA + hi-res separate), untouched held-out, frozen
   settings, complete bytes, verified decodes, published receipts and a
   reproduction path an outsider can actually run.
2. **Speed honesty**: full Pareto curve on named hardware (desktop + phone),
   encode/decode ×realtime per preset vs FLAC/TAK/Monkey's/OFR/Sac;
   decode fast enough for phone playback with margin, measured on device.
3. **Format freeze**: 1.0 spec, conformance suite, decoder-leniency rules,
   in-band versioning for tables, independent decoder(s), fuzzing at
   OSS-Fuzz scale, corruption behaviour specified and tested.
4. **Adoptability decision**: permissive reference decoder (or an explicit,
   owned AGPL-only stance), FFmpeg/foobar-style integration path or an
   honest statement there is none, multichannel/float/tagging story.
5. **Players on hardware**: signed builds, real-device verification
   (Android DAC bit-perfect path, Windows WASAPI exclusive or drop the
   claim), gapless/queue persistence tested, screenshots/video, store or
   direct-download distribution that a user can install without warnings.
6. **AI/pool/GPU**: only claims with whole-file, held-out, one-shot
   measurements; pooled stays dead unless new evidence revives it;
   GPU numbers from physical GPUs or silence.

Until then the correct positioning is: **"an honest, fast-moving research
codec already at Monkey's-class ratio, chasing Sac/OptimFROG, with the
receipts published"** — which, in this community, is a compliment.

## Sources (accessed 2026-12-30)

- Hydrogenaudio lossless comparison wiki (HA table, TAK/OFR notes):
  https://wiki.hydrogenaudio.org/index.php?title=Lossless_comparison&direction=next&oldid=26835
- ktf/van Beurden lossless comparison revision 6 (method, corpora):
  http://www.audiograaf.nl/losslesstest/Lossless%20audio%20codec%20comparison%20-%20revision%206%20-%20main.html
  and revision 5 CDDA/hi-res pages via audiograaf.nl.
- Sac Hydrogenaudio thread ("state-of-the-art", speed discussion):
  https://hydrogenaudio.org/index.php/topic,127096.msg1056330.html
  (author corpus numbers also in repo docs/COMPETITORS.md, Sac README v0.7.18).
- FLAC 1.5.0 release/changelog (2025-02-11, multithreading, RFC 9639):
  https://github.com/xiph/flac/releases/tag/1.5.0 ·
  https://xiph.org/flac/changelog.html
- WavPack changelog (5.8.0 Jan 2025, 5.9.0 Jan 2026):
  https://www.wavpack.com/changelog.txt
- Monkey's Audio (BSD since 10.18, v11 multithreading, current SDK):
  https://en.wikipedia.org/wiki/Monkey's_Audio ·
  https://wiki.hydrogenaudio.org/index.php?title=Monkey%27s_Audio&diff=cur&oldid=202 ·
  https://www.freshports.org/audio/mac/
- Neural/LM lossless: Long, Novack, Donahue, arXiv:2603.08683:
  https://arxiv.org/abs/2603.08683
- Repo: README.md, docs/BENCHMARKS.md, docs/COMPETITORS.md,
  docs/ROADMAP.md, docs/FORMAT.md at `feda993`.

# Competitor head-to-head: availability, licences, plan

Researched 2026-12-15. Purpose: a matched comparison against TAK,
Monkey's Audio, OptimFROG, Sac and MPEG-4 ALS under the rules in
docs/BENCHMARKS.md (identical PCM, complete bytes, verified decode,
exact versions/commands). Nothing with an unclear licence was
downloaded for this note; blockers are stated plainly.

VM state at research time: Ubuntu 24.04 x86_64. None of
`wine`, `mac`, `ofr`, `takc`, `sac`, `mp4alsRM23` is installed.
FFmpeg is present and **decodes** TAK, APE (Monkey's) and ALS
(`ffmpeg -codecs`: `tak`, `ape`, `mp4als` decode-only), which gives
an independent verification path for those three. Wine 9.0 is
available from the Ubuntu archive (`apt-cache policy wine`:
candidate 9.0~repack-4build3) but not installed.

## Summary

| Codec | Latest known | Linux encoder route | Licence for benchmark use | Blocker |
| --- | --- | --- | --- | --- |
| Monkey's Audio | 13.61 SDK | Build `mac` from official SDK source | 3-Clause BSD (official page) | Build effort only |
| Sac | v0.7.18 release; master active | Build from GitHub source | MIT | 1–16-bit mono/stereo only; fp64 platform sensitivity |
| OptimFROG | 5.100 (2016-09-02) | Official Linux x64 static binary | Free for personal/non-commercial/commercial use; redistribution restricted | Closed binary; do not redistribute/commit it |
| TAK | 2.3.3 (2022-07-22) | Windows binary under Wine only | Freeware, closed source; terms not clearly published | No Wine installed; licence terms unverified — do not download until terms confirmed |
| MPEG-4 ALS | RM23 (2009) | Reference source (Win/Linux/Mac) or Win32 binary under Wine | ISO reference software; patent pool historically Via Licensing; terms unverified | Licence/patent terms unclear — do not download until confirmed |

## Per codec

### Monkey's Audio — runnable, clearest path

- Official developers page: SDK includes source for compression,
  decompression and tagging; latest SDK 13.61; projects for Visual
  Studio/Xcode, other OSes compilable "with a little work by hand"
  (distros such as Arch/Homebrew package it as `mac`, BSD-3-Clause).
- Official licence page is plain 3-Clause BSD (since 10.18,
  2023-08). Building and running it for benchmarking, and publishing
  measured numbers, is clearly permitted. Do not vendor the source
  into this repo; fetch to a scratch dir, pin version + SHA-256 of
  the SDK zip in the benchmark receipt.
- Settings to match: `-c1000` fast … `-c5000` insane; report at
  least `-c3000` (high) and `-c5000`. Note APE files may carry tags;
  encode tagless, count complete bytes.
- Verification: decode with `mac -d` and/or FFmpeg APE decoder,
  SHA-256 of canonical PCM must match source.

### Sac — runnable, strongest ratio, narrow scope

- github.com/slmdev/sac, MIT, author Sebastian Lehmann, actively
  pushed (checked 2026-12-15). Release assets are Windows builds;
  build from source on Linux with g++.
- Hard scope limit: WAV PCM **1–16 bit, mono/stereo only**. It
  cannot run on our 24-bit/96 kHz material at all, so the matched
  corpus for Sac is the 16-bit slice only — never pool with 24-bit
  results.
- Author's own warning: fp64 internals, compiler/CPU platform may
  affect output, "testing purposes only". For benchmarking that is
  acceptable if decode is verified bit-exact on the same machine;
  record compiler flags and CPU.
- Profiles `--normal/--high/--veryhigh/--extrahigh/--best` are
  extremely asymmetric: on the author's corpus `--best` took
  4 h 37 min encode for 16 files (~51 MB) on an i7-13700H. On this
  throttled VM, `--normal`/`--high` on 20 s excerpts is the
  realistic matched point; `--best` only on a small subset.

### OptimFROG — runnable binary, redistribution restricted

- Official site losslessaudio.org: 5.100 (2016-09-02), Linux x64
  package `OptimFROG_Linux_x64_5100.zip`, command-line binaries
  statically linked, SHA-1 + RSA signature published.
- Licence (official page): "completely free for personal, and also
  for non-commercial and commercial use"; redistribution of release
  packages/binaries is restricted (unmodified, original name;
  encoder redistribution with free/open-source software requires a
  notification email to the author). Running it locally to measure
  and publishing numbers is use, not redistribution. **Never commit
  the binary or package to this repo**, and do not direct-link the
  package (licence asks to link the download page instead).
- Settings: `--preset` ladder up to `max`, plus
  `--experimental`/`--advanced-compression` options; report
  `normal`/`high`/`max` points. OFR is slow at high presets and
  decode is slow too — measure both.
- No third-party decoder exists; verify with `ofr --decode` itself
  plus PCM SHA-256.

### TAK — blocked on Wine + unverified terms

- TAK 2.3.3 (2022-07-22), Thomas Becker, freeware closed-source,
  Windows only; CLI/GUI known to work under Wine. FFmpeg decodes
  TAK, so verification is independent once encoded.
- No official licence text was found in this research (the official
  site is German; Hydrogenaudio describes it as freeware). Per the
  no-unclear-licence rule: **do not download yet**. Unblock steps:
  (1) read the licence/README terms on the official site or in the
  distribution as published by the author; (2) install Wine 9.0
  from Ubuntu archive; (3) only then fetch the official zip, pin
  SHA-256, run `Takc.exe` under Wine in a scratch prefix.
- Settings when unblocked: `-p0`…`-p4` presets (TAK's strength is
  Monkey's-High-class ratio at near-FLAC decode speed, so decode
  speed is part of the comparison, not just size).

### MPEG-4 ALS — blocked on licence/patent clarity

- ISO/IEC 14496-3 ALS; reference software RM23 (2009, TU Berlin /
  LG / NTT / RealNetworks portions), source compilable for
  Windows/Linux/Mac and a Win32 binary; unmaintained since 2009.
  FFmpeg decodes a subset of ALS.
- The standard is patent-encumbered historically (MPEG-4 Audio pool
  administered by Via Licensing); the reference-software licence
  terms were not verified in this research. **Do not download**
  until the reference software terms are read and confirmed to
  permit local benchmark use. Publishing measured numbers about a
  codec is not implementing it, but we do not fetch code under
  unknown terms.
- Settings when unblocked: RM23 `-b -p -z3` class options (as used
  in Sac's comparison), MP4 vs raw `.als` container bytes counted
  explicitly — container overhead must not be hidden.

## Published numbers (context, not comparable to ours)

These are other corpora/settings; they set expectations only and
must never be pooled with FlitzSound measurements.

- Hydrogenaudio lossless comparison (CDDA, default settings, older
  revisions): FLAC 52.0% of PCM, TAK 50.5%, Monkey's 50.7%,
  OptimFROG 49.6% (one revision); another revision on different
  material: FLAC 57.0%, TAK 56.0%, Monkey's 55.1%, OptimFROG 54.6%.
  Lesson: corpus choice moves absolute numbers by ~5 points;
  relative gaps vs FLAC are roughly TAK −2…−3%, Monkey's −2.5…−3.5%,
  OptimFROG −4…−4.5% at defaults.
- Sac README (v0.7.18, 16 stereo 44.1 kHz files, 51,014,742 bytes,
  i7-13700H), mean bits/sample: Sac `--best` **8.303**, OptimFROG
  5.100 `--preset max` 8.493, paq8px 8.530, MP4ALS RM23 `-b -p -z3`
  8.718, Monkey's 10.44 `-c5000` 8.817, FLAC 1.5.0 `-8pe -P0` 9.330.
  Relative to that FLAC: Sac −11.0%, OFR −9.0%, ALS −6.6%,
  Monkey's −5.5%. Encode times: Sac `--best` 4:37:00, OFR 0:09,
  ALS 0:15, Monkey's 0:01. This is 16-bit material where these
  codecs shine; our current honest points are −4.19% vs FLAC-8 on
  the mostly-24-bit 9-excerpt set (effort 6) and −2.28% on the
  performer-disjoint held-out split (effort 5) — different corpus,
  different depth mix, **not** a head-to-head.
- Martijn van Beurden's comparison (audiograaf.nl, revision 6,
  FLAC 1.4.3 / TAK 2.3.3 / OptimFROG 5.100 / Monkey's 10.17 /
  MP4 ALS RM23, CD + hi-res + multichannel) is the most careful
  public multi-codec study; use its methodology (per-source graphs,
  speed vs size) as the template.

## Matched run plan (in order)

1. **Monkey's + OptimFROG + Sac first** (clear licences): fetch to
   scratch outside the repo, pin version + SHA-256, build `mac`
   and `sac` from source, use official `ofr` Linux x64 binary.
2. Corpus: frozen held-out split excerpts (16-bit slice for Sac;
   full slice for Monkey's/OptimFROG), identical WAV input, tagless,
   complete bytes, decode-verify SHA-256 per file per codec.
   FlitzSound effort 5 and 6 on the same excerpts.
3. Report per docs/BENCHMARKS.md: totals, median/worst per-track vs
   FLAC-8 and vs each competitor, slices, encode/decode ×realtime
   on this VM (named, throttled — speed ratios only), JSON receipt.
4. **TAK/ALS only after** licence terms are read and recorded here
   and Wine is installed; same protocol, Wine overhead noted for
   speed (size unaffected).
5. Never commit competitor binaries/source or encoded corpus files;
   receipts and numbers only.

## Sources (accessed 2026-12-15)

- Monkey's Audio developers + licence:
  https://www.monkeysaudio.com/developers.html ,
  https://www.monkeysaudio.com/license.html
- OptimFROG licence/downloads/changes:
  http://losslessaudio.org/License.php ,
  http://losslessaudio.org/Downloads.php ,
  http://losslessaudio.org/Changes.php
- Sac: https://github.com/slmdev/sac (README benchmarks, MIT),
  release v0.7.18.
- TAK: https://wiki.hydrogenaudio.org/index.php?title=TAK
  (2.3.3, Windows/Wine, closed source); official site thbeck.de.
- ALS: https://en.wikipedia.org/wiki/MPEG-4_ALS (RM23, ISO
  reference software); Hydrogenaudio MPEG-4 ALS page (source
  compilable Win/Linux/Mac, unmaintained since 2009).
- Hydrogenaudio lossless comparison:
  https://wiki.hydrogenaudio.org/index.php?title=Lossless_comparison
- van Beurden comparison revision 6: audiograaf.nl/losslesstest.

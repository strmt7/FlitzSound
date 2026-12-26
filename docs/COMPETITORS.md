# Competitor head-to-head: availability, licences, plan

Researched 2026-12-15; TAK/ALS licence follow-up 2026-12-16;
version re-check 2026-12-24 (wave104, docs/WAVE104_AUDIT.md):
Monkey's Audio latest SDK 13.73 (official developers page,
monkeysaudio.com/developers.html, fetched 2026-12-24;
matched-run numbers remain 13.61 measurements, not re-run);
FLAC 1.5.0 (2025-02-11, xiph.org/flac/changelog.html) and
OptimFROG 5.100 (2016-09-02, losslessaudio.org/Changes.php)
still latest per official changelogs fetched 2026-12-24;
Sac master / TAK latest not re-verified against official
sources in this check (claims below unchanged).
Sac/TAK re-check 2026-12-24 (wave105,
docs/WAVE105_AUDIT.md): Sac latest release still
v0.7.18 (published 2025-04-13, official GitHub
releases/latest for slmdev/sac, fetched 2026-12-24);
Sac master has moved past the matched-run commit to
c333c6695fa0ea6c14f114f238a0a8837d9f646a
(2026-12-23, official GitHub API; internal version
string unverified, matched numbers remain efca0f2
measurements, not re-run). TAK latest NOT
re-verified: official thbeck.de page fetch failed
2026-12-24 (no HTTP status), no binary downloaded,
2.3.3 claim below unchanged and unverified.
TAK/ALS re-check retry 2026-12-24 (wave106,
docs/WAVE106_AUDIT.md): TAK official page
(thbeck.de/Tak/Tak.html) fetched successfully
this retry and states the current version is
TAK 2.3.3 Final -- version re-verified; the
page states no release date (2022-07-22 below
remains unverified from that source) and still
publishes no licence terms; no binary
downloaded, blocker unchanged. ALS: TU Berlin
pages again HTTP 403 (2026-12-24), so TU Berlin
distribution terms and RM23-as-latest remain
not re-verified; ISO official pages confirm
ISO/IEC 14496-3:2019 (Edition 5, 2019-12) and
ALS reference-software corrigenda through
ISO/IEC 14496-5:2001/Amd 10:2007/Cor 6:2012,
but state no RM version and no reference-
software licence terms; no download, blocker
unchanged.
Purpose: a matched comparison against TAK,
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
candidate 9.0~repack-4build3) but not installed; on 2026-12-16
the VM's apt lists were empty, so that candidate was not
re-verified locally and Wine remains uninstalled.

> Status update (reaffirmed wave115, docs/WAVE115_AUDIT.md; matched run docs/WAVE42_AUDIT.md): matched head-to-head on frozen held-out 33 done -- e8 90,763,381 B, -4.99% vs FLAC-8, beats Monkey's -c5000 (91,320,084 B) by 0.61%, behind OptimFROG max (89,387,325 B) by 1.54%, Sac --high -13.33% on 16-bit slice; not SOTA. Cumulative-stack e8 re-measure (pin 2c671d4, pre-h48) complete 33/33 on 2026-12-26: 90,411,667 B, -5.36% vs FLAC-8, -0.99% vs Monkey's -c5000, +1.15% vs OptimFROG max, not SOTA; Mode 3 h48 -0.3203% exact held-out leaf-admission bits e5 hybrid crops (111/111, whole-file unmeasured). TAK/ALS licence-blocked, unmeasured. VM-state/blocker column below is 2026-12-15/16 research-time state for Monkey's/Sac/OptimFROG, not current blockers.

## Summary

| Codec | Latest known | Linux encoder route | Licence for benchmark use | Blocker |
| --- | --- | --- | --- | --- |
| Monkey's Audio | 13.73 SDK (2026-12-24 check; matched run used 13.61) | Build `mac` from official SDK source | 3-Clause BSD (official page) | Build effort only |
| Sac | v0.7.18 latest release (2025-04-13, 2026-12-24 check); master c333c66 (2026-12-23); matched run used v0.7.28 master `efca0f2` | Build from GitHub source | MIT | 1–16-bit mono/stereo only; fp64 platform sensitivity |
| OptimFROG | 5.100 (2016-09-02) | Official Linux x64 static binary | Free for personal/non-commercial/commercial use; redistribution restricted | Closed binary; do not redistribute/commit it |
| TAK | 2.3.3 current per official page (re-verified 2026-12-24; 2022-07-22 date not stated there) | Windows binary under Wine only | Freeware, closed source; official page publishes **no licence terms at all** (verified 2026-12-16, re-checked 2026-12-24) | No Wine installed; terms, if any, are inside the download — do not download until terms confirmed outside it |
| MPEG-4 ALS | RM23 (2009) | Reference source (Win/Linux/Mac) or Win32 binary under Wine | ISO reference-module copyright licence (conforming products only, patent warning); TU Berlin distribution terms unverified | Copyright scope + patent status unclear for benchmark use — do not download until confirmed |

## Per codec

### Monkey's Audio — ran 2026-12-15 (research-time plan below)

- Official developers page: SDK includes source for compression,
  decompression and tagging; latest SDK 13.61 at research
  time, 13.73 at 2026-12-24 re-check (matched numbers are
  13.61, docs/BENCHMARKS.md); projects for Visual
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

### Sac — ran 2026-12-15 (research-time plan below)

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

### OptimFROG — ran 2026-12-15 (research-time plan below)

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

### TAK — blocked: official page publishes no terms

- TAK 2.3.3 (2022-07-22), Thomas Becker, freeware closed-source,
  Windows only. FFmpeg decodes TAK, so verification is independent
  once encoded.
- Licence follow-up 2026-12-16: the official page
  (http://thbeck.de/Tak/Tak.html, German) was read in full. It
  offers the TAK 2.3.3 zip (1.77 MB, incl. Winamp plugin and a
  decoding SDK) and describes features/technology/history, but
  contains **no licence, cost, copyright or redistribution terms
  anywhere** — searches for Lizenz/kostenlos/Copyright/free on the
  page return nothing. The page does state a design goal of
  avoiding possibly patented technology, which is about the format,
  not a licence grant.
- Secondary sources only: Hydrogenaudio calls it freeware
  (closed-source) and notes more exhaustive instructions are in
  `README.html` **inside the official distribution**; the WineHQ
  AppDB entry (TAK 1.1.0, tested 2009, Platinum) lists the licence
  as "Free to use and share", but that is a third-party database
  field, not author-published terms, and predates 2.3.3 by 13 years.
  No author licence text was found outside the download.
- That makes the blocker circular under our rule: any terms live
  inside the zip we will not fetch under unknown terms. Per the
  no-unclear-licence rule: **do not download yet**. Unblock paths,
  in order: (1) author publishes terms outside the zip, or grants
  benchmark use on request (he is active on Hydrogenaudio per the
  official page); (2) owner explicitly decides that downloading
  solely to read `README.html` before any use is acceptable — that
  is an owner decision, not assumed here; (3) only then install
  Wine, fetch the official zip, pin SHA-256, run `Takc.exe` in a
  scratch prefix. Never commit/redistribute the binary either way.
- Wine feasibility (technical side is not the blocker):
  Hydrogenaudio states both `Tak.exe` (GUI) and `Takc.exe` (CLI)
  work with Wine, and caudec historically drove `Takc.exe` under
  Wine on Linux; WineHQ's old Platinum report says CLI encode/
  decode/file-info worked perfectly. On Ubuntu 24.04 the archive
  Wine is 9.0 with the traditional `wine64`/`wine32` split, so if
  `Takc.exe` is a 32-bit PE (to confirm from the file only after
  lawful obtainment) the install needs i386 multiarch +
  `wine32`; a 64-bit PE needs only `wine64`. Headless CLI use in a
  scratch `WINEPREFIX` with `WINEDEBUG=-all` is the plan; TAK has
  no Unicode support (as of 2.3.1), so scratch paths must be plain
  ASCII. Wine overhead affects speed numbers only, never sizes;
  report it as such.
- Settings when unblocked: `-p0`…`-p4` presets (TAK's strength is
  Monkey's-High-class ratio at near-FLAC decode speed, so decode
  speed is part of the comparison, not just size).

### MPEG-4 ALS — blocked on licence scope + patent status

- ISO/IEC 14496-3 ALS; reference software RM23 (2009, TU Berlin /
  LG / NTT / RealNetworks portions), source compilable for
  Windows/Linux/Mac and a Win32 binary; unmaintained since 2009.
  FFmpeg decodes a subset of ALS. RM23 was also published as
  ISO/IEC 14496-5:2001/Amd 10:2007/Cor 3:2009.
- Licence follow-up 2026-12-16. Two different instruments must not
  be conflated:
  1. **ISO reference-module copyright disclaimer** (the standard
     text in ISO/IEC 14496-5 and other MPEG reference software):
     ISO/IEC gives users of the standard a free licence to the
     software module or modifications **for use in hardware or
     software products claiming conformance** to the standard;
     users are advised use may infringe existing patents; no
     liability; **copyright is not released for non-conforming
     products**; the notice must be included in all copies or
     derivative works. That is a copyright licence scoped to
     conforming products — not a patent licence, and it does not
     plainly cover running the reference encoder purely as a
     benchmark oracle, nor the TU Berlin zip as distributed.
  2. **ISO electronic inserts**: reference software obtained from
     ISO's standards portal is under the ISO Customer Licence
     Agreement, permitted in original unmodified format for the
     purposes specified in the standard. Whether benchmark
     measurement is such a purpose is not stated.
  The TU Berlin ALS homepage (the historical RM23 source/executable
  download) returned HTTP 403 to the research fetcher on
  2026-12-16 and is also archived (Wayback 2019-03-21); no
  distribution terms for that zip were verified. The RM23 binary
  banner itself is only a copyright line (© 2003–2008 Tilman
  Liebchen, TU Berlin / LG Electronics, portions RealNetworks/NTT).
- Patents: MPEG-4 Audio pool was administered by Via Licensing
  historically, but Via's current MPEG Audio program (checked
  2026-12-16) covers AAC and MPEG-H technologies only — **ALS is
  not in its covered-technologies list**, so there is no current
  pool licence to point at, and no verified statement that ALS
  essential patents are expired or royalty-free. The ISO
  disclaimer's patent warning therefore stands unresolved.
- Conclusion unchanged: **do not download** until either (a) the
  TU Berlin distribution terms are read and permit local benchmark
  use, or (b) the owner accepts the ISO-module licence reading
  above as covering benchmark-oracle use despite the conforming-
  product scope and patent warning. Publishing measured numbers
  about a codec is not implementing it, but we do not fetch code
  under unknown terms. If unblocked via source, build on Linux
  natively (no Wine needed); the Win32 binary would need the same
  Wine treatment as TAK.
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
  codecs shine. Matched head-to-head since done on the
  frozen held-out 33 (docs/BENCHMARKS.md): cumulative-stack
  e8 re-measure 33/33 2026-12-26 (pin 2c671d4, pre-h48)
  90,411,667 B, −5.36% vs FLAC-8, beats Monkey's -c5000
  by 0.99%, behind OptimFROG max by 1.15%; Sac --high far
  ahead on the 16-bit slice. Not SOTA; TAK/ALS licence-blocked.
- Martijn van Beurden's comparison (audiograaf.nl, revision 6,
  FLAC 1.4.3 / TAK 2.3.3 / OptimFROG 5.100 / Monkey's 10.17 /
  MP4 ALS RM23, CD + hi-res + multichannel) is the most careful
  public multi-codec study; use its methodology (per-source graphs,
  speed vs size) as the template.

## Matched run plan (historical; Monkey's/OptimFROG/Sac run done, TAK/ALS still licence-blocked)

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
4. **TAK/ALS only after** the blockers above are cleared and
   recorded here (TAK: terms outside the zip or an explicit owner
   decision; ALS: distribution terms or an owner-accepted licence
   reading) and, for Windows binaries, Wine is installed; same
   protocol, Wine overhead noted for speed (size unaffected).
5. Never commit competitor binaries/source or encoded corpus files;
   receipts and numbers only.

## Sources (accessed 2026-12-15; TAK/ALS follow-up 2026-12-16)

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
  (2.3.3, Windows/Wine, closed source, README.html inside the
  distribution); official site http://thbeck.de/Tak/Tak.html read
  in full 2026-12-16 (2.3.3 zip offered, no licence terms on the
  page); WineHQ AppDB TAK 1.1.0 entry ("Free to use and share",
  Platinum, 2009 — third-party, not author terms).
- ALS: https://en.wikipedia.org/wiki/MPEG-4_ALS (RM23, ISO
  reference software, ISO/IEC 14496-5:2001/Amd 10:2007/Cor
  3:2009); Hydrogenaudio MPEG-4 ALS page (source compilable
  Win/Linux/Mac, unmaintained since 2009); ISO/IEC 14496-5
  reference-module copyright disclaimer text (free licence for
  conforming products, patent warning, copyright not released for
  non-conforming products); ISO standards portal electronic-insert
  licence notice; TU Berlin ALS homepage (HTTP 403 to fetcher
  2026-12-16, Wayback-archived 2019-03-21); Via Licensing MPEG
  Audio program page https://www.via-la.com/licensing-programs/mpeg-audio/
  (covered technologies AAC/MPEG-H only, ALS absent, checked
  2026-12-16).
- Hydrogenaudio lossless comparison:
  https://wiki.hydrogenaudio.org/index.php?title=Lossless_comparison
- van Beurden comparison revision 6: audiograaf.nl/losslesstest.

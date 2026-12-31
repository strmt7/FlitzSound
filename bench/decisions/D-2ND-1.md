# D-2ND-1 — Second-decoder confirmation route (recorded decision)

Status: RECORDED, pre-run. This record must land before any
confirmation decode is run; recording or changing it after seeing
confirmation results invalidates the choice.

Provenance: delegated technical decision. Greg delegated FlitzSound
technical decisions to Muse on 2026-12-30 ("use best judgement and
make all decisions yourself"). This is Muse's decision under that
delegation, not a decision Greg personally made or ratified. It does
not authorize any release or tag.

Decision:

FLAC tracks (83) are confirmed with the pinned FLAC 1.5.0 reference
`flac` CLI in raw mode (`flac -d --force-raw-format --endian=little
--sign=signed -c <file>`, never `-F`, MD5 checking on), the same pinned
build that supplies the competitor rows and the fetch decoder. WAV
tracks (4: `182_lavanya_kothandaraman_kharaharapriya` 16/2/44100,
`184_sundquist_hylen_dizzy_accordion` +
`386_sven_forsen_gammpolska_fran_fredrika` 24/1/96000,
`446_giomilko_c_major_9_bossa_nova_guitar_loop` 24/1/48000) are
confirmed with pinned ffmpeg (raw `s16le`/`s24le`, no
resampling/dither), shape-asserted with pinned ffprobe from the same
package: the first pass used an own RIFF parser, so only a
code-independent decoder satisfies "all 87".

Consequences:

- ffmpeg/ffprobe become confirmation-only tool pins (version + binary
  SHA-256 + verbatim version_output each). The competitor-pins draft's
  `tool_pins_also_required` currently has no ffmpeg entry
  (flac_decoder/ci_actions/python only); this decision ADDS the
  ffmpeg/ffprobe entries. It does not close an existing entry.
- Fetch decoding is unchanged: FLAC-distributed tracks are decoded
  with the pinned FLAC reference decoder, no ffmpeg
  (docs/PUBLIC_BENCHMARK.md).
- The libsndfile alternative considered in drafting is NOT adopted.
  Exactly this one route is recorded pre-run; the alternative is not
  to be tried and then chosen between. Adopting it later requires a
  new recorded decision superseding this one, before any confirmation
  decode under the new route.
- The SHA-256 of this file as landed is bound into the confirmation
  run header. Any edit to this file after landing changes that hash
  and must be disclosed as a superseding decision, not a correction.

# B4: beat-grid time-warped bar template (2026-12-17)

Probe: `tools/beat_grid_probe.py`. Hypothesis (EXTREME.md B4):
repeated bars are time-warped, not sample-identical; aligning
repeats on a beat grid with per-repeat warp + gain makes the
template residual small where fixed-lag pitch fails. Codec pitch
lag caps at 4096 samples (~93 ms); a bar lag is 1.2-4 s, entirely
uncovered by the current stack.

## Method (exact charged admission, real data only)

- Slice defined a priori from manifest slice tags
  (`docs/corpus/*manifest*.json`): pop/electronic, electronic/*,
  ambient/electronic, hip-hop beats/full mix, chiptune/game,
  folk/chiptune, disco/funk; restricted to 44.1 kHz/16-bit/stereo
  excerpts: **32 tracks**. Control: evenly spaced sample of all
  other slices, same format restriction: **12 tracks**.
- Bar grid per track from spectral-flux autocorrelation (period
  1.2-4.0 s, harmonic-weighted; phase by onset-grid score).
  Period+phase charged 32 bits/track when the mode is used.
- Each full bar after the first may be predicted from a previous
  bar: integer prediction `p[n] = round(gain_ch * warp(template)[n])`,
  gain on a 1/256 grid charged 10 bits/channel. Correction
  `d = x - p` is coded through the same LPC-16 predictor as the
  baseline (frame 16384, coefficients quantized to 1/4096 so the
  float64 predictor dot is exact integer arithmetic, integer
  rounding, zero d-history at bar start), Rice-coded with
  per-bar/channel optimal k (+5 header). Baseline is the identical
  LPC+Rice coding of x, so LPC coefficient bits are sunk in both.
  Admission per bar: `min(baseline, variant) + 1` flag bit, exact
  Rice bits, all overheads charged.
- Variants: A fixed previous bar; B best-of-4 fixed (top-2
  exact-scored); C best-of-4 + global integer shift (13 bits,
  top-2 candidates exact-scored at shift-1/0/+1); D + stretch
  (start/end anchor shifts, 26 bits); E + beat-anchor warp
  (5 anchors, interior deviations from the stretch line charged
  11 bits each). D/E can always signal the C/D solution at their
  own overhead, so the ladder never reports worse than its parent.
  Shift/warp search uses a high-passed-waveform correlation proxy
  (box-decimated for coarse steps; plain slicing aliases and
  misled the search in an early run); admission is always exact.

## Results

Primary (electronic/pop): 32 tracks, 239 scored bars, baseline
445,786,724 bits.

| variant | admitted | total bits | vs baseline | forced |
|---|---:|---:|---:|---:|
| A fixed prev bar | 6 | 445,780,056 | -0.001% | +0.602% |
| B best-of-4 fixed | 6 | 445,777,255 | -0.002% | +0.394% |
| C + shift | 121 | 439,718,717 | **-1.361%** | -1.166% |
| D + stretch | 120 | 439,700,661 | -1.365% | -1.220% |
| E + beat-anchor warp | 121 | 439,561,512 | **-1.396%** | -1.258% |

Control (non-electronic sample): 12 tracks, 113 bars, baseline
161,727,019 bits; A/B 0.000%, C -0.138%, D -0.138%, E -0.139%
(11 bars admitted, mostly metal riff repetition). Specificity is
~10x: the mechanism is loop/bar repetition, not a generic win.

Per-slice (E): pop/electronic -2.629% (7 tracks), disco/funk
-1.425%, hip-hop/R&B beats -1.607%, chiptune/game -1.251%,
hip-hop full mix -0.770%, electronic/avant-progressive -3.035%
(1 track), ambient/electronic and electronic/ambient 0.000%
(no beat grid; correctly never admitted). 23/32 tracks save
something; top track (69_soft_and_furious_rumbling_roof, -8.92%)
is 25.3% of the total saving, top 6 are 70% — concentrated, as
expected for loop material. Best tracks: rumbling_roof -8.92%,
76_komiku_we_need_a_plan -8.60% (warp adds -1.06pp over shift
there), 72_soft_and_furious_so_what -3.93%,
40_loyalty_freak_sensual_melancholia -3.81%,
32_loyalty_freak_i_m_on_fire -3.90%.

## Reading

- **Gate passed**: EXTREME.md B4 gate is >= 0.3% on the electronic
  slice; measured -1.396% (E) against the LPC16+Rice baseline.
- **But the mechanism is alignment, not warp.** Fixed grid
  alignment (A/B) is worthless (-0.002%): the hop-quantized
  (256-sample) grid misaligns waveform copies by up to ~128
  samples. One integer shift per bar (C) captures -1.361% of the
  -1.396%; stretch adds -0.004pp, beat-anchor warp -0.031pp more.
  On this quantized electronic/pop corpus repeats are
  sample-identical up to a constant offset; intra-bar timing warp
  is nearly absent. Warp matters on individual tracks (komiku
  76: -1.06pp; sunglasses: C -0.78% -> E -0.91%) but is not the
  slice-level driver. A human-timing pop/live slice is where the
  warp hypothesis proper would be tested; this corpus has none.
- **Baseline caveat**: LPC16+Rice is much weaker than the shipped
  stack. On the 10 primary tracks overlapping the frozen held-out
  rerun, this baseline is a median 1.24x the e6 file size
  (scored-duration scaled). If the absolute bit saving transferred
  fully it would be ~-1.7% of e6 size on this slice; the cascade
  and bitplane contexts already capture part of the repetition,
  so the true incremental value is below that and only an
  in-codec exact trial can measure it. Nothing here is a codec
  claim.
- Overhead is negligible at bar scale (tens of bits vs ~1.9 Mbit
  bars); the design freedom is search quality, not signalling.

## Revisit / next steps

1. In-codec trial: bar-template predictor as a segment mode
   (template = decoded history at bar lag, shift + gain, optional
   warp anchors), exact admission against the full stack at e8/e9
   on the primary slice. This is the decisive measurement.
2. Multi-candidate period search: several tracks got implausible
   periods (3.69-3.99 s, at/near the search bound) and saved
   nothing (30, 34, 39, 82); exact-scored period candidates
   (including half/double) charged a few bits may unlock them.
3. Longer templates: 2/4-bar and chorus-level repeats (template
   length > period), and template averaging over aligned repeats.
4. Warp refinement with exact-scored anchor moves and half-beat
   anchors, only if a human-timing slice shows warp headroom;
   on quantized material shift+gain is the mode to ship first.
5. Decoder cost is one warped history read per sample in admitted
   bars; format must define fixed-point interpolation (probe uses
   float64 linear interpolation) and bounded history (bar lag up
   to 4 s + shift) — seek/streaming implications to spec before
   integration.

Reproduce: `python3 tools/beat_grid_probe.py --corpus <corpus>
--slice primary` (add `--shard i/n --json rows_i.json` to
parallelize, then `--aggregate rows_*.json`).

# Wave99 audit (2026-12-24)

Docs/spec only; no builds/encodes/training, no
compression gain claimed. RAM critical (held-out
e8 runner active); 3 light parallel read-only
auditors (FORMAT unverified areas, player docs,
stale banners), findings cross-checked by
coordinator against source before editing.
No AI §9.76 / F7 §2.62 / form-2 amendment this
wave (wave98 also added none): enumerations
ending §9.75/§2.61/wave-97 remain true about
sections; banners/pointers advanced instead.

Held-out re-measure: 26/33 verified, unchanged
at wave-99 audit (pin 2c671d4 pre-h48, partial,
not a total). Newest verified:
75_komiku_level_10_finally_together.wav
1,889,676 B. Runner untouched, still encoding
55_kimiko_ishizaka_prelude_no_2_in_c_minor_bwv_847.wav
at effort 8. At 33/33 this measures that pin
only, not current main/h48.

CI: dd02249 run 51487866199 attempt 1 FAILURE
(checkout hang) / attempt 2 exact-head SUCCESS
(that head only). da3e44b run 51495529904 was
in_progress at audit (NOT green then) and
concluded exact-head SUCCESS before this
commit was pushed (that head only). This commit's
CI is whatever its own exact-head run concludes;
not green until success conclusion. 66b7428 run
51483383215 concluded cancelled (superseded).

## FORMAT.md decoder-spec corrections

Areas wave98 left unverified (mode-3 bundle/
mlp48, synth, NLMS/sign-sign, appendix tables)
spot-checked against core/src/codec.cpp. Synth
arithmetic and NLMS/sign-sign/combiner equations
checked consistent; bundle/mlp48 structure,
helpers, updates, dimensions, requantisation
checked consistent (table values/hash not
recomputed). Four genuine discrepancies fixed:

1. MLP feature 29 `order` was "LPC order, 0 for
   non-LPC kinds"; kind 2 carries fixed order
   1-4 into entropy metadata (codec.cpp:8721,
   8906, feature at 1411). Now: kind 2 fixed
   1-4, kinds 3/4/5/7 LPC, kind 6 synth LPC
   0-32, kinds 0/1 no entropy residuals. An
   independent decoder would otherwise compute
   the wrong MLP delta on kind-2 mode-3
   submode-1 leaves.
2. Feature 40 was `clog_feat(cross_r[i])` where
   cross_r is frame-indexed; code uses the
   leaf sample (codec.cpp:1214-1219,1425). Now
   `clog_feat(cross_at(0))`; `cross_z[i]`
   defined leaf-relative at leaf_offset+i.
3. `wasted` was "frame wasted-bits count"; it
   is per-stream (codec.cpp:9859,9876-9880).
4. Bundle ISSE update comment named the primary
   context's rate numerator; pseudocode and
   code use isse_ctx.visits (codec.cpp:
   1066-1074). Comment corrected (equation was
   already right).

Open clarification (not counted a discrepancy):
synth zero-coded-residual segment history
definition vs codec.cpp:8984-9004.

## Player docs corrections

ARCHITECTURE.md mixed target design and current
state in present tense; now labelled: shared
core is codec/container/tags/picture only (no
metadata model/queue/DSP/byte-source/decoder
abstraction in C ABI; queue is shell-side);
Windows has no one-PCM-pipeline (shared
MediaPlayer, two source kinds, no DSP stage);
drag-and-drop/jump list/signed portable planned
(unsigned MSIX only in CI); Android Auto/Wear,
dynamic color/adaptive layouts, bundled
FFmpeg/software decoders planned, not in code/
manifest; interface-principles section labelled
target design with current-UI state stated.
PLAYER_OUTPUT.md: Android sink buffer cap
(device minimum wins over 4 MiB), WASAPI probe
variant list (+8-in-32, default channel-mask
substitution), grouping-key artist/album-artist
fallback, Android playlist resolution is
library-relative (Windows counts missing).
ROADMAP.md: Windows gapless conditional on
successful preload; SMTC tags .fls-only (common
formats filename title only). Checked
consistent: Android native-depth/AudioTrack/
bit-perfect-preferred labelling, WASAPI
probe-only, .fls SMTC, file activation/
extensions, packaging/hardware honesty.

## Stale-claim sweep

Banner sweep wave98 deferred, done: 10 live
25/33 held-out sites advanced to 26/33 at
wave-98 audit (README, COMPETITORS, NEURAL,
ROADMAP x2, PLAN x2, EXTREME, BENCHMARKS x2
incl. newest/runner lines), latest-audit
pointers to WAVE99, ROADMAP/EXTREME/LIBRARY/
POOL/PLAYER_OUTPUT status lines advanced,
PLAYER_OUTPUT CI history appended (above).
PLAN form-2 enumeration wave-97 descriptor
omission fixed; E_TRACK_REVIEW h48 sites now
carry e5-crops/111/111/whole-file qualifiers.
Historical win-count 25/33s (ADAPTATION,
NEURAL, BENCHMARKS vs Monkey's), prior audit/
amendment blocks, corpus-387 provenance left
untouched as scoped-true. Corpus 449
244/87/118, h48 -0.3203% scope, h64 gate-
failed, -4.99% pin scope re-verified, no other
stale claim found.

## Next heavy slot

Unchanged from WAVE98_AUDIT.md: form-2 probe
first after held-out 33/33 but blocked on
recorded 33/33 (26/33 now), owner fix-vs-freeze
+ scope decision OPEN, filled pre-registered
amendment, G1-G6 enforcement, RAM floors.
Gate integer >=0.03% / near-miss / kill as
recorded there. No other compression
experiment unblocked sooner.

## Tracks by name

AI/neural: Mode 3 h48 union -0.3203% exact
held-out leaf-admission bits, 111/111, e5
hybrid crops, whole-file unmeasured; h64
guarded gate FAILED, mlp48 kept; corpus-449
(244/87/118) untrained, B1-B3 blocked.
Pooled/library: closed negative through
N=141; carrier/same-album-full-track revisit
only.
Component/pattern: negative except
bar-template/B12 (B12 full-track unmeasured,
not pre-registered).
Held-out re-measure: 26/33 verified partial
above, runner active untouched.
CI exact-head: see CI line above; never
claimed green from shards/jobs.
Heavy work blocked runner/RAM; no release,
tag, PR or branch created.

# GPU acceleration

> Status (2026-12-24, wave110): optional encoder search only.
> Kernels (a) candidate-energy and (b) autocorrelation are wired
> behind `FLITZSOUND_BUILD_GPU` (default OFF); pitch search,
> batch decode, Gram-matrix OLS and player GPU use are not
> wired. CI uses Lavapipe (software Vulkan) for correctness
> only; no physical-GPU speed claim is made. Decoding never
> uses the GPU. See "Encoder integration" below.

Goal: use the GPU — Windows 11 desktop GPUs and mobile GPUs — to speed up
compression and decompression, like the other Flitz projects, without
ever making a file depend on a GPU.

## The honest shape of the problem

Lossless audio decoding is inherently sequential within a frame
(prediction + adaptive entropy coding), and playback decode is already
far faster than realtime on a phone CPU. A GPU therefore does **not**
make normal playback better; it would add latency, battery drain and
driver risk. Where a GPU genuinely helps:

1. **Encoding search (the big win).** The portfolio encoder trials many
   independent candidates per frame — decorrelation modes, predictor
   orders, coefficient quantizations, segment splits, pitch lags. That
   trial space is embarrassingly parallel and is exactly what FlitzZip's
   GPU candidate search does for archives. GPU encoding buys either
   much faster archival-preset encodes or a much wider search (smaller
   files) in the same time.
2. **Batch/transcode decoding**: converting a library, verifying an
   archive, waveform/spectrogram generation — many independent frames
   decoded in parallel.
3. **Analysis**: autocorrelation/OLS matrix construction, pitch search,
   coherence/similarity discovery across a library (FlitzFS heritage).

## Design rules (inherited from FlitzZip/FlitzFS)

- CPU path is always complete and normative. GPU is an accelerator for
  encoder search and batch work, never a decoding dependency, and CPU
  fallback never masquerades as GPU work in reports.
- Every GPU-produced candidate is verified on CPU (exact size accounting
  and round-trip) before it can be selected — the FlitzFS
  GPU-candidate + CPU-verify pattern.
- Determinism: GPU floating-point search may *propose* candidates, but
  the selected encoding is integer-specified in the bitstream, so files
  decode identically everywhere regardless of which GPU (if any) helped
  encode them.
- Bounded memory and explicit capability reporting; missing GPU
  prerequisites leave CPU functions fully usable.

## Backend plan

- **Vulkan compute** as the portable backend: Windows 11 (AMD/NVIDIA/
  Intel) and Android (Adreno/Mali/PowerVR) from one shader codebase.
  This differs from FlitzZip/FlitzFS, whose AMD HIP boundary is
  Windows-desktop-only and cannot serve Android or non-AMD Windows
  machines; FlitzSound needs the wider boundary. HIP/DirectCompute
  specializations can be added later if measurements justify them.
- Kernels, in order: (a) candidate residual-energy evaluation for
  predictor/decorrelation trials, (b) autocorrelation + OLS Gram matrix
  construction, (c) pitch-lag correlation search, (d) frame-parallel
  batch decode for transcode/verify.
- Correctness without hardware: software Vulkan (Lavapipe only
  in CI; no SwiftShader) validates kernel results against the
  CPU reference. Software
  Vulkan proves correctness, never speed; speed claims require named
  physical hardware, recorded in benchmark receipts.
- At design time the development environment had no GPU; the
  full CPU codec was built and measured first, with the
  candidate-trial interface kept GPU-shaped (independent,
  batchable, exact-size selection) from day one.

## Encoder integration (2026-12-15)

Kernels (a) candidate-energy and (b) autocorrelation are wired into
the encoder behind `FLITZSOUND_BUILD_GPU` (CLI: `encode --gpu`,
`gpu-info`). The core stays dependency-free: it calls the
`SearchAccelerator` interface (`core/include/flitzsound/codec.hpp`,
`EncodeOptions::accelerator`), implemented by the Vulkan adapter in
`gpu/src/gpu_encoder.cpp`. The accelerator only *widens* the search:

- GPU autocorrelation (lags 0..32, one dispatch per shallow large
  segment) feeds Levinson-Durbin for one extra LPC candidate per
  order, deduplicated against the CPU portfolio.
- GPU candidate-energy ranking over the LPC bases nominates one
  extra NLMS base at the segment-tree top, with one extra exact
  trial so it cannot crowd out a CPU-selected trial.

Every candidate is exact-encoded and selected by complete coded size
on the CPU; verify-by-readback still applies. No accelerator (or an
empty GPU result) is byte-identical to the pure CPU path — verified
against the pre-integration baseline hash. Measured on Lavapipe
(software Vulkan, correctness only): pop excerpt effort 5,
892,871 -> 892,837 bytes with `--gpu`, slower wall-clock as expected
on a software device; no speed claim without physical hardware.
Not yet wired: pitch-lag search (c), batch decode (d), Gram-matrix
OLS construction, and any player-app GPU use.

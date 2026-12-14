# GPU acceleration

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
- Correctness without hardware: software Vulkan (SwiftShader/Lavapipe)
  in CI validates kernel results against the CPU reference. Software
  Vulkan proves correctness, never speed; speed claims require named
  physical hardware, recorded in benchmark receipts.
- Current development environment has no GPU; the full CPU codec is
  built and measured first, with the candidate-trial interface kept
  GPU-shaped (independent, batchable, exact-size selection) from day one.

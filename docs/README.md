# FlitzSound documentation

FlitzSound is a pre-release lossless codec and Windows 11/Android player.
The native codec core, players, optional GPU search and commercial release
qualification are different evidence scopes.

## Get started

- [Project overview and build commands](../README.md): current product scope,
  status and ordinary codec CLI commands.
- [Architecture](ARCHITECTURE.md): shared native core and platform shells.
- [Future implementation plan](FUTURE_IMPLEMENTATION_PLAN.md) and
  [handoff manifest](../handoff/MANIFEST.md): retain prior design decisions,
  experiments and unfinished work.
- [Roadmap](ROADMAP.md): milestone status and evidence requirements.

## Codec and performance

- [Codec design](CODEC.md): bit-exact lossless format and codec architecture.
- [Benchmark methodology and results](BENCHMARKS.md): complete file sizes,
  independent evaluation, speed and measured limitations.
- [GPU acceleration](GPU.md): optional encoder search and normative CPU
  decode.

## Players and integration

- [Player output](PLAYER_OUTPUT.md): Windows and Android audio routing,
  device qualifications and boundaries of bit-perfect claims.
- [CI workflow](../.github/workflows/ci.yml): portable, native, Windows and
  Android verification. Consult the exact current job and test scope.
- [Coverage](https://codecov.io/gh/strmt7/FlitzSound): check the exact revision,
  reporting state and included files. Partial or native-only reports do not
  represent the whole project.

## Readiness and release boundary

- [Contribution guide](../CONTRIBUTING.md): reproducible source, tests and
  workflow changes.
- [Security policy](../SECURITY.md) and [licensing and provenance](../LICENSING.md):
  current security, source and dependency review boundaries.
- [Release workflow](../.github/workflows/release.yml): build and packaging
  source; no product release or Store acceptance is implied.

Windows Store readiness requires separate, verified package, licensing,
security, runtime and entitlement checks. A local or CI build is not
commercial distribution authorization. The current roadmap retains
unresolved feature, optimization, device, rights and release gates.

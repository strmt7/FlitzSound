# Contributing to FlitzSound

FlitzSound is a pre-release lossless codec, command-line tool and media player
for Windows 11 and Android. The C++20 core also has portable development
checks. A successful build, unit test or portable codec run is not physical
device, audio-output, GPU or Store qualification.

## Report a bug or security issue

For an ordinary report requested by the maintainer, include the exact
revision, platform, expected and observed behavior, and a small original or
appropriately authorized fixture without private data. Do not open a GitHub
issue without the maintainer's request. Report suspected security issues
privately as described in [SECURITY.md](SECURITY.md).

## Set up development

Read the [project overview](README.md), [repository rules](AGENTS.md),
[architecture](docs/ARCHITECTURE.md) and
[handoff plan](docs/FUTURE_IMPLEMENTATION_PLAN.md).
Use a reviewed toolchain and the documented build and test commands for the
affected target. Keep the CPU decoder normative; optional GPU encoder search
must not change the decoded PCM or make playback depend on a GPU.

## Prepare a contribution

Run the smallest affected test and all relevant direct consumers of a changed
shared source or format. Use isolated owned output directories and meaningful
fixtures. Verify complete original/restored PCM bytes (including sample
geometry), complete stored file size, exit status, and appropriate refusal
or recovery paths. If comparing performance or compression, follow the
[benchmark protocol](docs/BENCHMARKS.md), preserve independent held-out
sets, and include all agreed metadata, cold decode and resource measurements.
Do not train or tune on the final evaluation set. Do not add media without
documented rights or publish a result that omits failed cases.

For desktop or Android changes, distinguish portable logic tests from actual
UI, device, timing, audio routing and bit-perfect output evidence.

### Workflow changes

Record the workflow and check names, triggers and branch or path scope,
runner, timeout, and what each check proves. Keep hosted placement separate
from check and artifact names used by other jobs or branch rules. Prefer
read-only permissions except for a documented job that needs write access,
and preserve concurrency, checkout and provenance boundaries.

The [platform-size guard](.github/workflows/flitz-workflow-limit-guard.yml)
is not a product vulnerability scan. The shared suite lint and
workflow-security audit are not yet enrolled here. Dependency review, CI and
coverage have separate scopes; a green check or partial coverage report does
not prove whole-project security, performance or release readiness.

## Review and publication

State the exact source revision, target, toolchain and actual result. Keep
private media, credentials, raw process evidence, and local logs out of Git.
Separate source-only, hosted, portable and hardware evidence. Review the
[licensing and provenance index](LICENSING.md) before introducing any
dependency or distributing a binary. Use only a verified no-upfront-fee
commercial route consistent with applicable grants and notices. No release,
tag, Store submission or history rewrite is authorized by a test result.

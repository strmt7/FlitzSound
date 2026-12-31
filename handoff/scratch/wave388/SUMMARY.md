# Wave388 SUMMARY (incremental)

Design: IDLE-FIRST. Track1 RAM watcher minimal load first 30 min, criterion 5x30s >=1,048,576 kB, calib3-a1 immediately on criterion -> extrapolation -> fresh confirmation -> gate-topk3 max(1 GiB,4x calib RSS), topk8 only near-miss -> GAP-10 A verdict + artefacts main-only. One light track beside watcher; more after 30 min or stages complete.
Verified at start: head 07b5f2a local=remote only main, exact-head CI 52735576090 completed success, MemAvailable 282,036 kB balloon full 6,443,824 kB, untracked only inherit-form2-7c74837.
Status: spawning Track1 watcher + Track2 preview conformance regen prep (light).

## Track2 complete
Preview conformance regen prep scratch: suite 17 valid/6 invalid hashes OK, no generator existed. Patch gen_conformance.py + pydecoder zero-length mirror, apply rc0 standalone+sequence, transform 30 cases all valid +44B PCM invariant, pydecoder 19/19 subset intended-reason rejects. Regen all 17 valid + 6 invalid re-derive + 7 new invalid at landing; owed codec compile, reencode run, full 30/30, exact-head CI. Nothing landed. Track1 watcher running.

## Track1 calib3 — criterion met, rc4 pre-invocation abort, NO attempt consumed
Criterion met 2026-12-30T12:55:31Z (5 consecutive 30s samples >=1,048,576 kB, peak 1,944,036 kB, balloon deflating post-restart). Calib3 stage started 12:55:32Z (MemAvailable 1,536,320 kB, Balloon 5,329,048 kB, SwapFree 1,048,572 kB), ended 13:34:46Z rc=4 (MemAvailable 514,004 kB, Balloon full 6,443,824 kB, SwapFree 807,356 kB). Wrapper stdout: validator nlms_shape_files {'nlms9': 33, 'nlms10': 72}; "pre-invocation abort: MemAvailable 486772736 < floor 1073741824 before probe". Probe never invoked, no attempt consumed, no extrapolation/gate/verdict, nothing landed, repo untouched 07b5f2a.
DISCLOSURE: during the ~39-minute calib3 stage the validator leaf-validated the held-out dumps (nlms shape census 33+72=105 files) before the pre-probe RAM check aborted. No probe/gate reading resulted, but held-out dump leaves were read by the validator in this run; recorded here for F4/protocol accounting.
Retry sampling 13:34:46-13:57:46Z: 47 samples, max 502,620 kB, 0 >= floor, balloon full.

## DECISION CHANGE — F3 execution stopped
F4 analysis (~/workspace/flitzsound-work/wave389-f4-analysis/REPORT.md) proves F3 structurally unexecutable: ~39m validator before probe RAM check vs deflation windows max ~9 min. Per parent instruction 2026-12-30: F3 retry-sampling/stage execution STOPPED immediately, watcher child closed, no watcher/wrapper process running (verified ps), no further calib under F3. F4 draft/review proceeding separately. Planned wave388 tracks 3-6 (player T3, benchmark corpus/pin freeze, ai449 runbook) NOT spawned — superseded by stop instruction.

## Wave388 outcome
Calib3 rc4 abort no attempt consumed (validator held-out disclosure above); Track2 preview conformance regen prep complete scratch verified; F3 stopped per F4 analysis. Head 07b5f2a untouched local=remote only main, exact-head CI success stands, untracked only inherit-form2-7c74837. No landing/release/tag/gain claimed.

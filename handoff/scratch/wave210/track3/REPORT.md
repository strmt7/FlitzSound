# Wave210 Track3 — D7/D4 FP-pin fix as scratch patch + S1 checklist (LIGHT, scratch only)

Repo read-only, verified `ed230ad`, clean tree before and after; no
commits/branches/repo edits, no builds (configure-only in scratch),
no encodes. Artefacts in this dir: `fp-pin.patch` (2 files, +38/−0),
`scratch-copy/` (git-archive copy of `ed230ad` with patch applied).
No compression gain claimed; byte/perf impact of the pin is
**unmeasured** (see §4).

## 1. Defect and MSVC spelling verdict: `/fp:strict`, NOT `/fp:precise`

Wave209/track3 defect confirmed at `ed230ad`: gate header requires
`-ffp-contract=off` or `/fp:strict`
(`docs/D7D4_CHECKLIST.md:126-127`, OLS pin `:253-268`), checker
enforces it (`tools/d7d4_gate_check.py:266-269`) and rejects **every**
other `/fp:` token (`:294-295`), but root `CMakeLists.txt:27-37` set
only warnings (`/W4…` MSVC, `-Wall…` else) — no FP pin anywhere
(repo-wide grep: pin spellings occur only in docs/checker/tools
comments, never in a build file).

- `/fp:precise` would be **refused by the checker** (`:294-295`).
  Semantically it is also version-dependent: Microsoft documents
  `/fp:strict` as fp_contract off + fenv_access on + `/fp:except`
  implied, while `/fp:precise` has fp_contract off only since
  VS2022 (on before). Sources: Microsoft Learn, "C/C++ Project
  Properties" (Floating Point Model) and "float_control pragma"
  equivalence table, retrieved 2026-12-26:
  https://learn.microsoft.com/en-us/cpp/build/reference/c-cpp-prop-page?view=msvc-170
  and the float_control page via search. So precise is not a safe
  substitute even ignoring the checker.
- Repo inconsistency flagged: `docs/F7_F1_SPEC.md:1259-1260` prescribes
  "MSVC /fp:precise" for F7 dumps, while D7/D4 (`D7D4_CHECKLIST.md:127`)
  and D5 (`docs/D5_DESIGN.md:828-829`) prescribe `/fp:strict`. This
  patch follows D7/D4 (the gate in question). F7's spelling should be
  reconciled in writing before any F7 gate run; if `/fp:precise` or
  `/fp:strict /fp:except-` is ever wanted for performance, checker +
  checklist must be amended **pre-hoc** — note the checker as written
  also rejects `/fp:except-` (`:294-295`), so that combination cannot
  be recorded today.
- GCC/Clang: `-ffp-contract=off` = never fuse (Clang command-line
  reference, retrieved 2026-12-26:
  https://releases.llvm.org/16.0.0/tools/clang/docs/ClangCommandLineReference.html).
  Defaults differ (Clang `on`; GCC standards-mode `off`, GNU-mode
  `on` historically), and ARM64 has baseline FMA, so the explicit pin
  is load-bearing on Android/ARM even where x86-64 baseline (no FMA
  without `-march`) makes it a likely no-op. "Likely" is unmeasured.

## 2. Patch coverage (`fp-pin.patch`, apply-checked)

Root `CMakeLists.txt`: new `flitzsound_pin_fp_contraction(target)`
(MSVC → `/fp:strict`; GNU/Clang/AppleClang → `-ffp-contract=off`;
unknown compiler → loud `WARNING`, target named unpinned and barred
from gate use) applied to **every** native target, because two of
them recompile the codec outside `flitzsound_core` and previously had
no compile options at all:

| Target | Why it must be pinned | Anchor at ed230ad |
|---|---|---|
| `flitzsound_core` | codec.cpp encoder search | `CMakeLists.txt:20-25` |
| `flitzsound_core_shared` | recompiles codec.cpp/wav.cpp/flitzsound_c.cpp for Windows P/Invoke DLL; had zero options | `CMakeLists.txt:59-64`, CI `ci.yml:299-300` |
| `flitzsound_gpu` + `flitzsound_gpu_tests` | gpu_search/encoder FP ranking | `CMakeLists.txt:69,79` |
| `flitzsound` (CLI) | the gate binary itself; header flag must describe whole binary | `CMakeLists.txt:40` |
| `flitzsound_tests`, `flitzsound_c_tests`, `flitzsound_fuzz_smoke` | FP test-signal generation feeding encoder; uniform rule, no unpinned target to copy-paste from | `CMakeLists.txt:46,49,52` |

Android app build is a **separate** CMake project recompiling
`codec.cpp` (`apps/android/app/src/main/cpp/CMakeLists.txt:10-17`,
wired from `apps/android/app/build.gradle.kts:27-30`, cppFlags only
`-std=c++20` at `:22`): patch adds `-ffp-contract=off` to both
`flitzsound_core` and `flitzsound_jni` there. The root-CMake Android
CI job (`.github/workflows/ci.yml:279-285`, NDK toolchain) is covered
by the root patch (NDK Clang matches the Clang branch). Windows
WinUI app is C# (`apps/windows/FlitzSound.App/FlitzSound.App.csproj`,
no native compile; consumes the CMake DLL) — nothing to pin there.
Deliberately not added: `-fno-fast-math` (checker/checklist require
contraction-off + no fast-math in the recorded flags; §3 verifies
absence in compile commands instead of silently counteracting user
flags) and any `-march` change.

Verification (scratch only, exact exit codes):

- `git apply --check fp-pin.patch` on pristine scratch copy of
  `ed230ad`: **exit 0**. `git apply`: exit 0.
- Configure-only (no compile): `cmake -S . -B /tmp/w210t3-build
  -DCMAKE_BUILD_TYPE=Release -DFLITZSOUND_BUILD_SHARED=ON
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON`: exit 0; **10/10 TUs** in
  `compile_commands.json` carry exactly one `-ffp-contract=off`
  (core×3, CLI, tests×3 incl. C TU, shared-core recompiles×3), no
  fast-math token.
- Override probe: configure with
  `-DCMAKE_CXX_FLAGS=-ffp-contract=fast`: exit 0 and the target pin
  appears **after** the user flag on the codec.cpp command line
  (`… -ffp-contract=fast -O3 … -ffp-contract=off -Wall …`), so the
  pin wins as last token. (Header must still not record the fast
  token — checker rejects it regardless, `:287-290`.)
- `python3 tools/d7d4_gate_check.py --self-test` in repo: 68/68, exit 0.
- GPU configure attempted: **exit 1, Vulkan SDK absent on this VM**
  (`Could NOT find Vulkan`) — GPU target lines are apply-checked
  only; first real configure is CI's gpu job (`ci.yml:357-358`).

## 3. S1 execution checklist, updated with FP-pin precondition

Ordering correction vs wave209 framing: the pin is a **pre-S0**
precondition, not merely pre-S1. S1 exit is flag-off byte-identity vs
S0 (`docs/D7D4_CHECKLIST.md:339-340`); if S0 refs were captured
unpinned and contraction was occurring (ARM64/Clang-default-on, or
any `-march` with FMA), landing the pin between S0 and S1 would
break that identity through no S1 fault. Land pin first, or discard
and re-capture S0 after it. Never mix pinned/unpinned refs.

Preconditions (all before S0 capture):

1. Land `fp-pin.patch` (or reviewed equivalent) on `main`; exact-head
   CI green on Linux + Windows (MSVC `/fp:strict` first real compile)
   + Android + GPU jobs before claiming the pin works anywhere but
   Linux/GCC configure. No release/tag implication.
2. Reconcile or explicitly scope the F7 `/fp:precise` text
   (`docs/F7_F1_SPEC.md:1259-1260`) so no future gate copies it.
3. Gate build configured fresh (no reused build dir):
   `cmake -S . -B <fresh> -DCMAKE_BUILD_TYPE=Release
   -DCMAKE_EXPORT_COMPILE_COMMANDS=ON`, **no** `CMAKE_CXX_FLAGS`/
   `CXXFLAGS` FP or fast-math tokens (checker rejects them in the
   header even if overridden in effect).
4. Preflight asserts from `compile_commands.json`, not the header
   string: every TU's last fp-contract token is `-ffp-contract=off`
   (MSVC: `/fp:strict` in the VS project/compile line), zero
   fast-math/`/fp:fast`/`-Ofast` tokens, compiler name+version and
   arch recorded; header `compiler_flags` then copies that reality
   (`D7D4_CHECKLIST.md:126-127`).
5. S0 as checklist (`:292-302`) on the pinned binary: HEAD recorded,
   `e58378d..HEAD` baseline re-anchored (now including the pin commit
   in the wording), flag-off refs on conformance PCM + primary-12
   crops at e6, manifest hash re-verified
   (`5f5b67ac…a407`, `:139-141`), denominators committed
   before any lanes-on read.

S1 proper (unchanged scope, `D7D4_CHECKLIST.md:304-340`; call sites
per wave209/track3 §1): `EffortParams.try_echo/try_phase4` via
EncodeOptions+CLI, explicit bools on `encode_frame`/
`encode_frame_plain`, propagation to whole-file incl. e10 epoch
partitions, sparse-PCM inner frames, `StreamEncoder`,
section-measure A/B identical both arms, forced-off in `dp_params`,
C API unexposed, `mode_out` 5 = phase-4, dump fields always-present
version 1 + old-reader test, strip-on-entry mirror, effort<6
silent-0 with requested/effective recorded separately,
`checkpoint_policy` per header rules, no `kEncoderSearchVersion`
bump at S1. Exit: flag-off byte-identity vs **pinned** S0; flag-on
with no lane code also byte-identical; checker self-test green;
exact-head CI green before any "done" claim.

## 4. Unverified / open

- MSVC `/fp:strict` compile + any perf cost (strict implies
  except/fenv semantics): unverified here, first evidence = Windows
  CI after landing. Same for Android NDK configure (no NDK run here;
  apply-check + Clang-branch reasoning only), GPU targets (no Vulkan
  SDK), clang-cl (`MSVC` true in CMake; `/fp:strict` acceptance
  assumed, not tested), IntelLLVM/other compilers (patch warns,
  unpinned — barred from gate use until a spelling is verified).
- Byte impact of pinning vs current unpinned builds: unmeasured.
  Expectation of no change on x86-64 baseline is reasoning, not a
  result; S0 re-capture after landing is the measurement.
- Patch is scratch-only per task; landing decision and timing
  (queue is behind form-2/AI-449 per wave209) stay with
  coordinator/Greg. If `CMakeLists.txt` moves before landing,
  re-run `git apply --check` against the new head.

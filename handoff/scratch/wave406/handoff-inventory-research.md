# Handoff inventory — local-only FlitzSound research designs (wave406)

Date 2026-12-31. Repo read-only for this inventory; head at inventory
`11459e9` (wave406 SUMMARY), remote only `main`, 0 PRs/tags/releases,
tree clean except untracked `inherit-form2-3c5ddee`. Paths relative to
`~/workspace/flitzsound-work/`. SHA-256/bytes measured at inventory time.
Classification: **landed** = in repo at head; **to-bundle** = scratch that
must travel with handoff / land later; **superseded** = replaced by a named
successor (keep for provenance, do not execute); **excluded** = duplicates/
copies/audits not to bundle. No compression gain is claimed by anything
below beyond numbers already in repo docs. Standing scale: frozen held-out
33 e8 pre-h48 pin `2c671d4` = 90,411,667 B; 0.02% = 18,083 B (kill
≤18,082 B), 0.05% = 45,206 B, 0.10% = 90,412 B. Queue after form-2 KILL
verdict + preview clean break: e5/e8 re-measure → e9 probe → corpus-449
union-aware h48 → D7+D4 → D5 → F7/F1 → E2; G/H behind that; new H
preregistrations stopped wave384 until form-2/re-measure/e9/ai449 report.

## 1. D7/D4, D5, F7/F1, E2 — designs landed, implementations queued

| Path | Bytes | SHA-256 | Note |
|---|---:|---|---|

| `FlitzSound/docs/D7D4_EXACT_TRIAL_DESIGN.md` | 46,826 | `2e450fdb081cbaaa76d89b637df60e0b3a2b686a9d91d90abc5c8e1088843ca5` | landed; D7 sparse-echo + D4 future-context exact-trial design, pre-S0, nothing integrated |
| `FlitzSound/docs/D7D4_CHECKLIST.md` | 24,782 | `9d5a666906e7c3f1bf845344d06c569123aa092b03979c2f7835692825df9b86` | landed; S0–S10 checklist/gaps |
| `FlitzSound/docs/D5_DESIGN.md` | 47,963 | `c32b180805e8860250c47c9b957ebc4cc4f1f185de6a88b3c3a2f06c49c07305` | landed; pitch-neighbour, §12 amendments binding |
| `FlitzSound/docs/E2_DESIGN.md` | 44,446 | `3277439913147594c352f49284fef803c44ffad4d6464edda0e077b5f15941ca` | landed; hybrid sparse geometry, partial freeze, S7 re-freeze required |
| `FlitzSound/docs/F7_F1_SPEC.md` | 289,722 | `d9127b30554eb69ed816a41804ade9407cf52b97aebd5e49773cba59f143e535` | landed; F7 shrinkage + F1 IRLS screen spec, §2.61 latest amendment |

Criteria (preregistered in the landed docs):
- **D7/D4**: screening D7 −0.140% honest transfer, D4 −0.099%. Each lane
  independently: integrate only if paired whole-file stage-1 (primary-12)
  ≥0.02% and stage-2 (remaining 20, excl. 76_komiku) aggregate ≥0;
  D4 dump-level transfer <0.02% kills before whole-file. Flag-off must be
  byte-identical; checkpoint manifest v2 already binds `try_echo`/
  `try_phase4` (landed). Pre-S0 precondition: FP pin `/fp:strict`
  everywhere (wave384, superseding F7 `/fp:precise`); known defect: checker
  requires `-ffp-contract=off` which CMake never sets.
- **D5**: screening −0.134% over pitch-1 (662/1,372 blocks). Gate stage-1
  ≥0.02%, zero unexplained regressions, stage-2 (20 tracks) aggregate ≥0,
  else revert unshipped. After D7+D4, before F7/F1.
- **F7/F1**: F1 hypothesised 0.02–0.10%, F7 0.00–0.03%, nothing measured.
  Encoder-only, kinds 3+5 v1; integrate iff frozen-33 exact ≥+0.02% with
  zero format/decoder change. Wave384 adjudication: report-only cost, no
  v1 cap, calibration ≤0.10% ceiling deleted (dump ≤4 GiB / RSS ≤2 GiB
  budget, stop-and-replan), no e8 pre-gate, integration e8+ only, formal
  FTO gates release only. Screen after D7+D4 + D5 verdict + 3-track dump
  calibration (~637 MB raw bound).
- **E2**: screening −0.160% admitted vs weak OLS-16+Rice (Kimiko-led
  −0.481%); planning 0.00–0.04% whole-file vs 0.02% gate. Order-code 33
  escape, warm-up need=256, exact admission vs final incumbent. S7 starts
  only after F7/F1 screen verdict + S7 re-freeze (pin + survivor-state row).

Scratch deltas (to-bundle; none landed, re-anchor before use):
| Path | Bytes | SHA-256 | Note |
|---|---:|---|---|

| `wave208/track2/stack/0002-d7d4-s1-prereg-readiness.patch` | 1,421 | `d73b05bf018f9cf915fe042d856126ea65bda49463bfaa6d7c6893150cac1022` | to-bundle; S1 prereg-readiness patch |
| `wave210/track3/fp-pin.patch` | 5,322 | `bd94f92450bb6eb0fadb75d9f4f438784310d7ef14b66a9b1d4a5cc9a2f54c5b` | to-bundle; FP-pin patch (verify vs /fp:strict decision) |
| `wave210/track3/REPORT.md` | 9,403 | `e07cd626d3fccdea1aaa205cac040b80107869c1bc87821d6cedeb83732c9eab` | to-bundle; FP-pin report |
| `wave349/track4_d7d4_gate_check.patch` | 5,865 | `2e0c8bef7409fa21b95366e517b0782a299ca246c46e3e1915c4fd313a241319` | to-bundle; gate-check fail-open fixes (zero pin/hash, MSVC /fp:strict) |
| `wave199-d7d4/d7d4-compiler-flags-fastmath-components.patch` | 2,262 | `46e0a1b849f4ba0e7c814296fd91b7f9f7cbf1c74957aaa042a6904fa119816c` | superseded-check; early flags patch, verify against fp-pin |
| `wave384-decision/track5-decisions/REPORT.md` | 18,143 | `864163aa37577faac88723c067afa49b1bdaebe83e4f1e6ac03e8de23fbc1da2` | to-bundle; wave384 adjudications incl. F7/F1, G3, H13 (see §4) |

Excluded: the many byte-identical copies of the five landed docs under
`wave*/**/scratch*/`, `btest/`, `patchwork/`, `wt/`, `tree/` (e.g.
wave204-audit, wave210–219 scratch, wave389-f4-draft, wave403 tree) —
repo copies above are authoritative; do not bundle copies.

## 2. G1–G10 (brainstorm round 6)

Origin + ranking: `wave161-brainstorm/REPORT.md`. General gates there:
offline/screening continue ≥0.10% ideal bits; exact whole-file kill
<0.02%; integrate ≥0.25% held-out or bundled with a format change.
Status: none run/integrated; G1/G3/G4 developed further (below), G2/G5–G10
remain round-6 designs only, behind D/F/E queue.

| Path | Bytes | SHA-256 | Note |
|---|---:|---|---|

| `wave161-brainstorm/REPORT.md` | 18,716 | `f2f20536e551265b14aaa9fa261489ff41b9fb51af83bd152da2aa91c0f9e9a1` | to-bundle; G1–G10 definitions, screening tests, kill gates, ranking |
| `wave175-g1/DESIGN.md` | 37,704 | `78771d9e88f438fbad478ddc888259d6749ac9f5435217659a3b67cd143ee30b` | to-bundle; G1 authoritative design/preregistration |
| `wave176-gseries/DESIGN.md` | 28,111 | `4023b24a456c9627513f2f14c0234cd26a28270fbddf92713daefa8c9a37b898` | to-bundle; G3 authoritative design (pre-wave210 freeze) |
| `wave184-gtrack/REPORT.md` | 24,879 | `18126e8f2b013c54bc5f569f6670cb95bbe28fd8d41134a8b54f9bd95117d4a0` | to-bundle; G-track consolidation/status |
| `wave185-g4g1/REPORT.md` | 37,051 | `8f22eb06f8a1df5a82c784a0c5838959d68d5fd1396081579dbcd6c220a10e54` | to-bundle; G4/G1 status |
| `wave191-gtrack/REPORT.md` | 24,705 | `59b92420125f1001f174b2fe8ac61d6fd04bcc833d9d3245fc851b8e40e00fab` | to-bundle; G-track status |
| `wave198-design/PREREG_G4_STEP0_ORACLE.md` | 20,808 | `dcdc2ecf3889ecea11b84e22fdb2c9f57a129dd0eaab20b44a5ec8b7c1af6466` | superseded by wave199 revised |
| `wave199-design/PREREG_G4_STEP0_ORACLE_REVISED.md` | 21,633 | `e153fb4051e8c051d46dc6ea140a88ae32484ef9581f0c4dc1be227968a14298` | to-bundle; G4 step-0 oracle preregistration (revised) |
| `wave210/track5/REPORT.md` | 21,637 | `ba50bd6f9db66bdacd94c28571af3f60f7d0b65dcde824450d659bd88ab237cd` | to-bundle; G3 grid-DP design frozen wave384 |
| `wave210/track5/g3_arith.py` | 1,506 | `615c46e97a81cec5b97511c4d8dbaec29065e589c65ce9fc7e8eceb2a687c059` | to-bundle; G3 span arithmetic |

Per-item criteria:
- **G1 distribution-parameter MLP** (rank 2): offline kill <0.10% of
  validation admission bits `A_val` (worst of 3 seeds; scale-only ablation
  must re-clear 0.10%), exact-leaf kill <0.05% of `A_val`, heldout-118
  whole-file kill <0.02%, integrate ≥0.25%. No training run.
- **G2 sparse-correction hyperprior**: kill net <0.05% ideal bits
  validation; exact <0.02%.
- **G3 variable-length frame DP** (frozen wave384 as wave210 grid-DP;
  original rate-scaled form not executable): Stage A tier/2 (457 spans/33,
  2.7875×) kill <0.02%, advance only ≥0.05% (0.02–0.05% measured-not-
  advanced); Stage B tier/4 (1,698 spans, 8.764×) cost pre-accepted only
  if Stage A ≥0.05%; integrate-candidate only ≥0.10% vs best equal-geometry
  control plus section-ON ≥0.05% and generalisation gates. Earlier
  wave176 step-0 kill <0.05% is superseded by this freeze.
- **G4 surrogate-guided search** (rank 1): kill <20% trial saving at equal
  exact bits AND <0.02% exact gain at equal budget; step-0 oracle kill
  <0.05% vs best equal-cost control (wave199 revised prereg).
- **G5 integer coefficient lattice**: kill <0.02% whole-file exact; after
  F7/F1 verdict.
- **G6 forensic grid lane**: per-signature prevalence kill <2% tracks and
  <0.5% corpus bytes; slice exact kill <0.02%.
- **G7 integer lifting wavelet**: patent/FTO precondition to any build;
  screening kill <0.3%, exact kill <0.02%, decode cap ≤8 incr. MACs/sample.
- **G8 partial-track sinusoidal**: kill net <0.1% ideal bits tonal slice;
  exact <0.02%.
- **G9 conditional sign coding**: kill <0.05% ideal bits.
- **G10 residual reordering**: kill <0.05% ideal bits; decoder-derivability
  proof required before exact trial.

## 3. H1–H222 preregistrations

Common gate (unless a file states otherwise): kill ≤18,082 B, advance
≥45,206 B on 90,411,667 B proxy (0.02%/0.05%); standing rule wave384:
0.10% proxy / 0.05% exact-advance / 0.02% kill. Status: H9 killed
(falsifier bound 0 bits, validation-87), H11 killed at gate, H12 killed
(r1=0.00593% vs 0.02%), H5 undecided/unexecutable as preregistered
(validation look unspent), H1 undecided pending gated re-encode (kill if
side-info S<72,332 B; step-1 kill <0.02% validation rate, advance ≥0.05%),
H10 duplicates queued F1 (do not run separately), H13 undecided
(val87 proxy r1=0.0767% <0.10% proxy bar, bar stays; exact kill ≤18,082 B /
advance ≥45,206 B, no retroactive fitting), H14–H222 preregistered NOT RUN
(H14 denominator flaw fixed pre-run wave340, ~0.098% spurious; H115–H138
initially pin no incumbent). Modal kill ~85% where estimated. Appendix A
maps every H number to its authoritative file with hash; batch files
(H115+) contain 4–8 preregistrations each — hash is per file, repeated.
Registry for H1–H138:
| Path | Bytes | SHA-256 | Note |
|---|---:|---|---|

| `wave328/track-b/registry_h1_h138.tsv` | 15,589 | `05700e4c04661824ef78ead6ddc1670e981bdfdfa210e3f280788c3bd8802428` | to-bundle; H1–H138 titles+sources, 138/138 |
| `wave211/track5/REPORT.md` | 21,356 | `88609235dc34e52808abae52daf8a30c2917a76a0a03efa136763c693c03c6d8` | to-bundle; H1–H8 origin/ranking |

## 4. Re-measure prep (wave401) + e9 probe preregistration

| Path | Bytes | SHA-256 | Note |
|---|---:|---|---|

| `wave401/track-remeasure-prep/REPORT.md` | 17,635 | `d0e6c1ab9fdbb65e5c196d47ebdce788730e55dad574fa6d13f7a0ead942c172` | to-bundle; AUTHORITATIVE prep, governs over wave385 where they conflict |
| `wave385/track6-compression/RUNBOOK-remeasure-e8.md` | 9,038 | `dc6a19114df9bb98d228fac13152a27fa0f0ddc350da31dbc035a1387630fefe` | superseded in part by wave401 (clean-break adaptations); keep for provenance |
| `wave385/track6-compression/PREREG-e9-probe.md` | 7,057 | `e45095d95be8884e587eb7e46ab080dd35d0dcd0394dfa40bea56c8628cbab73` | to-bundle; e9 preregistration, decision rule unchanged by wave401 |
| `wave385/track6-compression/REPORT.md` | 6,130 | `7fdd9133a09540373c1e0aca37197bf298627e18bb625f2d53e6002d59b0fdb5` | to-bundle; queue order/gap context |

Status: nothing executed. Blocked only on (a) coordinator declaring pin
after serial landings quiesce + exact-head CI success, (b) RAM preflight
(MemAvailable ≥1.5 GiB sustained 5×30 s to start a file; pause <1 GiB).
Sequence: pin+PIN.txt → build once → preflight A (33 WAV PCM SHA vs
receipt; wave385 decode-proof obsolete post-clean-break) → preflight B
(checkpoint byte-identity e5/e8, overwrite refusal) → **Balanced e5 33/33
first** → **Archival e8 33/33** (names `incumbent-e8-<pin7>`, retires
90,411,667 B reference) → e9 probe 11/11. Explicit `--effort` mandatory
(default now e5). TableVersion +44 B/file (+1,452 B/33) charged gross,
never subtracted; ambiguity zone [0.0484%,0.05%) reported both ways.
e8 hook: gross gain vs 90,411,667 B <0.05% (<45,206 B) ⇒ D7+D4 move ahead
of corpus-449. Budgets: e5 hours, e8 order 2–3×10^5 job-s (days), e9
order 10^5–10^6 CPU-s (halt/re-decide if file-1 implies >10^6; never
shrink the 11).
**e9 decision rule** (G=(S11−e9_11)/S11, once at 11/11; S11≈28.6 MB
illustrative): G≥0.30% (≥~85.8 kB) search slope real, e10 probe
preregistered before new format lanes; 0.10%≤G<0.30% (~28.6–85.8 kB)
ship e9 archival, no e10; G<0.10% (<~28.6 kB) kill DDS-budget work.
Slice-regression guard; priors: crops −0.933% 11/11 vs full-excerpt
−0.020% older stack. The 11 are listed verbatim in both docs; bumbler
not re-added.

## 5. Preview/release remaining items

Wave384 decision reports (to-bundle, provenance for adopted verdicts):
| Path | Bytes | SHA-256 | Note |
|---|---:|---|---|

| `wave384-decision/track1-benchmarks/REPORT.md` | 23,332 | `038dc3252820eddba8a7f7a536fe125643feef4b7b793cff4969c6e117d919f8` | to-bundle |
| `wave384-decision/track10-f3-draft/REPORT.md` | 8,229 | `4633d751c7cab407277b9b11669110fdc9ca549ea56082e54fba8448ea184c76` | to-bundle |
| `wave384-decision/track11-f3-landing/REPORT.md` | 2,949 | `ad04c0e1d9a8b19d4f65579d4b0a45a063426d0ab3c5ae04cccc077f80e50a67` | to-bundle |
| `wave384-decision/track2-codec-release/REPORT.md` | 13,783 | `0152714a228906b337f9e6416a45d8ebf8bbcc8371ed1ee1406011426b2ca961` | to-bundle |
| `wave384-decision/track3-players-release/REPORT.md` | 18,844 | `88518be3f460121c379718872fd5e45b8a79d9c6adabac0adeb4e73fbfed18bd` | to-bundle |
| `wave384-decision/track4-form2-decision/REPORT.md` | 13,592 | `c946efc83c9f748f13092bef66b5d5c9f75874f2099c45d2b0f52a42488f4e60` | to-bundle |
| `wave384-decision/track4-review/REPORT.md` | 8,647 | `2edce2b8daba03061d8e6ca763b3b204ab1ef20e27159b5aa4023fa562277c9f` | to-bundle |
| `wave384-decision/track5-decisions/REPORT.md` | 18,143 | `864163aa37577faac88723c067afa49b1bdaebe83e4f1e6ac03e8de23fbc1da2` | to-bundle |
| `wave384-decision/track6-devils-advocate/REPORT.md` | 21,626 | `6811969f6263ac38c98c4501a4733e72fd36bccd1e1280282cf22d867e851573` | to-bundle |
| `wave384-decision/track7-benchmark-execution/REPORT.md` | 17,107 | `697d52c77667e0f9d0454aa61175c7f4008d03e1f00c7839fd069c807cb131b7` | to-bundle |
| `wave384-decision/track8-gap-closure/REPORT.md` | 11,538 | `3ea5f387d93d024fd329a6c23b03a073ca373c126a126bf701b3a11d8b6757f4` | to-bundle |
| `wave384-decision/track9-release-engineering/REPORT.md` | 15,572 | `e9a948d079618fa9b77f26bdda9542e3f040364ae0fcea1884f340cd1c7765ef` | to-bundle |

Adopted wave384 verdicts: internal alpha, not release-ready; v0.1 preview
(explicitly not stable) before v1.0, players later; presets Fast=e3
provisional / Balanced=e5 default / Archival=e8 (e8 headline retired);
Public Benchmark Protocol v1 (full tracks, validation-87 public dev,
heldout-118 one-shot, strongest competitor settings; 33-excerpt number
internal only); 'best-in-class/world's best' banned until OptimFROG, Sac,
TAK, ALS beaten on full tracks/diverse corpus/untouched held-out/
outsider reproduction. Gap numbers: closing OptimFROG 1.133%
(1,024,342 B, plausibly closable), Sac --high 16-bit 6.020%
(2,618,568 B, needs step-change); screening % never summed.

Landing order + preview sequence:
| Path | Bytes | SHA-256 | Note |
|---|---:|---|---|

| `wave394/track3-landing-order/REPORT.md` | 26,194 | `acf02b1c83f9b5eabd6035955fc88300abee5c391022875933540faddc2e3363` | to-bundle; steps 0–19, rollback/stop rules; partly executed, see status below |
| `wave391/track-preview-sequence/REPORT.md` | 17,394 | `5aa636449fb105806cba2aebcb59bf9f1ff6427b98565f73ce0d35b92895b14f` | superseded-as-plan by execution; provenance |
| `wave393/track3-preview-rehearsal/REPORT.md` | 11,303 | `c66cb08e91fe93a2bd9be905235f002f0f37a09e547381c903edb83a35a5f108` | superseded-as-plan by execution; provenance |
| `wave385/track3-preview/REPORT.md` | 18,697 | `a23895ec0e42cc3cfb49c259884976c88edc891a8503215f97025ba691b9286e` | landed in substance (Tranche A/B); provenance |
| `wave385/track3-preview/01-table-version-leniency.patch` | 48,646 | `08281d29616ca322df81a83821b9c8bfdcee1a8f1f674bb1fbbca977cfb3a675` | landed (Tranche A 5e6854e); excluded from bundle except provenance |
| `wave385/track3-preview/02-cli-safety-profiles.patch` | 39,243 | `d394fa65297f2712672ab765463f902e73d1451a046f404bbddfee5ee4e67aac` | landed; provenance only |
| `wave385/track5-release-eng/REPORT.md` | 9,390 | `8b608813664c73bb2c687bbbced20633a4f382b20f186cb67ffabc63729109f2` | landed in substance (Tranche B); provenance |
| `wave401/SUMMARY.md` | 2,848 | `3ad4423fe8e5b05509b7dc029700229389464df1d09bdbbf417e1a4c8d91e167` | landed record: ai449 A/B/C + insets |
| `wave406/SUMMARY.md` | 2,969 | `6f4a4cca1883f57345af7e6cd9606f4df2bc78d5934b4144feea6263621bf99e` | landed record: player T5 + benchmark blockers 84 |

Executed since wave394 (exact-head CI success 50/50 each, per SUMMARYs):
step 0 verdict KILL (1539150), Tranche A 5e6854e, B abe5641→fb5fe27,
C 64001fb (SDK36), benchmark harness 0290105, ai449 A 2f5a0b7 / B ff2ada5 /
C 1a01b46, insets ff7b97f, player T1–T5 (P1–P80, T5 head a9cbb17),
benchmark blockers 469→84 (frozen:false; B3/B5 filled, ffmpeg/ffprobe
pins filled; remaining alac/tta 14 + monkeys/optimfrog/sac/wavpack 69 +
FlitzSound pin + freeze flip; confirmation run not dispatched).
**Remaining**: player T6 P81–P100 → T7 P101–P120 → T8 P121–P143 →
T9 P144–P160 (provenance: wave379 re-anchored tail, P149/P150 recreated,
P151 regenerated) → T10 audit fixes P161+ (wave383-F1 bit-perfect readback
before store submission) → T11 remainder; benchmark corpus/pin freeze →
`--require-frozen` rc0 → 3-track pilot (ratios never quoted) → validation-87
run; step-19 blockers: picture-dimension refusal, named-hardware speed
receipt + e5 headline ( §4), README status rewrite, docs-cleanup decision,
licence/patent stance, Greg-only Partner Center/Play Console/keystore/
immutable releases/privacy URL. **No tag/release without Greg's explicit
authorisation; draft-first, his Publish click.** Compile-verified only —
no hardware claim for players.

## Appendix A — H1–H222 authoritative files

| H | Title (registry H1–H138; else file heading/SUMMARY) | Authoritative path | Bytes | SHA-256 | Status |
|---|---|---|---:|---|---|
| H1 | Predictive coding of leaf side-information across segments | `wave211/track5/REPORT.md` | 21,356 | `88609235dc34e52808abae52daf8a30c2917a76a0a03efa136763c693c03c6d8` | undecided |
| H2 | Causal mixture-of-experts prediction (per-sample gating) | `wave211/track5/REPORT.md` | 21,356 | `88609235dc34e52808abae52daf8a30c2917a76a0a03efa136763c693c03c6d8` | preregistered NOT RUN |
| H3 | Time-varying predictor: backward-adaptive refinement of transmitted LPC | `wave211/track5/REPORT.md` | 21,356 | `88609235dc34e52808abae52daf8a30c2917a76a0a03efa136763c693c03c6d8` | preregistered NOT RUN |
| H4 | Sparse long-lag tap predictor (early-reflection / delay taps) | `wave211/track5/REPORT.md` | 21,356 | `88609235dc34e52808abae52daf8a30c2917a76a0a03efa136763c693c03c6d8` | preregistered NOT RUN |
| H5 | Entropy-state inheritance + flush carry across segments | `wave211/track5/REPORT.md` | 21,356 | `88609235dc34e52808abae52daf8a30c2917a76a0a03efa136763c693c03c6d8` | undecided/unexecutable |
| H6 | Decoder-known residual conditioning: range truncation + predicted-value context | `wave211/track5/REPORT.md` | 21,356 | `88609235dc34e52808abae52daf8a30c2917a76a0a03efa136763c693c03c6d8` | preregistered NOT RUN |
| H7 | Monotone warp predictor (limiter/saturation-aware) | `wave211/track5/REPORT.md` | 21,356 | `88609235dc34e52808abae52daf8a30c2917a76a0a03efa136763c693c03c6d8` | preregistered NOT RUN |
| H8 | Inter-channel long/fractional delay alignment leaf | `wave211/track5/REPORT.md` | 21,356 | `88609235dc34e52808abae52daf8a30c2917a76a0a03efa136763c693c03c6d8` | preregistered NOT RUN |
| H9 | Exact-pattern segment modes | `wave211/track5/REPORT.md` | 21,356 | `88609235dc34e52808abae52daf8a30c2917a76a0a03efa136763c693c03c6d8` | KILLED |
| H10 | duplicates queued F1 (estimator+spectral; title in wave211 registry, not light-feasible) | `wave217/track2/REPORT.md` | 6,951 | `db7fe6d4a9b2acfb60d3fb4bc8a2bf6c53cea86808ee3b2135a6e93c040c4769` | duplicates F1 |
| H11 | Arithmetic-payload tail truncation (encoder-only, current syntax) | `wave216/track2/PREREG.md` | 2,848 | `8efa859bf8e768c56b95dd41aa406dbbc88ea557029e7a4317566c9b7f278db4` | KILLED |
| H12 | lag-windowed (bandwidth-expanded) autocorrelation LPC candidate | `wave217/track2/PREREG.md` | 4,036 | `e73f99fc2c34f8ca5f60c924eed9578d7513897e9e8ce92f21f29f3de8a989fc` | KILLED |
| H13 | nonlinear feature taps appended to the OLS leaf | `wave218/track5/PREREG.md` | 7,576 | `91b935b288a036188783fff9fb9e06570612093ffed61b58e9eac27adffb0a50` | undecided 0.0767% |
| H14 | time-reversed causal leaf: preregistered, NOT run | `wave219/track6/REPORT.md` | 9,481 | `0756d64175baa863cf6bdfa328f9980d408b92133b8b6d89bb0fd5dda7af7b56` | preregistered NOT RUN |
| H15 | fused sign pass conditioned on predictor trajectory | `wave220/track2/PREREG.md` | 9,525 | `6ff40aaab9df57494576154b344f4393b19cd8136cc06d8f6061d4fc14d0bbda` | preregistered NOT RUN |
| H16 | frozen population priors for cold-start entropy contexts | `wave221/track2/PREREG.md` | 4,977 | `85617ee46ec56b92d9bc531fb10785571bee0675d2ccaba981fc7665728378b8` | preregistered NOT RUN |
| H17 | nibble-symbol arithmetic residual lane | `wave222/track2/H17.md` | 8,928 | `20fd0c3641aae4cc1599c86604cc8f8a24ad6751269c0b2739de0cc94e6d2049` | preregistered NOT RUN |
| H18 | per-leaf transmitted mixer-weight menu | `wave223/track2/H18.md` | 10,940 | `2c38daeb27b96168aada86e152fb441a08bf492d4d30ac1986cbf4f8c056d011` | preregistered NOT RUN |
| H19 | per-leaf transmitted residual intercept (recentering menu) | `wave224/track2/H19.md` | 10,819 | `53f5702611ec119d45159c1d7ad4896b07b3ead5417c83b7e8ee50f8f788fbf9` | preregistered NOT RUN |
| H20 | per-leaf transmitted cascade stage-order permutation | `wave225/track2/H20.md` | 11,045 | `492b1e6e84cee0e9c20ba9bf22ef28feb8cbeb84ac74a33eeec6eb812ff23d6d` | preregistered NOT RUN |
| H21 | per-leaf transmitted bitplane adaptation-rate menu | `wave226/track2/H21.md` | 11,792 | `955b41f844db66cff4c540d999866257bc44d000b1e4f2a7bfc98563291328c2` | preregistered NOT RUN |
| H22 | per-leaf transmitted context-granularity menu | `wave227/track2/H22.md` | 13,120 | `0b45c7c950c45820471ff135a91aab153267ee63b3f3f5ce629301597c03ca77` | preregistered NOT RUN |
| H23 | per-group max-plane elision in enhanced bitplane leaves | `wave228/track2/H23.md` | 15,559 | `e0d9057f26815e53427c718bd8dca36b92da6eace31ceea93f2229610da6fa31` | preregistered NOT RUN |
| H24 | cross-band nonlinear (harmonic-generation) correction lane | `wave229/track2/DESIGN.md` | 17,317 | `e01368ed4d5feb92f9e47798ceadb14bf5f3e3012b660192015a47c5226694da` | preregistered NOT RUN |
| H25 | two-phase significance/refinement bitplane scan | `wave230/track2/DESIGN.md` | 17,915 | `2305bb3489b4cf10cd822d10862fec1390b8c1b2352753d089e883a43f7d122a` | preregistered NOT RUN |
| H26 | continuous decorrelation-coefficient trajectory k(t) | `wave231/track2/DESIGN.md` | 18,632 | `5bae43c8de1a37e6532d7b19d091395c63ec6314b72b321e03b44ca8e3c86ddc` | preregistered NOT RUN |
| H27 | zero-run token entropy lane | `wave232/track2/DESIGN.md` | 18,361 | `33fdd51c9fe393bfddfefed27c3cc2cec4aaad70e18c31fdea4d7de1be3bddb6` | preregistered NOT RUN |
| H28 | frequency-warped LPC predictor lane | `wave233/track2/DESIGN.md` | 19,090 | `79687504343308adbd4c3547bf407cd37284c2c36948399a64b31295bb2a2f16` | preregistered NOT RUN |
| H29 | median-clamped LPC predictor lane | `wave234/track2/DESIGN.md` | 19,697 | `e2149768f7056e9a351a13b80571e5641ff9cb48b10116dff910018d482fb200` | preregistered NOT RUN |
| H30 | pole-zero (ARMA) predictor lane | `wave235/track2/DESIGN.md` | 19,753 | `73518254de4d317030174070cb06ce72b345de9612dc2f73daad17bc98959208` | preregistered NOT RUN |
| H31 | Hilbert quadrature cross-channel predictor lane | `wave236/track2/README.md` | 21,001 | `81d9676a9eb82dcdbda8f5aeb157dd1aca8b814f66a4354dc909d8cf1e02f5fd` | preregistered NOT RUN |
| H32 | triangular-LFO modulated-delay predictor lane | `wave237/track2/README.md` | 20,228 | `62c5f8ddfa5bb7b5b9f2670b415bca5ebc98ffee2540228a3b678c0c67b5a29e` | preregistered NOT RUN |
| H33 | fractional-difference hyperbolic-tap predictor lane | `wave238/track2/README.md` | 23,267 | `08e1db0ad92a6ed432cd96c66d70a4681289e898512415934713922dfa2a8ac1` | preregistered NOT RUN |
| H34 | causal morphological opening/closing envelope-centre pull lane | `wave239/track2/README.md` | 26,958 | `333a947ce0f2b36c4a11507d9165562995487be2ddf90570f203d7cee61aecb1` | preregistered NOT RUN |
| H35 | Burrows–Wheeler suffix-sort residual permutation entropy lane | `wave240/track2/README.md` | 25,113 | `07f4668549f82ca41fb52fa278861a739ae86e3108e833bc1f0054ef5f96930b` | preregistered NOT RUN |
| H36 | decoder-derivable log-domain GARCH conditional-variance context lane | `wave241/track2/README.md` | 27,018 | `c8fabad4d3fb067bc802cc5d6e1cc932c783d96e2b8de3fd8db6b20692b48b51` | preregistered NOT RUN |
| H37 | plane-start significance distance-transform context lane | `wave242/track2/README.md` | 29,537 | `04471b03e38591eb22e4fb319da4b3ba710b40040f268734430e34ab4500ec3c` | preregistered NOT RUN |
| H38 | dyadic interval set-partitioning significance-tree entropy lane | `wave243/track2/README.md` | 30,041 | `cdbbe7ec530b5512e5f6a929e9ca10785a08fa21da9abbdf736f20f1597843fd` | preregistered NOT RUN |
| H39 | MAP changepoint segment-age significance-density context lane | `wave244/track2/README.md` | 30,438 | `cd945dd626b544c407fc5a57308b47f79abfdd117fda505c065eb2864b96786e` | preregistered NOT RUN |
| H40 | block top-share magnitude-dominance context lane | `wave245/track2/README.md` | 33,370 | `d6cff4eb2c9c0bc8bd11d356cdbc9fc216a35fc23367ad3f835454a79f1560a0` | preregistered NOT RUN |
| H41 | plane-start left/right mass-asymmetry context lane | `wave246/track2/README.md` | 34,065 | `a005cef7b02e455ac5522ce63ea74ece2493e88d9152546f033b6d4a1255ed2f` | preregistered NOT RUN |
| H42 | plane-start own-magnitude-tier refinement-bit context lane | `wave247/track2/README.md` | 33,067 | `afdb12a0b930d518b7df8d508129c59d372096dfd7b2986318542b9bc4827910` | preregistered NOT RUN |
| H43 | leaf-position quartile significance-bit context lane | `wave248/track2/README.md` | 32,098 | `7338ee0b3fbb070b15b8e483eeab016edb6a062747fc1212c3aba695b8ec0ec5` | preregistered NOT RUN |
| H44 | same-plane previous-bit context lane | `wave249/track2/README.md` | 31,468 | `82f3ff9185cb884a42baea28cfa0cc58ebe2e8d54b1936fcdc209da88af2def3` | preregistered NOT RUN |
| H45 | next-sample higher-bit magnitude mirror second-model lane | `wave250/track2/README.md` | 22,200 | `65a45f6d6d33e40a2713e906d8a970cb7ff0695bcedcd4f790aaf19a8b9b0398` | preregistered NOT RUN |
| H46 | previous-bit signed model-surprise context lane | `wave251/track2/README.md` | 23,784 | `9538a8ff4c3034f1dd4f0a6e926fcdac155230435abcea17499798c60a5f205b` | preregistered NOT RUN |
| H47 | primary-context visit-gap (recency) context lane | `wave252/track2/README.md` | 24,649 | `9c09181e5aa48b883d7757c4f006e139ee82de4d9e0a9b98eca1ac3cc88a3f84` | preregistered NOT RUN |
| H48 | own parent-bit refinement context lane | `wave253/track2/README.md` | 24,935 | `8fa61223c353ea2943999c503ccf7217cc454e9d63281355932e19c1b0fa13eb` | preregistered NOT RUN |
| H49 | own-excess-over-neighbourhood-max refinement context lane | `wave254/track2/README.md` | 27,128 | `c785820e77a0bc9b12374be2f07baf67875663717ef762a8d4c5ab5c8f2fc791` | preregistered NOT RUN |
| H50 | Gray-coded zigzag residual bitplane lane | `wave255/track2/README.md` | 18,405 | `97547563dee496cc56bfb7f67297f6ad8a7ce1d12b5673ff3ba8abf1254a1f4e` | preregistered NOT RUN |
| H51 | per-leaf temperature (logit-scaling) recalibration of the final bit probability | `wave256/track2/README.md` | 20,161 | `9e71f23252f60d3184194d9c9412162ad236083601ac6e2b187bc4d34eb70c83` | preregistered NOT RUN |
| H52 | same-plane current-bit streak-length (semi-Markov duration) context lane | `wave257/track2/README.md` | 20,865 | `f228167a72dc0850dcc22eb87e2f27ae288c9fdfe9b544d8a581310310475aa6` | preregistered NOT RUN |
| H53 | per-context online prediction-bias cancellation (error-feedback correction of the predictor output) | `wave258/track2/README.md` | 23,119 | `5407b8527498df68f71829ffec3de862c250fc2ce09761cb3bd1f7ef0ee1ac91` | preregistered NOT RUN |
| H54 | mid-leaf entropy-context-state reset lane | `wave259/track2/README.md` | 12,612 | `2ba15b74d667d1f078e513bfccc3cb142f57d139b9a4d1d7cc6b84ade839147e` | preregistered NOT RUN |
| H55 | cross-channel magnitude-first sign-pair deferral lane | `wave260/track2/README.md` | 14,070 | `a2c2dc937a05b04685283646b83baf433584434f98f73787a43b5ec5ef8816ef` | preregistered NOT RUN |
| H56 | causal delay-embedding nearest-neighbour predictor lane | `wave261/track2/README.md` | 13,431 | `814a1c96b94e4ce318ef21a68ba65a7dcfcf2572e2f227b4862523ff34e99d5b` | preregistered NOT RUN |
| H57 | coset-syndrome sign-plane binning with magnitude-conditioned MAP recovery lane | `wave262/track2/README.md` | 15,788 | `4c069d5ebb7c89871533a2d64825a57a8d642b6f4120737d9d425bf92586910d` | preregistered NOT RUN |
| H58 | encoder-optimised signed-digit redundant residual representation lane | `wave263/track2/README.md` | 10,204 | `fc4a09edac9493ae43795e6fa04d1b322140b2d11ec0953cfc81db757a643bdc` | preregistered NOT RUN |
| H59 | sorted-residual gap + permutation-rank (sampling-without-replacement) entropy lane | `wave264/track2/README.md` | 10,816 | `6eb574c46709e4478da7eb747c208a84b8ff8780446bf09fbd775d3e7e7de046` | preregistered NOT RUN |
| H60 | modular wrap-around (circular-domain) residual remapping lane | `wave265/track2/README.md` | 12,717 | `7e996b7a7a3230608bc71ee8ff0f4d4b194091d415cb219c6d56e0791f0c7794` | preregistered NOT RUN |
| H61 | leaf-local parent-marginal partial pooling of ICM count states | `wave266/track2/README.md` | 13,626 | `81eccddef0f4575857f4d1b1a9f60d077ba71cbe672f1766014e133860cb007a` | preregistered NOT RUN |
| H62 | low-plane raw-bit bypass lane | `wave267/track2/README.md` | 14,256 | `a65a45a64f3864ea9aa93c1b5db5672e21b8195d67aa531b7323d3ddc8d0efb8` | preregistered NOT RUN |
| H63 | leaf-local linear prediction-gain ramp lane | `wave268/track2/README.md` | 14,100 | `61aed76af019436777f829fe63501e397d62193deba4cbe975fbf3ea48c52ed9` | preregistered NOT RUN |
| H64 | adjacent-pair two-coordinate quantized-coefficient exact-descent lane | `wave269/track2/README.md` | 16,230 | `404bb074a89dbeaa0002e746469b012848073ce994c57ca5f50616b427004bf7` | preregistered NOT RUN |
| H65 | greedy damped-sinusoid transient-atom residual subtraction lane | `wave270/track2/README.md` | 15,432 | `088801f6da4fe9a25a43a8dd21aca1e7bdb062e447b1171e7530bf6da358a7a2` | preregistered NOT RUN |
| H66 | leaf-local move-to-front residual-value recoding lane | `wave271/track2/README.md` | 18,075 | `33bc1973126944ed8f1d316eb3dea213e191ffa2d7db69c1af5a91d575f3a2ad` | preregistered NOT RUN |
| H67 | previous-residual 2-adic valuation (trailing-zero) context lane | `wave272/track2/README.md` | 16,852 | `ff45200da70e12c56adac63ad91eca87414c57e483a894d0d25a6a5371fd2b65` | preregistered NOT RUN |
| H68 | integer Haar lifting (sum-difference) transform on adjacent residual pairs | `wave273/track2/README.md` | 15,948 | `3d8da43c8631ac0b532596d6d08f23fde7d9ee6597788437b643525ca8f4bd65` | preregistered NOT RUN |
| H69 | diagonal previous-sample higher-plane bit context lane | `wave274/track2/README.md` | 18,188 | `6d201157456a97b76ae26f4f0fe6e987d802d75e713a5f14652fd5f42544e554` | preregistered NOT RUN |
| H70 | own higher-part popcount-threshold context lane | `wave275/track2/README.md` | 19,008 | `dc9f996ce8130cfd61866ea67f9b8e87cab4589be29bd65a7776d25e0d8d6888` | preregistered NOT RUN |
| H71 | residual sign-concordance gated sign-bit context lane | `wave276/track2/README.md` | 20,405 | `e5e3902e65e2cc81012cfb34fb02671d34eff101f8b490b0417a8e7333154d25` | preregistered NOT RUN |
| H72 | online running-median (quantile-tracker) magnitude context lane | `wave277/track2/README.md` | 20,035 | `8afb28693876ede7f95211bd575b22562e1eb45d9f18c2e2e6abd0d4ef8f26b5` | preregistered NOT RUN |
| H73 | decoder-derivable trailing residual excess-kurtosis (fourth-moment tail-heaviness) context lane | `wave278/track2/prereg.md` | 11,813 | `8e577db28c19fcce956e11efc1762c0c79c2ca924fe607b8556e6f8a2f48da62` | preregistered NOT RUN |
| H74 | decoder-derivable trailing residual lag-1 serial-correlation context lane | `wave279/track2/prereg.md` | 15,729 | `e2b897bd043b0be5277f6700bf2484d0199dc24a8d592e33e441792da804478c` | preregistered NOT RUN |
| H75 | decoder-derivable trailing half-window energy-slope (rising-energy) context lane | `wave280/track2/README.md` | 18,508 | `a5416f1db38a45d703f113a97d3f6c3f0844c1aba4faf3313e36c28beb7b0a16` | preregistered NOT RUN |
| H76 | decoder-derivable trailing residual cubic-asymmetry (third-moment skewness) context lane | `wave281/track2/README.md` | 19,785 | `2bb2c45a64a64ef2ab859af1658115affd3f86ac0de6939cb2ab2dbe3325e210` | preregistered NOT RUN |
| H77 | decoder-derivable trailing residual turning-point (local-extrema count) context lane | `wave282/track2/README.md` | 22,111 | `40aabbfd311901635de8c656283670317f59c397bb76fa035bbaf9673855337c` | preregistered NOT RUN |
| H78 | per-leaf LPC coefficient-vector linear interpolation (previous-to-current endpoint) predictor lane | `wave283/track2/README.md` | 22,967 | `128a851fe61d65636d9e431fcbf8b81c53cc1e3dbf9b5a58c9d6cf7fa5ee0b52` | preregistered NOT RUN |
| H79 | decoder-derivable trailing residual distinct-value count (alphabet richness) context lane | `wave284/track2/README.md` | 23,971 | `f67f6cd09e3f6615b073f9e0cf605ad50f66eda904949831ba4eb525a4c03dc7` | preregistered NOT RUN |
| H80 | decoder-derivable trailing residual mode share (modal concentration) context lane | `wave285/track2/README.md` | 27,031 | `99c941745f3867485b2940d6248c20bf17d01ceec35d1bbf442894da7ad0d994` | preregistered NOT RUN |
| H81 | decoder-derivable trailing residual ordinal-pattern Simpson concentration context lane | `wave286/track2/README.md` | 28,017 | `4ce3d919b5121fd86cd8ce7804d56c36f90fb3e93b34f85048a3e4ae60704f5f` | preregistered NOT RUN |
| H82 | decoder-derivable trailing residual sign-sequence Lempel–Ziv phrase-count complexity context lane | `wave287/track6/REPORT.md` | 29,693 | `b64d952e30b9865b0e4e0f4a2510e4364fb083f47b752a3872369fccc4d40570` | preregistered NOT RUN |
| H83 | decoder-derivable trailing residual exceedance-count dispersion (Fano) context lane | `wave288/track2/REPORT.md` | 29,454 | `d395a1151616081254ccf568f83103f366b3b95b6a509c083feccd13ed72b90b` | preregistered NOT RUN |
| H84 | decoder-derivable prediction term-cancellation-conditioned shrinkage predictor lane | `wave289/track2/REPORT.md` | 29,617 | `0144a2a9fcfc01d05f7946e6a9419eae8faa432cd4e76b002c5cff8fbe1a3a0f` | preregistered NOT RUN |
| H85 | decoder-derivable signal slope-streak-conditioned prediction-increment damping lane | `wave290/track2/REPORT.md` | 31,681 | `87887b594f9587c6bb4fd9101ad5607cd10b7613f659e193394dac38a10bf226` | preregistered NOT RUN |
| H86 | decoder-derivable local quantization-grid snapping predictor lane | `wave291/track2/REPORT.md` | 23,008 | `7e8c804d56a1906570407623ff702c50a8288e4623f216834841f676f6632d48` | preregistered NOT RUN |
| H87 | decoder-derivable trailing slew-rate (maximum-slope) prediction-increment clamp lane | `wave292/track2/REPORT.md` | 23,545 | `43bf4b0ce9bf565f4c16a4bb908a6302829bdcb8b884d8c39331a74dc33d48f3` | preregistered NOT RUN |
| H88 | decoder-derivable trailing observed-range prediction clamp lane | `wave293/track2/REPORT.md` | 26,044 | `2ad20367d624038fde5d5da702bf8600173a4acdebe55b038699c7adb6b18ab4` | preregistered NOT RUN |
| H89 | decoder-derivable alternating-difference (period-2 phase) prediction pull lane | `wave294/track2/REPORT.md` | 28,240 | `3a9d67d05d7e3e19688f1975c19800e709016f0bb571f3580746404124b16176` | preregistered NOT RUN |
| H90 | decoder-derivable exact-repeat plateau (held-level) prediction pull lane | `wave295/track4/H90.md` | 29,440 | `422aaac4002f8cc3928047ee12147839976de55f6c89a567fcb8084fe4d8f9f7` | preregistered NOT RUN |
| H91 | decoder-derivable geometric difference-ratio (exponential-approach) prediction pull lane | `wave297/track3/PREREG.md` | 27,627 | `5cf83ba932d1697b26c418e35de565f398d618c7c9a5415b7a111f4c086fb045` | preregistered NOT RUN |
| H92 | mirrored (reverse-sample-order) bitplane entropy scan, exact-admitted per leaf | `wave298/track3/PREREG.md` | 23,147 | `cc669c6793b39287614b335d245332189fa684f6d67fb9aaa59737408b49305d` | preregistered NOT RUN |
| H93 | decoder-derivable backward-adaptive Rice parameter (per-sample EMA scale tracking), exact-admitted per leaf | `wave299/track3/prereg.md` | 22,033 | `8a7ab4366f8c85a9dc79fa04844b145200837f03c9f42c25bfb4d8433f1b7f13` | preregistered NOT RUN |
| H94 | per-leaf exact-admitted residual first-difference (delta-of-residual) entropy lane | `wave300/track3/prereg.md` | 13,505 | `6901e6430891454c6577e072c6c758f7cc58c34e1511b46de76588e4d7d809bc` | preregistered NOT RUN |
| H95 | decoder-derivable lag-2 neighbour partial-magnitude context split, exact-admitted per leaf | `wave301/track3/prereg.md` | 13,659 | `d6212c4646285f9bcfd0d60656847be294f3748477c8850dd48ae9cb679b2699` | preregistered NOT RUN |
| H96 | adjacent-pair joint two-bit symbol coding with online odds-ratio coupling over the enhanced bitplane stack, exact-admitted per leaf | `wave302/track3/prereg.md` | 18,207 | `76e0a485409e18a60760e91dd01a5242c6a923fffd02b6b4bdff062581e18ca6` | preregistered NOT RUN |
| H97 | decoder-derivable cross-plane adaptation-state seeding (vertical ICM count inheritance) over the enhanced bitplane stack, exact-admitted per leaf | `wave303/track3/prereg.md` | 20,383 | `149f605ab9294ef92f002a88d21d1c6a83267af4bbb2436a07f276c7bd376317` | preregistered NOT RUN |
| H98 | dual-timescale ICM count-state mixing (fast shadow counts, geometric-mean blend) over the enhanced bitplane stack, exact-admitted per leaf | `wave304/track3/REPORT.md` | 20,112 | `a29b007ac4cd2af85be75a305e91ca673e3aef9a5b9559297ccfd89aed14d86d` | preregistered NOT RUN |
| H99 | online per-bucket affine logit recalibration after correction/local-max, exact-admitted per leaf | `wave305/track2/REPORT.md` | 21,845 | `3157e72a9dcf4371cc02f3e9ef4aad6819b44f179815d7a58a2f7d2e21fb8802` | preregistered NOT RUN |
| H100 | per-state hypergradient (IDBD) adaptive learning rate for the incumbent online affine logit stage, exact-admitted per leaf | `wave306/track2/REPORT.md` | 23,961 | `ec67aabdd821c3e2a7debc60b6bbcd6856c32b611f0f3f5e0e1422338053c876` | preregistered NOT RUN |
| H101 | Laplace posterior-variance predictive logit shrinkage for the incumbent online affine logit stage, exact-admitted per leaf | `wave307/track2/REPORT.md` | 27,392 | `bdcb45cc05486ebd877d8219a4a355ae7d9d16fd2fa1a5151725af7497c0c3e0` | preregistered NOT RUN |
| H102 | per-bucket discounted-log-loss Hedge (multiplicative-weights) reweighting of the fixed enhanced-bitplane component mix, exact-admitted per leaf | `wave308/track2/REPORT.md` | 16,089 | `98104c7de340fa89f31f23991f6e54c4c67096c8fc215bef17c17a09470aa451` | preregistered NOT RUN |
| H103 | significance-gated adaptation freeze for top-plane (transient) samples in the enhanced bitplane stack, exact-admitted per leaf | `wave309/track2/REPORT.md` | 11,891 | `8a4b66293a288090522e32b8c92e95b0ee67125715179abee569f0cd0a2acd2b` | preregistered NOT RUN |
| H104 | reversible integer Walsh–sequency transform of 8-residual blocks before the incumbent bitplane stack, exact-admitted per leaf | `wave310/track2/REPORT.md` | 8,051 | `b1ba3dd290edd8e5b34e76d12b0b121bfbfbce63b0b3066facdfa50bb3f41853` | preregistered NOT RUN |
| H105 | rail-distance bounded-support forced-sign elision in a fused sign/reconstruction pass, exact-admitted per leaf | `wave311/track2/REPORT.md` | 12,815 | `4f767ca5245dc94995f77de9c6eaa8f3923f84b1fa4376931986672272f7326c` | preregistered NOT RUN |
| H106 | final-cascade-stage rounding-residue bucket logit offset for low bitplanes in a fused pass, exact-admitted per leaf | `wave312/track2/REPORT.md` | 14,938 | `efd7223e679b370f95f58ac1d4b1162bd02032e3c547b6cf635eea3593ade663` | preregistered NOT RUN |
| H107 | final-cascade-stage weight-update-norm volatility bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf | `wave313/track2/REPORT.md` | 15,566 | `19bde6dae22bc7db6fe11f8b034322928f4dcec857545c54cad7fcd238717690` | preregistered NOT RUN |
| H108 | successive final-cascade-stage weight-update direction-alignment bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf | `wave314/track2/REPORT.md` | 19,972 | `5b6078370d338ce6d41a180edf88d2df15f7be2d231124e73b1c5ee731deaebf` | preregistered NOT RUN |
| H109 | final-cascade-stage tap-weight participation ratio (effective tap count) bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf | `wave315/track2/REPORT.md` | 21,443 | `cb0c7e88f769170dc9443b017e113eca15557f5a2d787f3e0e6b3605f3aa86e0` | preregistered NOT RUN |
| H110 | final-cascade-stage tap-weight lag-centroid bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf | `wave316/track2/REPORT.md` | 22,773 | `3d638c8b4bb6afa842cf82b70760473ec28ff2e990646943e43dbe3ca404953b` | preregistered NOT RUN |
| H111 | final-cascade-stage even-lag vs odd-lag tap-weight mass imbalance bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf | `wave317/track2/REPORT.md` | 24,477 | `49fcacc59c8acdc53f9831562b4415884d39af917fa56333e007af228b4b0ff9` | preregistered NOT RUN |
| H112 | final-cascade tap-weight signed-mass coherence bucket logit offset for sign and low bitplanes | `wave318/track2/REPORT.md` | 14,545 | `4869bd483130b8b9c01c70072762d6891592d2e0b4a9690520af7089e63f4039` | preregistered NOT RUN |
| H113 | final-cascade tap-weight alternating-lag signed mass (Nyquist-response ratio) bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf | `wave319/track2/REPORT.md` | 19,681 | `d42c44cd6a377ebb3ecfa101d817cb554099bcbb9f80078f5ff92f112b44a10a` | preregistered NOT RUN |
| H114 | final-cascade tap-weight total-variation roughness bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf | `wave320/track2/REPORT.md` | 20,196 | `c94100bf25f482bf81c2775f8b747179dd8699988ed709b10cb50df3b7d247aa` | preregistered NOT RUN |
| H115 | Per-leaf transmitted probability-quantization dither seed for arithmetic-coder probability rounding, exact-admitted per leaf | `wave321/track_b/prereg.md` | 9,831 | `ed593060e9f70936b2c95295724b326ffc477e8ac586cd67902b0c8e840dcd15` | preregistered NOT RUN |
| H116 | Bit-reversed (van der Corput) sample-order bitplane entropy scan, exact-admitted per leaf | `wave321/track_b/prereg.md` | 9,831 | `ed593060e9f70936b2c95295724b326ffc477e8ac586cd67902b0c8e840dcd15` | preregistered NOT RUN |
| H117 | Decoder-derivable trailing residual leading-digit (mantissa) context bucket for sign and low bitplanes, exact-admitted per leaf | `wave321/track_b/prereg.md` | 9,831 | `ed593060e9f70936b2c95295724b326ffc477e8ac586cd67902b0c8e840dcd15` | preregistered NOT RUN |
| H118 | Reversible integer 4-point cosine-like lifting transform of residual blocks before the incumbent bitplane stack, exact-admitted per leaf | `wave321/track_b/prereg.md` | 9,831 | `ed593060e9f70936b2c95295724b326ffc477e8ac586cd67902b0c8e840dcd15` | preregistered NOT RUN |
| H119 | Decoder-derivable prediction-addition carry-chain-length bucket logit offset for low bitplanes, exact-admitted per leaf | `wave322/track_b/RESULT.md` | 21,185 | `9ec417e0ef889a913361166691459699e68a117eff427d77481e823e74ccb956` | preregistered NOT RUN |
| H120 | Trailing zero-crossing-interval regularity (coefficient of variation) bucket logit offset for sign and low bitplanes, exact-admitted per leaf | `wave322/track_b/RESULT.md` | 21,185 | `9ec417e0ef889a913361166691459699e68a117eff427d77481e823e74ccb956` | preregistered NOT RUN |
| H121 | Trailing plane-0 bit agreement-rate (source LSB-structure) regime bucket logit offset for plane 0 and plane 1, exact-admitted per leaf | `wave322/track_b/RESULT.md` | 21,185 | `9ec417e0ef889a913361166691459699e68a117eff427d77481e823e74ccb956` | preregistered NOT RUN |
| H122 | Trailing residual Bowley quantile-skewness bucket logit offset for sign and low bitplanes, exact-admitted per leaf | `wave322/track_b/RESULT.md` | 21,185 | `9ec417e0ef889a913361166691459699e68a117eff427d77481e823e74ccb956` | preregistered NOT RUN |
| H123 | Component-decomposition: reversible integer median-filter harmonic/percussive split of the residual, both components exact-coded separately | `wave323/track_b/RESULT.md` | 16,251 | `f8062fb700d60903ccbf002cc1f471792cc3ef89b8fb403f56a0f3f037fa6b50` | preregistered NOT RUN |
| H124 | Pattern-library: within-file onset-aligned repeated-transient template subtraction with charged offset and integer gain | `wave323/track_b/RESULT.md` | 16,251 | `f8062fb700d60903ccbf002cc1f471792cc3ef89b8fb403f56a0f3f037fa6b50` | preregistered NOT RUN |
| H125 | Small-AI: tiny trained two-scale Laplace-mixture weight predictor from decoder-derivable spectral-flux features | `wave323/track_b/RESULT.md` | 16,251 | `f8062fb700d60903ccbf002cc1f471792cc3ef89b8fb403f56a0f3f037fa6b50` | preregistered NOT RUN |
| H126 | Pattern-library + small-AI: learned prototype predictor-coefficient library, leaf assigned to one of 16 frozen prototypes by 4 charged bits | `wave323/track_b/RESULT.md` | 16,251 | `f8062fb700d60903ccbf002cc1f471792cc3ef89b8fb403f56a0f3f037fa6b50` | preregistered NOT RUN |
| H127 | Component-decomposition: pitch-synchronous periodic/aperiodic split of the residual, both components exact-coded separately | `wave324/track_b/RESULT.md` | 17,580 | `3d39368af327c33983341613d3d8b49334978ab52f0abe77e26c876ea00dc010` | preregistered NOT RUN |
| H128 | Pattern-library: learned library of entropy-adaptation warm-start states, leaf initialized from one of 8 frozen snapshots by 3 charged bits | `wave324/track_b/RESULT.md` | 17,580 | `3d39368af327c33983341613d3d8b49334978ab52f0abe77e26c876ea00dc010` | preregistered NOT RUN |
| H129 | Small-AI: tiny trained stereo cross-channel coupling-coefficient predictor, quantized menu exact-admitted per leaf | `wave324/track_b/RESULT.md` | 17,580 | `3d39368af327c33983341613d3d8b49334978ab52f0abe77e26c876ea00dc010` | preregistered NOT RUN |
| H130 | Pattern-library + small-AI: learned context-remapping table library, leaf coded under one of 8 frozen context permutations by 3 charged bits | `wave324/track_b/RESULT.md` | 17,580 | `3d39368af327c33983341613d3d8b49334978ab52f0abe77e26c876ea00dc010` | preregistered NOT RUN |
| H131 | Component-decomposition: sparse-outlier plus clipped dense-core split of the residual, both components exact-coded separately | `wave325/track_b/REPORT.md` | 19,157 | `b725ffc1210a41b5e24e35ec804bda30198ec6f5630ff6e52cfe3d73fb6236ab` | preregistered NOT RUN |
| H132 | Pattern-library: learned gain-envelope shape library, leaf residual factored by one of 16 frozen envelope shapes with charged scale | `wave325/track_b/REPORT.md` | 19,157 | `b725ffc1210a41b5e24e35ec804bda30198ec6f5630ff6e52cfe3d73fb6236ab` | preregistered NOT RUN |
| H133 | Small-AI: tiny trained entropy-adaptation-rate predictor, quantized rate menu exact-admitted per leaf | `wave325/track_b/REPORT.md` | 19,157 | `b725ffc1210a41b5e24e35ec804bda30198ec6f5630ff6e52cfe3d73fb6236ab` | preregistered NOT RUN |
| H134 | Pooled-carrier: shared pool-header carrier (one frozen context-state snapshot + shared leaf-menu table), fully charged, per-file standalone fallback | `wave325/track_b/REPORT.md` | 19,157 | `b725ffc1210a41b5e24e35ec804bda30198ec6f5630ff6e52cfe3d73fb6236ab` | preregistered NOT RUN |
| H135 | Component-decomposition: per-leaf quadratic polynomial trend component with charged coefficients, detrended remainder exact-coded | `wave326/track-b/SUMMARY.md` | 21,505 | `aea0a47ee882cc6da483b9effd883000bd8064accacd28e262397c144655e064` | preregistered NOT RUN |
| H136 | Pattern-library: learned chirp/glissando frequency-trajectory template library, tonal component subtracted with charged phase and gain | `wave326/track-b/SUMMARY.md` | 21,505 | `aea0a47ee882cc6da483b9effd883000bd8064accacd28e262397c144655e064` | preregistered NOT RUN |
| H137 | Small-AI: tiny trained arithmetic-coder restart-interval selector, frozen restart menu exact-admitted per leaf | `wave326/track-b/SUMMARY.md` | 21,505 | `aea0a47ee882cc6da483b9effd883000bd8064accacd28e262397c144655e064` | preregistered NOT RUN |
| H138 | Pattern-library: learned periodic amplitude-modulation prototype library, periodic-divisor exact factorisation of the residual | `wave326/track-b/SUMMARY.md` | 21,505 | `aea0a47ee882cc6da483b9effd883000bd8064accacd28e262397c144655e064` | preregistered NOT RUN |
| H139 | Wave328 track-b — H139–H142 preregistrations (scratch only, NOT RUN) | `wave328/track-b/REPORT.md` | 13,409 | `c10e38d6770fa51a6252adc5f91eca6b6ab253a555a77acadfd77ffa64f7b75c` | preregistered NOT RUN |
| H140 | H140 — Pattern-library: grammar (Re-Pair-style) dictionary over quantized residual symbols, dictionary fully c | `wave328/track-b/REPORT.md` | 13,409 | `c10e38d6770fa51a6252adc5f91eca6b6ab253a555a77acadfd77ffa64f7b75c` | preregistered NOT RUN |
| H141 | H141 — Component-decomposition: polyphase even/odd split with charged interpolation-kernel menu for the odd su | `wave328/track-b/REPORT.md` | 13,409 | `c10e38d6770fa51a6252adc5f91eca6b6ab253a555a77acadfd77ffa64f7b75c` | preregistered NOT RUN |
| H142 | Wave328 track-b — H139–H142 preregistrations (scratch only, NOT RUN) | `wave328/track-b/REPORT.md` | 13,409 | `c10e38d6770fa51a6252adc5f91eca6b6ab253a555a77acadfd77ffa64f7b75c` | preregistered NOT RUN |
| H143 | Wave329 track (b) — H143–H150 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave329/hseries/REPORT.md` | 21,641 | `7e9d0cab75526d7f1e7562d198bf1f69fcd3e4a6b79da5bf42cd9656b88ae3bd` | preregistered NOT RUN |
| H144 | H144 — Pattern-library: learned harmonic-stack (chord partial) template library, stack subtracted with charged | `wave329/hseries/REPORT.md` | 21,641 | `7e9d0cab75526d7f1e7562d198bf1f69fcd3e4a6b79da5bf42cd9656b88ae3bd` | preregistered NOT RUN |
| H145 | H145 — Small-AI: tiny trained generalized-Gaussian shape-parameter predictor, quantized shape menu exact-admit | `wave329/hseries/REPORT.md` | 21,641 | `7e9d0cab75526d7f1e7562d198bf1f69fcd3e4a6b79da5bf42cd9656b88ae3bd` | preregistered NOT RUN |
| H146 | H146 — Component-decomposition + pattern-library: sparse learned atom dictionary, matching-pursuit subtraction | `wave329/hseries/REPORT.md` | 21,641 | `7e9d0cab75526d7f1e7562d198bf1f69fcd3e4a6b79da5bf42cd9656b88ae3bd` | preregistered NOT RUN |
| H147 | H147 — Pattern-library: cross-file learned percussion one-shot waveform library, instance subtracted with char | `wave329/hseries/REPORT.md` | 21,641 | `7e9d0cab75526d7f1e7562d198bf1f69fcd3e4a6b79da5bf42cd9656b88ae3bd` | preregistered NOT RUN |
| H148 | H148 — Small-AI: tiny trained decoder-derivable warm-start snapshot selector, no signalling | `wave329/hseries/REPORT.md` | 21,641 | `7e9d0cab75526d7f1e7562d198bf1f69fcd3e4a6b79da5bf42cd9656b88ae3bd` | preregistered NOT RUN |
| H149 | H149 — Pooled-carrier only: pool as carrier for a shared shipped library asset, fully charged, per-file standa | `wave329/hseries/REPORT.md` | 21,641 | `7e9d0cab75526d7f1e7562d198bf1f69fcd3e4a6b79da5bf42cd9656b88ae3bd` | preregistered NOT RUN |
| H150 | Wave329 track (b) — H143–H150 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave329/hseries/REPORT.md` | 21,641 | `7e9d0cab75526d7f1e7562d198bf1f69fcd3e4a6b79da5bf42cd9656b88ae3bd` | preregistered NOT RUN |
| H151 | Wave330 track2 — H151–H154 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave330/track2/REPORT.md` | 22,200 | `035687be62bf198351c436be045b88d5762b7de83faa4b930245f9fc832ec4bd` | preregistered NOT RUN |
| H152 | H152 — Entropy context: decoder-derivable pitch-class (chroma) bucket logit offset for sign and low bitplanes, | `wave330/track2/REPORT.md` | 22,200 | `035687be62bf198351c436be045b88d5762b7de83faa4b930245f9fc832ec4bd` | preregistered NOT RUN |
| H153 | H153 — Component-decomposition: per-file mains-hum harmonic interference subtraction with charged frequency, p | `wave330/track2/REPORT.md` | 22,200 | `035687be62bf198351c436be045b88d5762b7de83faa4b930245f9fc832ec4bd` | preregistered NOT RUN |
| H154 | Wave330 track2 — H151–H154 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave330/track2/REPORT.md` | 22,200 | `035687be62bf198351c436be045b88d5762b7de83faa4b930245f9fc832ec4bd` | preregistered NOT RUN |
| H155 | Wave331 track2 — H155–H158 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave331/track2/REPORT.md` | 17,662 | `3d4f967c19a93beb401f6e60e1a3152286c808a25d2ecf6954df945e88f57269` | preregistered NOT RUN |
| H156 | H156 — Pattern-library: within-file refrain segment-copy reference (repeated section copied with charged sourc | `wave331/track2/REPORT.md` | 17,662 | `3d4f967c19a93beb401f6e60e1a3152286c808a25d2ecf6954df945e88f57269` | preregistered NOT RUN |
| H157 | H157 — Small-AI: tiny trained decoder-derivable predictor-order selector (frozen micro-MLP maps previous-leaf  | `wave331/track2/REPORT.md` | 17,662 | `3d4f967c19a93beb401f6e60e1a3152286c808a25d2ecf6954df945e88f57269` | preregistered NOT RUN |
| H158 | Wave331 track2 — H155–H158 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave331/track2/REPORT.md` | 17,662 | `3d4f967c19a93beb401f6e60e1a3152286c808a25d2ecf6954df945e88f57269` | preregistered NOT RUN |
| H159 | Wave332 track2 — H159–H162 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave332/track2/REPORT.md` | 19,763 | `4688023f12f81fe3e0f857a5578ce211e68d55d6347fae014b193a683090e587` | preregistered NOT RUN |
| H160 | H160 — Pattern-library: within-file pitch-transposed segment-copy reference (repeated section copied at a char | `wave332/track2/REPORT.md` | 19,763 | `4688023f12f81fe3e0f857a5578ce211e68d55d6347fae014b193a683090e587` | preregistered NOT RUN |
| H161 | H161 — Small-AI: tiny trained decoder-derivable bitplane scan-order selector (frozen micro-MLP maps previous-l | `wave332/track2/REPORT.md` | 19,763 | `4688023f12f81fe3e0f857a5578ce211e68d55d6347fae014b193a683090e587` | preregistered NOT RUN |
| H162 | Wave332 track2 — H159–H162 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave332/track2/REPORT.md` | 19,763 | `4688023f12f81fe3e0f857a5578ce211e68d55d6347fae014b193a683090e587` | preregistered NOT RUN |
| H163 | Wave333 track2 — H163–H166 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave333/track2/REPORT.md` | 23,417 | `272809ca20960866e21f85a793eb131cf73d243663e860b3730b840dc9658e8c` | preregistered NOT RUN |
| H164 | H164 — Pattern-library: within-file tempo-stretched segment-copy reference (repeated section copied at a charg | `wave333/track2/REPORT.md` | 23,417 | `272809ca20960866e21f85a793eb131cf73d243663e860b3730b840dc9658e8c` | preregistered NOT RUN |
| H165 | H165 — Small-AI: tiny trained decoder-derivable transform-class selector (frozen micro-MLP maps previous-leaf  | `wave333/track2/REPORT.md` | 23,417 | `272809ca20960866e21f85a793eb131cf73d243663e860b3730b840dc9658e8c` | preregistered NOT RUN |
| H166 | Wave333 track2 — H163–H166 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave333/track2/REPORT.md` | 23,417 | `272809ca20960866e21f85a793eb131cf73d243663e860b3730b840dc9658e8c` | preregistered NOT RUN |
| H167 | Wave334 track2 — H167–H170 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave334/track2/REPORT.md` | 41,979 | `34eb25f123ba7766ad74d3918730423c461832b26b966dac464a18de961ba9af` | preregistered NOT RUN |
| H168 | H168 — Component-decomposition: per-leaf modulo-M wrapped-residual decomposition (charged modulus class, quoti | `wave334/track2/REPORT.md` | 41,979 | `34eb25f123ba7766ad74d3918730423c461832b26b966dac464a18de961ba9af` | preregistered NOT RUN |
| H169 | H169 — Pattern-library: within-file FIR-colouration segment-copy reference (repeated section copied through a  | `wave334/track2/REPORT.md` | 41,979 | `34eb25f123ba7766ad74d3918730423c461832b26b966dac464a18de961ba9af` | preregistered NOT RUN |
| H170 | Wave334 track2 — H167–H170 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave334/track2/REPORT.md` | 41,979 | `34eb25f123ba7766ad74d3918730423c461832b26b966dac464a18de961ba9af` | preregistered NOT RUN |
| H171 | Wave335 track2 — H171–H174 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave335/track2/REPORT.md` | 44,090 | `a003d1d7f90e02f47783466f1ae7e59fdb020e29762216cd69df5eb538cd68d7` | preregistered NOT RUN |
| H172 | H172 — Component-decomposition: per-leaf cubic-spline trend component with charged knot values, detrended rema | `wave335/track2/REPORT.md` | 44,090 | `a003d1d7f90e02f47783466f1ae7e59fdb020e29762216cd69df5eb538cd68d7` | preregistered NOT RUN |
| H173 | H173 — Pattern-library: within-file channel-swapped segment-copy reference (repeated section copied with left/ | `wave335/track2/REPORT.md` | 44,090 | `a003d1d7f90e02f47783466f1ae7e59fdb020e29762216cd69df5eb538cd68d7` | preregistered NOT RUN |
| H174 | Wave335 track2 — H171–H174 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave335/track2/REPORT.md` | 44,090 | `a003d1d7f90e02f47783466f1ae7e59fdb020e29762216cd69df5eb538cd68d7` | preregistered NOT RUN |
| H175 | Wave336 track2 — H175–H178 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave336/track2/REPORT.md` | 46,357 | `6ac9439094ff54edd8b9543ffb11933f2c791c08769d6f93204e595393e8e504` | preregistered NOT RUN |
| H176 | H176 — Component-decomposition: per-leaf integer state-space trend-plus-cycle decomposition with charged initi | `wave336/track2/REPORT.md` | 46,357 | `6ac9439094ff54edd8b9543ffb11933f2c791c08769d6f93204e595393e8e504` | preregistered NOT RUN |
| H177 | H177 — Pattern-library: within-file reverse-order segment-copy reference (repeated section copied sample-rever | `wave336/track2/REPORT.md` | 46,357 | `6ac9439094ff54edd8b9543ffb11933f2c791c08769d6f93204e595393e8e504` | preregistered NOT RUN |
| H178 | Wave336 track2 — H175–H178 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave336/track2/REPORT.md` | 46,357 | `6ac9439094ff54edd8b9543ffb11933f2c791c08769d6f93204e595393e8e504` | preregistered NOT RUN |
| H179 | Wave337 track2 — H179–H182 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave337/track2/REPORT.md` | 23,959 | `5946efbd7371d93327dd938c37f741fa2e78c97248e41863fe6401f2ece2d7a4` | preregistered NOT RUN |
| H180 | H180 — Component-decomposition: per-leaf seeded stochastic breath/bow-noise component with charged seed and sp | `wave337/track2/REPORT.md` | 23,959 | `5946efbd7371d93327dd938c37f741fa2e78c97248e41863fe6401f2ece2d7a4` | preregistered NOT RUN |
| H181 | H181 — Pattern-library: learned room-tone noise-floor texture library, instance subtracted with charged index, | `wave337/track2/REPORT.md` | 23,959 | `5946efbd7371d93327dd938c37f741fa2e78c97248e41863fe6401f2ece2d7a4` | preregistered NOT RUN |
| H182 | Wave337 track2 — H179–H182 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave337/track2/REPORT.md` | 23,959 | `5946efbd7371d93327dd938c37f741fa2e78c97248e41863fe6401f2ece2d7a4` | preregistered NOT RUN |
| H183 | Wave338 track2 — H183–H186 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave338/track2/REPORT.md` | 23,935 | `5a0859f99050d11306f25c43fed741214cec85ddff8339d816990db966c38abb` | preregistered NOT RUN |
| H184 | H184 — Component-decomposition: per-leaf heterodyne sideband decomposition around a charged carrier, in-phase/ | `wave338/track2/REPORT.md` | 23,935 | `5a0859f99050d11306f25c43fed741214cec85ddff8339d816990db966c38abb` | preregistered NOT RUN |
| H185 | H185 — Pattern-library: learned piano damper-pedal mechanical-noise library, instance subtracted with charged  | `wave338/track2/REPORT.md` | 23,935 | `5a0859f99050d11306f25c43fed741214cec85ddff8339d816990db966c38abb` | preregistered NOT RUN |
| H186 | Wave338 track2 — H183–H186 preregistrations (scratch only, PREREGISTERED NOT RUN) | `wave338/track2/REPORT.md` | 23,935 | `5a0859f99050d11306f25c43fed741214cec85ddff8339d816990db966c38abb` | preregistered NOT RUN |
| H187 | Wave342 track2 — H187 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave342/track2/REPORT.md` | 8,958 | `d2e772a19d4c41814028ba2e71281d5983a61a178a6048f0472d324f5be9432a` | preregistered NOT RUN |
| H188 | Wave343 track2 — H188 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave343/track2/REPORT.md` | 12,766 | `9b7d41466e228f44cc158384daddb53c9018112df969e27fd263a8acf660b69d` | preregistered NOT RUN |
| H189 | Wave344 track2 — H189 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave344/track2/REPORT.md` | 12,470 | `88b137b73b76b51644cce8ecd4492cd4f14e954229f9978f083ce2882a08f0ef` | preregistered NOT RUN |
| H190 | Wave345 track2 — H190 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave345/track2/REPORT.md` | 12,910 | `62a9d916a89d839139045b896c54eec577ed3d80f0674507ed25f0632f182281` | preregistered NOT RUN |
| H191 | Wave346 track2 — H191 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave346/track2/H191_PREREG.md` | 13,642 | `261104072b3b8c3123cc9b22569df38395756f2978468ab814419dd95211a1b4` | preregistered NOT RUN |
| H192 | Wave347 track2 — H192 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave347/track2_H192_prereg.md` | 14,226 | `f369d10af7ae03262cfb3714e977e2885f88a0195c735ddccb44692bf04f8c9d` | preregistered NOT RUN |
| H193 | Wave348 track2 — H193 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave348/track2_h193_preregistration.md` | 15,343 | `ed1dc895ab9680717ef359f60cd43c0be4b93e28ba9864920df4a1469587bdf6` | preregistered NOT RUN |
| H194 | Wave349 track2 — H194 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave349/track2_h194_preregistration.md` | 20,353 | `146a97e177c27ad64d06272ad267e42671d40bc24bf3e5da5383dd442ed7ca8a` | preregistered NOT RUN |
| H195 | Wave350 track2 — H195 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave350/track2_h195_preregistration.md` | 21,050 | `d2f3a8a2a79205330d2071a371e8e7d7acfc97e1b9ce61fe89800aa159fd7295` | preregistered NOT RUN |
| H196 | Wave351 track2 — H196 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave351/track2_h196_preregistration.md` | 18,618 | `806a2ca741872b74c4034af97ea169713d3681882243874015facf4abd494c7d` | preregistered NOT RUN |
| H197 | Wave352 track2 — H197 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave352/track2_H197.md` | 21,025 | `58b9239b4e0e92f7a3d35e7cd2ea54cfd678d954f72ac62e9d5cba82b5adac60` | preregistered NOT RUN |
| H198 | Wave353 track2 — H198 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave353/track2_H198.md` | 14,634 | `e0266f80fb4b5aeedb14d45cb9498d9f342e41e512d415ce6b5e1ea0df6d04e2` | preregistered NOT RUN |
| H199 | Wave354 track (a) — H199 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave354/track_a_h199.md` | 13,191 | `0721c4b9fc5ab401151d27bb903e6ddb807d87caed36a8479e6001741af03849` | preregistered NOT RUN |
| H200 | Wave355 track (a) — H200 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave355/track_a_h200.md` | 17,582 | `5f496a35801b8da36709af9417e71f8843961907fc003b35c99ed4257df03f7f` | preregistered NOT RUN |
| H201 | Wave356 track (a) — H201 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave356/track_a_h201.md` | 19,525 | `a9d4fbd0a5e6b9c49e90dd3c1e920eeaf4031afd8960eb12b123dee9db922c16` | preregistered NOT RUN |
| H202 | Wave357 track (a) — H202 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave357/track-a-h202/PREREGISTRATION.md` | 20,822 | `353ad34863d47f0fab90c8adfc32f4a78185acd91b9f9d6224e8e6803d1d005e` | preregistered NOT RUN |
| H203 | Wave358 track (a) — H203 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave358/track-a-h203/PREREGISTRATION.md` | 20,008 | `529823fb957032dcd9e958cf35f5ed99ea0eef93357c46a195e97f107d70aac2` | preregistered NOT RUN |
| H204 | Wave359 track (a) — H204 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave359/track-a-h204/PREREGISTRATION.md` | 21,206 | `c87edc55a47baea00a3ef12dbaadfa130ad514f7a6c0fa1136065a0b91fde3a5` | preregistered NOT RUN |
| H205 | Wave360 track (a) — H205 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave360/track-a-h205/PREREGISTRATION.md` | 20,412 | `d737d9671f7bf871bba1f2516d47347d43a6c11f0e872bb0245931cd2328ca4b` | preregistered NOT RUN |
| H206 | Wave361 track B — H206 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave361/track_b_h206.md` | 18,105 | `2563aa00281d62299f91b3aa75ec309f6ccd076a7998ba671952066749a0c0e7` | preregistered NOT RUN |
| H207 | Wave362 track3 — H207 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave362/track3_design.md` | 10,730 | `67f55b4d7595887ea288842184a41d84d4b2d45b7b5c2bbe4f25e0bdf7e3c190` | preregistered NOT RUN |
| H208 | Wave363 track3 — H208 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave363/track3_design.md` | 12,358 | `3ba65e5d7e134c3e7a77ab2d10c3b81fb6298472e1f54243fcf4ca6398c7be37` | preregistered NOT RUN |
| H209 | Wave364 track3 — H209 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave364/track3_design/H209_prereg.md` | 14,253 | `4860100870b4d76a8f628b92a0decabfe7cf498f5a0184d73e7faceaadd30bef` | preregistered NOT RUN |
| H210 | Wave365 track3 — H210 preregistration (scratch only, PREREGISTERED NOT RUN) | `wave365/track3_design/REPORT.md` | 17,309 | `147138286d290e8871014a45234720c187a43e01c5e8dba87787113a35982861` | preregistered NOT RUN |
| H211 | H211 preregistration — wave366 track (c) — PREREGISTERED NOT RUN | `wave366/track_c/preregistration.md` | 10,971 | `8f405d27e96d34ea62950253c0874c5bb5a3a2d6b9b2129b1fa1550544010347` | preregistered NOT RUN |
| H212 | H212 preregistration — wave367 track B — PREREGISTERED NOT RUN | `wave367/track_b/preregistration.md` | 13,666 | `c29dd278babddd21cd80938a2105ca6175b809cc073f353d51d9e03083fca5bb` | preregistered NOT RUN |
| H213 | H213 preregistration — wave368 Track B — PREREGISTERED NOT RUN | `wave368/track_b_h213.md` | 16,147 | `4a43a2d4e70f76f2cce989b9c8507a06e87feda8cf4d06c19b4d119c4feae7cc` | preregistered NOT RUN |
| H214 | H214 preregistration — wave369 track2 — PREREGISTERED NOT RUN | `wave369/track2_h214/PREREGISTRATION.md` | 26,252 | `58cded75dbe4d5af2e5a0c30210c1de77fb62c71676f8e8705f899d4f9b0c6ab` | preregistered NOT RUN |
| H215 | H215 preregistration — wave370 track2 — PREREGISTERED NOT RUN | `wave370/track2_h215/H215_PREREG.md` | 19,538 | `649c8cc8e48c1c5dff64157240dd508a4cfe9c76867d89463e76fe4cc77e29d6` | preregistered NOT RUN |
| H216 | H216 preregistration — wave371 T2 — PREREGISTERED NOT RUN | `wave371/H216_prereg.md` | 12,036 | `de98c26a957c8c2a29c30ceffbcf4d68833a8532184b9558648a5700a33cf4a3` | preregistered NOT RUN |
| H217 | H217 preregistration — wave372 T2 — PREREGISTERED NOT RUN | `wave372/H217_prereg.md` | 14,674 | `e5dd845db95aa28261929514f428962aec05403f49a5fb4842b3a2db27874df8` | preregistered NOT RUN |
| H218 | H218 preregistration — wave373 T2 — PREREGISTERED NOT RUN | `wave373/T2/REPORT.md` | 20,422 | `807ebbdc4b99fa2213b2f465902202af7d88ce28477bff01f2b25db03a85d914` | preregistered NOT RUN |
| H219 | H219 preregistration — wave374 T2 — PREREGISTERED NOT RUN | `wave374/T2/REPORT.md` | 20,266 | `6300ed0b70fa1f5e4b0b66691aea6aafa0f13999f576cf59f788dd0d23821249` | preregistered NOT RUN |
| H220 | H220 preregistration — wave375 T2 — PREREGISTERED NOT RUN | `wave375/T2/REPORT.md` | 17,400 | `8111a794118c962ee09bed1044fcf9bd23b7fc53150d879ba777f94a9e2c9053` | preregistered NOT RUN |
| H221 | H221 preregistration — wave376 T2 — PREREGISTERED NOT RUN | `wave376/T2/REPORT.md` | 21,524 | `b5991b4f7aac0518f059514ce6c81aeb0988a7fac7a08d74e4a6d705678250bc` | preregistered NOT RUN |
| H222 | H222 preregistration — wave377 track-b — PREREGISTERED NOT RUN | `wave377/track-b/report.md` | 24,228 | `d3c7a72c821008686170a20f5d2734d473bd75f2ad5e0513bb1ca6811b368a86` | preregistered NOT RUN |

## Appendix B — classification summary
- **Landed**: five design docs §1; preview Tranches A/B/C; benchmark
  harness (draft, frozen:false); ai449 A/B/C; player P1–P80 (T1–T5).
- **To-bundle**: all scratch paths above not marked landed/superseded/
  excluded, incl. H1–H222 files, G designs, wave384 reports, wave401 prep,
  e9 preregistration, wave394 landing order.
- **Superseded**: wave385 runbook (by wave401 prep), wave198 G4 prereg
  (by wave199 revised), wave176 G3 gates (by wave210/wave384 freeze),
  wave391/393 preview plans (by execution), F7 `/fp:precise` (by
  `/fp:strict`).
- **Excluded**: duplicate copies of landed docs in scratch trees;
  wave204-audit btest tree; apply-test/patchwork trees. Bundle the
  authoritative path once.


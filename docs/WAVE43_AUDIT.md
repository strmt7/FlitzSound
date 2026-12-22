# Wave 43 audit (2026-12-22)

Coordinator wave43, light/docs/spec-freeze only:
held-out e8 runner active throughout and undisturbed
(no builds/encodes/training; RAM available fell to
~86 MiB during prep). Three parallel read-only child
tracks (AI §9.22/B1-B3; F7/F1+form-2; stale claims),
cross-checked by coordinator against files/code;
child proposals not verified in full were deferred,
not landed (see below).

## Verified state

- Prior head `fe9a6d5`: exact-head CI run 51157092985
  completed success (observed 20:47 UTC after 49/50
  jobs was explicitly not treated as green; no
  stacking -- this wave pushed only after that
  exact-head conclusion).
  Prior `fbbc731` run 51148083266 completed success.
- Held-out cumulative e8 (pin `2c671d4`, pre-h48):
  20/33 verified, runner still encoding, partial only.
- Remote only `main`, 0 open PRs, 0 tags at prep.
  No compression gain claimed this wave.

## Landed wave 43

1. **AI §9.22 pins** (docs-only, B1-B3 unchanged):
   parser bounds/accessors completing §9.21.1
   (depth/size coined, `as_bool`/`is_null`, §9.8
   escape set verified against freeze text, int64
   edge); sealed-identity chain (expected identity
   supplied + hash-verified before parse, extracted
   field validation, values never logged);
   residual-dump refusal defined (dumps/ entry or
   any `*.jsonl` under root, symlink counts) and
   recovery logging resolved (no `hash_verify`
   entries in recovery; exactly one in normal mode);
   commit format (40 lowercase hex) + re-pin
   procedure (superseded pin preserved, never
   deleted). Correction: wave-42 "sealed-hash source
   pinned / residual refusal / read surface pinned"
   were partial pins; §9.22 completes them. Child
   argv/enumeration/directory/synthetic proposals
   (incl. coined counts) NOT landed unverified:
   §9.23+ owed, with §9.18.3(a)/(c)/(d) + §9.17.
   B1 (inheritance verdict+pin), B2 (audio root/
   mapping, not in repo), B3 (held-out/RAM) all
   still blocking; no `ai449/` dir, no pin recorded.
2. **F7 wave-43 reconciliation**: §2.3 item 9 / §3
   halt-on-regression text superseded by wave-42
   item-9 disposition (valid negative if asserts
   pass; assert failure halts) -- contradiction
   verified in spec; "frame sizes" = sample lengths;
   header byte-identity excepts seek offsets/total
   size (lengths unchanged); `delta_bits` excludes
   tree/DP/header syntax. Eligibility completed
   (kind 3 any stream; kind 5 only second decoded
   stream of 2ch frame, verified vs decoder;
   stratified reporting, no subgroup gating) and
   exact-evaluation entropy forcing pinned (probe
   forcing path + incumbent recompute assert owed;
   shipped path does not force). Child IRLS (§2.7c),
   A/B+trigger (§2.7g), dump-format and cost/
   calibration mechanics proposals deferred named,
   not landed unverified. Screen still cannot run.
3. **Form-2 wave-43 pre-compile template**: blanks
   = not authorised; splits/dump hashes, exact byte
   counts, uniform dump-header effort (probe read
   owed) to fill/date before compile; analyzer argv
   exact (verified one-arg), aggregate-equality
   integer field set, stderr capture file, no silent
   timeout. Execution still gated on recorded
   held-out 33/33 (protocol text verified); probe
   never compiled.
4. **Stale-claim corrections**: PLAN/ROADMAP wave-41
   pointers -> wave43 (form-2 wave-42/43, F7 §2.7f
   waves 38-42 + §2.7g partial, AI owed list incl.
   §9.21 parser, corpus/B12 item 7, pool wording);
   EXTREME ranked/sequenced sections bannered
   historical/superseded queue; NEURAL opening
   bannered historical with current h48/h64/queue/
   not-SOTA; COMPETITORS summary bannered with
   matched result; BENCHMARKS "current" -> latest
   complete (pin 5ae8512, cumulative 20/33 partial).
   README verified current, unchanged.

## Next lane / tracks by name

- Queue unchanged: held-out 33/33 -> inheritance
  form-2 -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1
  -> E2.
- **AI:** h48 -0.3203% exact held-out leaf bits,
  111/111, whole-file unmeasured; §9.22 landed;
  dumps/training blocked B1-B3 + §9.23+/
  §9.18.3(a)(c)(d)/§9.17; RAM-safe slot owes
  gate+rows syntax, access-log, registrar, §9.18.1
  hardening, leaf_id, §9.21 parser, I1/I3/I2 bodies.
- **Pool:** closed negative to N=141; carrier/
  full-track revisit only.
- **Component:** templates/VQ/NMF negative; B12
  full-track owed, population/effort/gate not
  pre-registered, no ratio claimed.
- **D/E:** D1 rejected, D2 below gate; D7+D4
  screening-pass unimplemented; D5 after; E2 last.

## Owner decisions still required (unchanged)

F7 §2.7b cost threshold/consequence; §2.7d
calibration budget/consequence; §2.7e e8 pre-gate;
§2.7h integration gate/FTO stage; item-9 disposition
owner-visible. No release/tag.

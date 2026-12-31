# Wave395 — gate still pending RAM, tracks complete

## Execution (monitored ~51 min, 17:38–18:29Z)
- Head `bf338c3` unmoved, calib3 artefacts untracked awaiting verdict
  commit, exact-head CI success on bf338c3 standing. Nothing landed,
  no release/tag, no compression gain claimed.
- Watcher pid1886 alive throughout (elapsed 1h33m at close), sampling
  gate-topk3-confirm every 30s vs 1,048,576 kB validator-start floor:
  n=105 at 18:29:04Z, consec=0 always, MemAvailable ~354–461 MB,
  balloon full 6,443,824 kB. Gate NOT started, no attempt consumed
  beyond valid calib3, no gate reading/verdict. Calib never re-run.
- Watcher executes gate-topk3 (topk8 near-miss only) -> GAP-10 A
  verdict append with wave388 disclosure -> artefacts commit main-only
  -> exact-head CI automatically on 5x30s >=1 GiB. If it dies in a
  restart drain, restart same executor immediately (wave391 script),
  never duplicate, never re-run calib. Verify verdict integer
  arithmetic/disclosures independently before claiming.

## Light scratch tracks (nothing landed)
- Track1 benchmark16: remaining 16 identified (13x 24bit-88-96 FLAC +
  mono WAV + primary + lossy, 1.20 GB, stat 16/16); hashes deliberately
  NOT computed (page-cache churn could perturb gate criterion);
  resume16.py guarded (refuses while watcher alive), dry-run rc0.
  Post-verdict run ~30s -> 87/87, blockers -348.
- Track2 player T7 (P101-P120): 122/122 apply rc0 incl FIX-P50/P58,
  SHA canonical through P120, uncompiled. HIGH compile-blocking defect:
  P104/P108 Android buttons in header scope, `playlist` unbound;
  fix patch drafted+apply-verified scratch, land as named fix-forward
  after P120. MEDIUM cumulative action-row overflow now urgent.
  LOWs: P120 MAX_TRACKS bypass, one-tap destructive ops, armed-merge UX.
- Track3 step0: 221/221 queue artefacts exist, hashes match record
  (preview/release, benchmark, ai449, player 160/160 + fixes);
  calib artefact hashes pinned for change detection; step0 completion
  sequence + X6 kill/integrate branches documented. No landing authorised.

## Next
Wave396 monitors/restarts watcher through gate->verdict->commit->
exact-head CI; no parallel load during gate. On verdict+CI success:
freeze lifts, landing-order step1 re-rehearse only, report before
mass landing. Light scratch beside watcher: player T8 audit,
benchmark licence/provenance prep.

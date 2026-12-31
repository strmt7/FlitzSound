# Wave396 summary — FORM-2 VERDICT KILL, freeze lifted, step1 re-rehearse PASS

## Execution (gate completed this wave)
- Start head bf338c3, watcher pid1886 gate-confirm sampling consec=0, balloon full.
- Watcher committed calib3 artefacts alone at 475b721 after 60-min gate-confirm cap
  (no gate reading), then died in VM restart drain ~18:55Z polling that head CI
  52814729601. Restart opened deflation window (MemAvailable ~1.95 GB).
- Coordinator restarted gate-phase-only executor (wave396/watcher_gate_resume.py,
  pid2060; calib NOT re-run, precheck head 475b721). Criterion met 18:58:08Z
  (5x30s >=1 GiB, max 1,659,792 kB); gate-topk3 ran 18:58:08-19:40:57Z rc=0,
  probe floor check 451,633,152 B vs 256 MiB PASS, analyzer PASS.
- VERDICT KILL (<0.02%): frame incremental_bits=18308, denom_bits=220642759,
  incremental 0.008298%, incr*10000=183,080,000 < 2*denom=441,285,518.
  No near-miss, no topk8. Track scope 0.01255% reported only.
  Counts: 105/105 tracks, usable/scored 704, mismatches 0.
  Independently verified from gate stdout rows + protocol verdict record
  (wave388 validator-read disclosure present, GAP-10 A append).
- Verdict commit 1539150 pushed main-only; exact-head CI run 52825748686
  completed success 50/50 jobs (verified jobs API). Calib head CI 52814729601
  also completed success. Remote only main, 0 PRs/tags, porcelain only
  inherit-form2-3c5ddee binary. No compression gain (form-2 killed), no release/tag.
- Freeze lifted. Landing step1 re-rehearse PASS in full on 1539150
  (track4): inventory 221/221, Tranches A/B/C apply rc0, negative controls rc1,
  no conflicts/re-anchoring. Ready for step2 Preview Tranche A serially with
  exact-head CI gates; mass landing NOT started, reported first per instruction.

## Light scratch tracks (nothing landed pre-verdict)
- Track1 player T8 P121-P143: 146/146 apply rc0 incl fixes, SHA canonical,
  no HIGH; MEDIUM overflow severe (Android header 19, per-playlist 16,
  Windows 38 buttons), layout fix patch drafted apply-verified; LOW blank-name,
  one-tap irreversible, collapse parity.
- Track2 benchmark burn-down: 469 blockers recomputed; after 16 hashes 121
  remain (118 with ALAC/TTA draft rows) + 12 non-counted groups; exact
  post-verdict sequence, merge_hashes.py tested on 71 records, no hash computed.
- Track3 ai449 I-items: patches apply-check bf338c3, manifest 449=244/87/118 OK;
  patch 0000 text stale (F3/7c74837 -> refresh F4/bf338c3 at landing);
  no Greg decision remains in I-closure; B3 RAM binding.

## Next
Wave397: landing step2 Preview Tranche A (effort=6 fix + conformance regen in
same commit), compile gate, exact-head CI 50/50 before step3. Serial steps
per wave394 landing order. Benchmark 16 hashes now permitted (watcher done).
No release/tag without Greg.

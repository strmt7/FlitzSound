# Wave397 summary — Preview Tranche A LANDED, exact-head CI SUCCESS 50/50

## Landing step 2 (Preview Tranche A) — DONE
- Base 1539150 (verdict KILL, CI success). Applied P1→P2→P3→CF rc0,
  fixed stale StreamEncoder `effort = 6` → 5 (codec.cpp:12179;
  overwritten from options anyway), docs counts FORMAT/ROADMAP
  17/6 → 17/13 (dated historical count left).
- Compile gate: first compile of preview codec.cpp PASS (Release,
  -j1 then rebuild -j2 after VM restart wiped /tmp; warnings-as-errors).
  table_version group 22 checks PASS (twice). learned_table_id
  --check rc0 v1 7acc9b41…c4c746.
- Conformance regen: reencode mode with reference encoder, staging
  rc0 (~21 min), 30 cases 17 valid/13 invalid, PCM SHA-256 invariant
  verified vs old manifest, published into tests/conformance/
  (identical files to in-place publish). Payload drift itemised:
  9 valid exactly +44 B; sparse/antiphase +13..+38; sine −155,
  padded-16-in-24 −117, section-repeat −2,652 (encoder search
  improved since vector generation; PCM invariant is the gate).
  7 new invalids. pydecoder --check-conformance 30/30 PASS.
- Local full C++ suite: interrupted by VM restart once, rerun
  stopped by coordinator in round_trips after ~49 min — NOT
  completed locally; CI shards (roundtrips/epoch/format/etc.)
  are the completed evidence. Do not claim local full-suite pass.
- One commit 5e6854e pushed main-only (45 files +1740/−243).
  Exact-head CI run 52841717942 headSha 5e6854e… completed
  **success 50/50 jobs** (verified jobs API). table_version
  executed in format shard of all three matrices
  (core-linux/windows/sanitizers, all success). Remote only main,
  0 PRs, 0 tags, porcelain only inherit-form2-3c5ddee. No release/tag.
- Clean break landed: pre-preview .fls without TableVersion block
  decode-refused, old checkpoints fail closed (release-note in B).

## Parallel tracks
- Benchmark 16 hashes: COMPLETE 16/16, all87 merged, uniqueness
  87/87 ×3, validator blockers 469 → 121 (drop 348). Still
  single-decoder (ffmpeg 9.1 unpinned); second-decoder confirmation
  owed before frozen:true. track-benchmark16/REPORT.md.
- Player T9 P144–P160: static audit no compile-blocking defect,
  +2,535/−0, provenance verified; coordinator ran prepared apply
  sequence: DONE 163 allrc0 (P1–P160+3 fixes, archive 1539150).
  MEDIUM overflow Android header 27 / Windows 47 buttons — layout
  fix after T9. track-player-t9/REPORT.md (+coordinator addendum).
- ai449: refreshed 0000 (F4/verdict 1539150) sha256 258a8bde…,
  sequence 0000→0005 apply PASS, self-tests 3/23→4/41→4/45.
  Landing A alone / B one commit / C separable; use refreshed
  0000, not wave386 original. track-ai449/REPORT.md.

## Next
Wave398: landing step 3 Preview Tranche B (R1+R1f same commit+R2;
SHA-pin 8 @v4 refs inventing no SHAs, arm64 labels, JNI version.hpp
wiring, CHANGELOG clean-break finalise, --version one-line checks),
exact-head CI 50/50 before step 4 (Tranche C H1). Then benchmark
harness merge / ai449 / player per wave394 order. No release/tag
without Greg.

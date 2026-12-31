# Handoff bundle manifest (2026-12-31)

Created at Greg's instruction to wrap up FlitzSound development so another
AI agent can continue from GitHub alone. Everything still valuable that
existed only in local wave scratch is copied verbatim under `scratch/`,
preserving its original relative path (`waveNNN/...`). The three inventory
reports that classify every item are themselves bundled:
`scratch/wave406/handoff-inventory-{player,tools,research}.md`. Read them
before applying anything; they carry apply order, known defects, and
per-item status. The future plan is `docs/FUTURE_IMPLEMENTATION_PLAN.md`.

## What is in the bundle

- Player patch queue T6-T9: P81-P160 + FIX-P104-P108 (after P120) +
  LAYOUT-FINAL (after P160) = 82 steps, 627,525 bytes. Apply in the exact
  order in the player inventory; verify sha256 + `git apply --check` per
  step; gate each tranche on exact-head CI success. Anchors were rehearsed
  on ff7b97f, NOT re-verified against the handoff head - rehearse first.
- Tool-queue patches: form-2 wrapper/validator bundle (re-freeze only,
  never piecemeal after a future pin), research-probe batch, wave350
  CI-harness and wave342 codec patches (both FAIL apply-check on the
  handoff head and need re-anchoring - see tools inventory), wave348
  benchmark.py patch (decision owed: retire vs keep).
- Research designs/preregistrations: G1-G10, H1-H222 authoritative files,
  H1-H138 registry, D7/D4/D5/F7/F1/E2 scratch deltas (designs themselves
  are landed in docs/), re-measure prep + e9 preregistration, wave384
  decision reports, wave394 landing order, player tranche audit reports.
- Wave SUMMARY.md files (99 files, waves 300-405 where they exist, plus wave406) as the dated work record.
- Note: bundled inventories use paths relative to the original scratch root; in this repo they resolve under `handoff/scratch/`. The wave406 track-benchmark report is superseded in part (blockers have since fallen 94 to 84); do not re-follow its landing sequence.

## Excluded, and how to regenerate

- Audio: corpus WAV/FLAC, dumps, encoded outputs. Never commit copyrighted/
  NC/ND audio. Regenerate/fetch per docs/corpus manifests + bench pins;
  corpus-449 splits/hashes are in repo docs and bench draft JSONs.
- Competitor binaries/source (Monkey's, OptimFROG, Sac, TAK, ALS, FLAC,
  ffmpeg builds): licence-unsafe to redistribute here. Fetch-at-runtime
  per bench/decisions/ and the dispatch-only capture workflows
  (.github/workflows/flac-pin.yml, ffmpeg-pin.yml, librispeech-b3-capture.yml).
- Credentials/secrets: none bundled; a grep scan for private-key/token
  patterns over the bundle was clean at creation.
- Build artefacts/worktrees/copies of landed docs: reproducible from repo.
- inherit-form2-3c5ddee (untracked ELF, 1,171,816 bytes, sha256
  3fd11e328611690bd158d34c4c9cd5ee8d4ea2baef73166827f872268a246eea):
  form-2 probe binary built from landed source at freeze pin 3c5ddee;
  reproducible by building tools/inherit_extended_probe.cpp at that commit.
  Recorded here and removed from the tree for a clean handoff.
- Do-not-land (already landed or superseded; hashes in inventories):
  FIX-P50, FIX-P58 (landed T4), wave396 layout draft (superseded by
  LAYOUT-FINAL), wave385 preview patches (landed Tranche A/B), P53
  (duplicates landed insets ff7b97f), originals of re-anchored T9 patches.
  These patch files are deliberately NOT copied into the bundle so they
  cannot be applied by accident; their provenance is in the inventories.

## File list (418 files, 5017989 bytes)

| Bundled path | Bytes | SHA-256 |
|---|---:|---|
| `scratch/wave161-brainstorm/REPORT.md` | 18716 | `f2f20536e551265b14aaa9fa261489ff41b9fb51af83bd152da2aa91c0f9e9a1` |
| `scratch/wave175-g1/DESIGN.md` | 37704 | `78771d9e88f438fbad478ddc888259d6749ac9f5435217659a3b67cd143ee30b` |
| `scratch/wave176-gseries/DESIGN.md` | 28111 | `4023b24a456c9627513f2f14c0234cd26a28270fbddf92713daefa8c9a37b898` |
| `scratch/wave184-gtrack/REPORT.md` | 24879 | `18126e8f2b013c54bc5f569f6670cb95bbe28fd8d41134a8b54f9bd95117d4a0` |
| `scratch/wave185-g4g1/REPORT.md` | 37051 | `8f22eb06f8a1df5a82c784a0c5838959d68d5fd1396081579dbcd6c220a10e54` |
| `scratch/wave191-gtrack/REPORT.md` | 24705 | `59b92420125f1001f174b2fe8ac61d6fd04bcc833d9d3245fc851b8e40e00fab` |
| `scratch/wave198-design/PREREG_G4_STEP0_ORACLE.md` | 20808 | `dcdc2ecf3889ecea11b84e22fdb2c9f57a129dd0eaab20b44a5ec8b7c1af6466` |
| `scratch/wave199-d7d4/d7d4-compiler-flags-fastmath-components.patch` | 2262 | `46e0a1b849f4ba0e7c814296fd91b7f9f7cbf1c74957aaa042a6904fa119816c` |
| `scratch/wave199-design/PREREG_G4_STEP0_ORACLE_REVISED.md` | 21633 | `e153fb4051e8c051d46dc6ea140a88ae32484ef9581f0c4dc1be227968a14298` |
| `scratch/wave208/track2/stack/0002-d7d4-s1-prereg-readiness.patch` | 1421 | `d73b05bf018f9cf915fe042d856126ea65bda49463bfaa6d7c6893150cac1022` |
| `scratch/wave210/track3/REPORT.md` | 9403 | `e07cd626d3fccdea1aaa205cac040b80107869c1bc87821d6cedeb83732c9eab` |
| `scratch/wave210/track3/fp-pin.patch` | 5322 | `bd94f92450bb6eb0fadb75d9f4f438784310d7ef14b66a9b1d4a5cc9a2f54c5b` |
| `scratch/wave210/track5/REPORT.md` | 21637 | `ba50bd6f9db66bdacd94c28571af3f60f7d0b65dcde824450d659bd88ab237cd` |
| `scratch/wave210/track5/g3_arith.py` | 1506 | `615c46e97a81cec5b97511c4d8dbaec29065e589c65ce9fc7e8eceb2a687c059` |
| `scratch/wave211/track5/REPORT.md` | 21356 | `88609235dc34e52808abae52daf8a30c2917a76a0a03efa136763c693c03c6d8` |
| `scratch/wave216/track2/PREREG.md` | 2848 | `8efa859bf8e768c56b95dd41aa406dbbc88ea557029e7a4317566c9b7f278db4` |
| `scratch/wave217/track2/PREREG.md` | 4036 | `e73f99fc2c34f8ca5f60c924eed9578d7513897e9e8ce92f21f29f3de8a989fc` |
| `scratch/wave217/track2/REPORT.md` | 6951 | `db7fe6d4a9b2acfb60d3fb4bc8a2bf6c53cea86808ee3b2135a6e93c040c4769` |
| `scratch/wave218/track5/PREREG.md` | 7576 | `91b935b288a036188783fff9fb9e06570612093ffed61b58e9eac27adffb0a50` |
| `scratch/wave219/track6/REPORT.md` | 9481 | `0756d64175baa863cf6bdfa328f9980d408b92133b8b6d89bb0fd5dda7af7b56` |
| `scratch/wave220/track2/PREREG.md` | 9525 | `6ff40aaab9df57494576154b344f4393b19cd8136cc06d8f6061d4fc14d0bbda` |
| `scratch/wave221/track2/PREREG.md` | 4977 | `85617ee46ec56b92d9bc531fb10785571bee0675d2ccaba981fc7665728378b8` |
| `scratch/wave222/track2/H17.md` | 8928 | `20fd0c3641aae4cc1599c86604cc8f8a24ad6751269c0b2739de0cc94e6d2049` |
| `scratch/wave223/track2/H18.md` | 10940 | `2c38daeb27b96168aada86e152fb441a08bf492d4d30ac1986cbf4f8c056d011` |
| `scratch/wave224/track2/H19.md` | 10819 | `53f5702611ec119d45159c1d7ad4896b07b3ead5417c83b7e8ee50f8f788fbf9` |
| `scratch/wave225/track2/H20.md` | 11045 | `492b1e6e84cee0e9c20ba9bf22ef28feb8cbeb84ac74a33eeec6eb812ff23d6d` |
| `scratch/wave226/track2/H21.md` | 11792 | `955b41f844db66cff4c540d999866257bc44d000b1e4f2a7bfc98563291328c2` |
| `scratch/wave227/track2/H22.md` | 13120 | `0b45c7c950c45820471ff135a91aab153267ee63b3f3f5ce629301597c03ca77` |
| `scratch/wave228/track2/H23.md` | 15559 | `e0d9057f26815e53427c718bd8dca36b92da6eace31ceea93f2229610da6fa31` |
| `scratch/wave229/track2/DESIGN.md` | 17317 | `e01368ed4d5feb92f9e47798ceadb14bf5f3e3012b660192015a47c5226694da` |
| `scratch/wave230/track2/DESIGN.md` | 17915 | `2305bb3489b4cf10cd822d10862fec1390b8c1b2352753d089e883a43f7d122a` |
| `scratch/wave231/track2/DESIGN.md` | 18632 | `5bae43c8de1a37e6532d7b19d091395c63ec6314b72b321e03b44ca8e3c86ddc` |
| `scratch/wave232/track2/DESIGN.md` | 18361 | `33fdd51c9fe393bfddfefed27c3cc2cec4aaad70e18c31fdea4d7de1be3bddb6` |
| `scratch/wave233/track2/DESIGN.md` | 19090 | `79687504343308adbd4c3547bf407cd37284c2c36948399a64b31295bb2a2f16` |
| `scratch/wave234/track2/DESIGN.md` | 19697 | `e2149768f7056e9a351a13b80571e5641ff9cb48b10116dff910018d482fb200` |
| `scratch/wave235/track2/DESIGN.md` | 19753 | `73518254de4d317030174070cb06ce72b345de9612dc2f73daad17bc98959208` |
| `scratch/wave236/track2/README.md` | 21001 | `81d9676a9eb82dcdbda8f5aeb157dd1aca8b814f66a4354dc909d8cf1e02f5fd` |
| `scratch/wave237/track2/README.md` | 20228 | `62c5f8ddfa5bb7b5b9f2670b415bca5ebc98ffee2540228a3b678c0c67b5a29e` |
| `scratch/wave238/track2/README.md` | 23267 | `08e1db0ad92a6ed432cd96c66d70a4681289e898512415934713922dfa2a8ac1` |
| `scratch/wave239/track2/README.md` | 26958 | `333a947ce0f2b36c4a11507d9165562995487be2ddf90570f203d7cee61aecb1` |
| `scratch/wave240/track2/README.md` | 25113 | `07f4668549f82ca41fb52fa278861a739ae86e3108e833bc1f0054ef5f96930b` |
| `scratch/wave241/track2/README.md` | 27018 | `c8fabad4d3fb067bc802cc5d6e1cc932c783d96e2b8de3fd8db6b20692b48b51` |
| `scratch/wave242/track2/README.md` | 29537 | `04471b03e38591eb22e4fb319da4b3ba710b40040f268734430e34ab4500ec3c` |
| `scratch/wave243/track2/README.md` | 30041 | `cdbbe7ec530b5512e5f6a929e9ca10785a08fa21da9abbdf736f20f1597843fd` |
| `scratch/wave244/track2/README.md` | 30438 | `cd945dd626b544c407fc5a57308b47f79abfdd117fda505c065eb2864b96786e` |
| `scratch/wave245/track2/README.md` | 33370 | `d6cff4eb2c9c0bc8bd11d356cdbc9fc216a35fc23367ad3f835454a79f1560a0` |
| `scratch/wave246/track2/README.md` | 34065 | `a005cef7b02e455ac5522ce63ea74ece2493e88d9152546f033b6d4a1255ed2f` |
| `scratch/wave247/track2/README.md` | 33067 | `afdb12a0b930d518b7df8d508129c59d372096dfd7b2986318542b9bc4827910` |
| `scratch/wave248/track2/README.md` | 32098 | `7338ee0b3fbb070b15b8e483eeab016edb6a062747fc1212c3aba695b8ec0ec5` |
| `scratch/wave249/track2/README.md` | 31468 | `82f3ff9185cb884a42baea28cfa0cc58ebe2e8d54b1936fcdc209da88af2def3` |
| `scratch/wave250/track2/README.md` | 22200 | `65a45f6d6d33e40a2713e906d8a970cb7ff0695bcedcd4f790aaf19a8b9b0398` |
| `scratch/wave251/track2/README.md` | 23784 | `9538a8ff4c3034f1dd4f0a6e926fcdac155230435abcea17499798c60a5f205b` |
| `scratch/wave252/track2/README.md` | 24649 | `9c09181e5aa48b883d7757c4f006e139ee82de4d9e0a9b98eca1ac3cc88a3f84` |
| `scratch/wave253/track2/README.md` | 24935 | `8fa61223c353ea2943999c503ccf7217cc454e9d63281355932e19c1b0fa13eb` |
| `scratch/wave254/track2/README.md` | 27128 | `c785820e77a0bc9b12374be2f07baf67875663717ef762a8d4c5ab5c8f2fc791` |
| `scratch/wave255/track2/README.md` | 18405 | `97547563dee496cc56bfb7f67297f6ad8a7ce1d12b5673ff3ba8abf1254a1f4e` |
| `scratch/wave256/track2/README.md` | 20161 | `9e71f23252f60d3184194d9c9412162ad236083601ac6e2b187bc4d34eb70c83` |
| `scratch/wave257/track2/README.md` | 20865 | `f228167a72dc0850dcc22eb87e2f27ae288c9fdfe9b544d8a581310310475aa6` |
| `scratch/wave258/track2/README.md` | 23119 | `5407b8527498df68f71829ffec3de862c250fc2ce09761cb3bd1f7ef0ee1ac91` |
| `scratch/wave259/track2/README.md` | 12612 | `2ba15b74d667d1f078e513bfccc3cb142f57d139b9a4d1d7cc6b84ade839147e` |
| `scratch/wave260/track2/README.md` | 14070 | `a2c2dc937a05b04685283646b83baf433584434f98f73787a43b5ec5ef8816ef` |
| `scratch/wave261/track2/README.md` | 13431 | `814a1c96b94e4ce318ef21a68ba65a7dcfcf2572e2f227b4862523ff34e99d5b` |
| `scratch/wave262/track2/README.md` | 15788 | `4c069d5ebb7c89871533a2d64825a57a8d642b6f4120737d9d425bf92586910d` |
| `scratch/wave263/track2/README.md` | 10204 | `fc4a09edac9493ae43795e6fa04d1b322140b2d11ec0953cfc81db757a643bdc` |
| `scratch/wave264/track2/README.md` | 10816 | `6eb574c46709e4478da7eb747c208a84b8ff8780446bf09fbd775d3e7e7de046` |
| `scratch/wave265/track2/README.md` | 12717 | `7e996b7a7a3230608bc71ee8ff0f4d4b194091d415cb219c6d56e0791f0c7794` |
| `scratch/wave266/track2/README.md` | 13626 | `81eccddef0f4575857f4d1b1a9f60d077ba71cbe672f1766014e133860cb007a` |
| `scratch/wave267/track2/README.md` | 14256 | `a65a45a64f3864ea9aa93c1b5db5672e21b8195d67aa531b7323d3ddc8d0efb8` |
| `scratch/wave268/track2/README.md` | 14100 | `61aed76af019436777f829fe63501e397d62193deba4cbe975fbf3ea48c52ed9` |
| `scratch/wave269/track2/README.md` | 16230 | `404bb074a89dbeaa0002e746469b012848073ce994c57ca5f50616b427004bf7` |
| `scratch/wave270/track2/README.md` | 15432 | `088801f6da4fe9a25a43a8dd21aca1e7bdb062e447b1171e7530bf6da358a7a2` |
| `scratch/wave271/track2/README.md` | 18075 | `33bc1973126944ed8f1d316eb3dea213e191ffa2d7db69c1af5a91d575f3a2ad` |
| `scratch/wave272/track2/README.md` | 16852 | `ff45200da70e12c56adac63ad91eca87414c57e483a894d0d25a6a5371fd2b65` |
| `scratch/wave273/track2/README.md` | 15948 | `3d8da43c8631ac0b532596d6d08f23fde7d9ee6597788437b643525ca8f4bd65` |
| `scratch/wave274/track2/README.md` | 18188 | `6d201157456a97b76ae26f4f0fe6e987d802d75e713a5f14652fd5f42544e554` |
| `scratch/wave275/track2/README.md` | 19008 | `dc9f996ce8130cfd61866ea67f9b8e87cab4589be29bd65a7776d25e0d8d6888` |
| `scratch/wave276/track2/README.md` | 20405 | `e5e3902e65e2cc81012cfb34fb02671d34eff101f8b490b0417a8e7333154d25` |
| `scratch/wave277/track2/README.md` | 20035 | `8afb28693876ede7f95211bd575b22562e1eb45d9f18c2e2e6abd0d4ef8f26b5` |
| `scratch/wave278/track2/prereg.md` | 11813 | `8e577db28c19fcce956e11efc1762c0c79c2ca924fe607b8556e6f8a2f48da62` |
| `scratch/wave279/track2/prereg.md` | 15729 | `e2b897bd043b0be5277f6700bf2484d0199dc24a8d592e33e441792da804478c` |
| `scratch/wave280/track2/README.md` | 18508 | `a5416f1db38a45d703f113a97d3f6c3f0844c1aba4faf3313e36c28beb7b0a16` |
| `scratch/wave281/track2/README.md` | 19785 | `2bb2c45a64a64ef2ab859af1658115affd3f86ac0de6939cb2ab2dbe3325e210` |
| `scratch/wave282/track2/README.md` | 22111 | `40aabbfd311901635de8c656283670317f59c397bb76fa035bbaf9673855337c` |
| `scratch/wave283/track2/README.md` | 22967 | `128a851fe61d65636d9e431fcbf8b81c53cc1e3dbf9b5a58c9d6cf7fa5ee0b52` |
| `scratch/wave284/track2/README.md` | 23971 | `f67f6cd09e3f6615b073f9e0cf605ad50f66eda904949831ba4eb525a4c03dc7` |
| `scratch/wave285/track2/README.md` | 27031 | `99c941745f3867485b2940d6248c20bf17d01ceec35d1bbf442894da7ad0d994` |
| `scratch/wave286/track2/README.md` | 28017 | `4ce3d919b5121fd86cd8ce7804d56c36f90fb3e93b34f85048a3e4ae60704f5f` |
| `scratch/wave287/track6/REPORT.md` | 29693 | `b64d952e30b9865b0e4e0f4a2510e4364fb083f47b752a3872369fccc4d40570` |
| `scratch/wave288/track2/REPORT.md` | 29454 | `d395a1151616081254ccf568f83103f366b3b95b6a509c083feccd13ed72b90b` |
| `scratch/wave289/track2/REPORT.md` | 29617 | `0144a2a9fcfc01d05f7946e6a9419eae8faa432cd4e76b002c5cff8fbe1a3a0f` |
| `scratch/wave289/track3/P81.patch` | 11210 | `31c97f64b2e68b206fbbc4685983654f0e454dcf78e24af6d8c28707c291257f` |
| `scratch/wave290/track2/REPORT.md` | 31681 | `87887b594f9587c6bb4fd9101ad5607cd10b7613f659e193394dac38a10bf226` |
| `scratch/wave290/track3/P82.patch` | 7929 | `ae88df54088a776f99df33850d7bb194e83dcc83a45676b090c153613855407f` |
| `scratch/wave291/track2/REPORT.md` | 23008 | `7e8c804d56a1906570407623ff702c50a8288e4623f216834841f676f6632d48` |
| `scratch/wave291/track3/P83.patch` | 8256 | `61b01ef5cbbd593e72ef67d6fe04cb42c48e43ed0d54445c5847cf9a9827d481` |
| `scratch/wave292/track2/REPORT.md` | 23545 | `43bf4b0ce9bf565f4c16a4bb908a6302829bdcb8b884d8c39331a74dc33d48f3` |
| `scratch/wave292/track3/P84.patch` | 5586 | `7d695cf359dbbeb57a5cce59d27843e672b8a44661085af748b8e8ba97506243` |
| `scratch/wave293/track2/REPORT.md` | 26044 | `2ad20367d624038fde5d5da702bf8600173a4acdebe55b038699c7adb6b18ab4` |
| `scratch/wave293/track3/P85.patch` | 8244 | `5a4ca1fa93a3634b8d177fd647f45711c3dbf757ffb681dbe787df9a435fbc28` |
| `scratch/wave294/track2/REPORT.md` | 28240 | `3a9d67d05d7e3e19688f1975c19800e709016f0bb571f3580746404124b16176` |
| `scratch/wave294/track3/P86.patch` | 10489 | `f2ed66a8932cd6f201a2dd9f19461f80ab7f5ddc38fc3a1542ae0ca6a6337e37` |
| `scratch/wave295/track4/H90.md` | 29440 | `422aaac4002f8cc3928047ee12147839976de55f6c89a567fcb8084fe4d8f9f7` |
| `scratch/wave295/track5/P87.patch` | 11479 | `d90015384540531eda734792e7cfa91ef24e5e452faaabf1b4e8aa3847c158db` |
| `scratch/wave297/track3/PREREG.md` | 27627 | `5cf83ba932d1697b26c418e35de565f398d618c7c9a5415b7a111f4c086fb045` |
| `scratch/wave297/track4/patch.diff` | 5297 | `48b9736520ed91e88b2b0030118f9c7b158fcc413d6e025004a9a91fa065da3e` |
| `scratch/wave298/track3/PREREG.md` | 23147 | `cc669c6793b39287614b335d245332189fa684f6d67fb9aaa59737408b49305d` |
| `scratch/wave298/track4/patch.diff` | 6169 | `de70d539c1845a4e8129936373077f1b3e778f6c29b8d12c83e109396a243f02` |
| `scratch/wave299/track3/prereg.md` | 22033 | `8a7ab4366f8c85a9dc79fa04844b145200837f03c9f42c25bfb4d8433f1b7f13` |
| `scratch/wave299/track4/patch.diff` | 5689 | `f2f2bb8550bb0a14d7a1331f1468cd5f5b9bf4f5491d6ef06fbb088115a9cffb` |
| `scratch/wave300/SUMMARY.md` | 2981 | `d50ed8f1ad37fb8343ccc421d20b9a50b6f34750cd024991cd00da31cf6ba4e9` |
| `scratch/wave300/track3/prereg.md` | 13505 | `6901e6430891454c6577e072c6c758f7cc58c34e1511b46de76588e4d7d809bc` |
| `scratch/wave300/track4/patch.diff` | 10758 | `a5cfc8add7137a26e5f61571d653a64bc228d5ca8ce9aefc89dbf1e87dbac5c8` |
| `scratch/wave301/SUMMARY.md` | 4178 | `996b0214ac5d228b78b0f76c8d32082f00bfacb62e2cbbe64a5f042e533e3c2e` |
| `scratch/wave301/track3/prereg.md` | 13659 | `d6212c4646285f9bcfd0d60656847be294f3748477c8850dd48ae9cb679b2699` |
| `scratch/wave301/track4/patch.diff` | 6855 | `9c720cb03e5b200864cf5e0cbe5451a39afaf0934f5b165417a7c3716eb986ef` |
| `scratch/wave302/SUMMARY.md` | 3606 | `894793ea15a94fcd6624739c48d38af99806489283c511fa96d86dadc3de9372` |
| `scratch/wave302/track3/prereg.md` | 18207 | `76e0a485409e18a60760e91dd01a5242c6a923fffd02b6b4bdff062581e18ca6` |
| `scratch/wave302/track4/patch.diff` | 11209 | `15c3385a9975d1abdb1008b16c0eeb9d2f9b9da1b00c0caeb653eaf906f9f0ad` |
| `scratch/wave303/SUMMARY.md` | 3981 | `b36f2612816a1635e0f8d96677356ce7457db613b441b4cb51c1d6a52f86962d` |
| `scratch/wave303/track3/prereg.md` | 20383 | `149f605ab9294ef92f002a88d21d1c6a83267af4bbb2436a07f276c7bd376317` |
| `scratch/wave303/track4/patch.diff` | 5522 | `f47673eb46cd87f259a789c6f443a32143caf9634507a7cb255b2befbf8c2a0a` |
| `scratch/wave304/SUMMARY.md` | 3475 | `240a8f5720a8068db78870ca5ac424e03ad294cca943e793cf6c97c7ebfb3e31` |
| `scratch/wave304/track3/REPORT.md` | 20112 | `a29b007ac4cd2af85be75a305e91ca673e3aef9a5b9559297ccfd89aed14d86d` |
| `scratch/wave304/track4/patch.diff` | 8825 | `6e53634061e64004f4458a6e9779814e90332c4971eb181f97f99517fb88963d` |
| `scratch/wave305/SUMMARY.md` | 3443 | `35095211a13445dbef28d57fbd2b55e0a5d26dc8fa7694f225ce97603040f189` |
| `scratch/wave305/track2/REPORT.md` | 21845 | `3157e72a9dcf4371cc02f3e9ef4aad6819b44f179815d7a58a2f7d2e21fb8802` |
| `scratch/wave305/track3/patch.diff` | 5645 | `f8e697e2a074800ad42fe50659fe4cfc13e9ecaa13f90586dd8d043a7cf0d5be` |
| `scratch/wave306/SUMMARY.md` | 3986 | `a6c98260bb52c332a1bfdae1bbac9ddd2c4e1531a9e07e99009f9fbeab9f1680` |
| `scratch/wave306/track2/REPORT.md` | 23961 | `ec67aabdd821c3e2a7debc60b6bbcd6856c32b611f0f3f5e0e1422338053c876` |
| `scratch/wave306/track3/patch.diff` | 9394 | `013acdb858b7d81e1d087f042ffb928f86aa55a576cf6700ea04bd70acdd4d41` |
| `scratch/wave307/SUMMARY.md` | 3410 | `36f19d4ac86a1b796bb29668d3c1d28b719b686cc68154e3604e7c780474aece` |
| `scratch/wave307/track2/REPORT.md` | 27392 | `bdcb45cc05486ebd877d8219a4a355ae7d9d16fd2fa1a5151725af7497c0c3e0` |
| `scratch/wave307/track3/patch.diff` | 7647 | `c291b4d71fbc6599d90606804c416931ed90918fe5f5e7c96ed59ad14afd40c8` |
| `scratch/wave308/SUMMARY.md` | 3086 | `30e60d346f98ecf7dad17dba4b8f53257b99cc2e50472cdf9307cbaf660935e7` |
| `scratch/wave308/track2/REPORT.md` | 16089 | `98104c7de340fa89f31f23991f6e54c4c67096c8fc215bef17c17a09470aa451` |
| `scratch/wave308/track3/patch.diff` | 11600 | `4a4e1bfe15351cf86ea22c16744e145935d4cde6ead5c6b4153dbd32ad4b68da` |
| `scratch/wave309/SUMMARY.md` | 3817 | `ae6413cc8c9537bdeed2dbece9048c6d25c20eadeb98bf46b5783b39b9199f54` |
| `scratch/wave309/track2/REPORT.md` | 11891 | `8a4b66293a288090522e32b8c92e95b0ee67125715179abee569f0cd0a2acd2b` |
| `scratch/wave309/track3/patch.diff` | 9628 | `c53560755cb87a87047a751514a9ed86cb114ae645cdc9d513cfada496bd56a0` |
| `scratch/wave310/SUMMARY.md` | 3932 | `affda5aa26422517a01a4591f5193122c29e300ee9c7d67918300c4fecffb88e` |
| `scratch/wave310/track2/REPORT.md` | 8051 | `b1ba3dd290edd8e5b34e76d12b0b121bfbfbce63b0b3066facdfa50bb3f41853` |
| `scratch/wave310/track3/patch.diff` | 11172 | `b8a924f783086bff8b1b44ae0c94e4201ea7cf2fb2728a8e87b09ff17a74e872` |
| `scratch/wave311/SUMMARY.md` | 4065 | `1a7d08c8ce4176a195e21bb6e7cc5f10a97f22877e161ba5a977bd74d43be01d` |
| `scratch/wave311/track2/REPORT.md` | 12815 | `4f767ca5245dc94995f77de9c6eaa8f3923f84b1fa4376931986672272f7326c` |
| `scratch/wave311/track3/patch.diff` | 7531 | `682b452036d92469305c758971c3ad6202a8b0e55fbb5268d14366043c0140b6` |
| `scratch/wave312/track2/REPORT.md` | 14938 | `efd7223e679b370f95f58ac1d4b1162bd02032e3c547b6cf635eea3593ade663` |
| `scratch/wave312/track3/patch.diff` | 8569 | `e3973d47f8c46088c476fe546085fede465123049a6a7ba681ffeb2f31bc4df1` |
| `scratch/wave313/SUMMARY.md` | 3120 | `5b666008a16cbf22f9ce0e1563a2e72e0bdf7b04e22ae2cf07c852ea35b54a79` |
| `scratch/wave313/track2/REPORT.md` | 15566 | `19bde6dae22bc7db6fe11f8b034322928f4dcec857545c54cad7fcd238717690` |
| `scratch/wave313/track3/patch.diff` | 5278 | `bbabd80c2f94adfdfa7deeba1745a7699cb0fdcc7d88f30c96954c37b9f7b0a7` |
| `scratch/wave314/SUMMARY.md` | 3346 | `21e1e44552339df52c055ece4e3b4e1ad6ed14f5088d0a2817cb1db300c97b20` |
| `scratch/wave314/track2/REPORT.md` | 19972 | `5b6078370d338ce6d41a180edf88d2df15f7be2d231124e73b1c5ee731deaebf` |
| `scratch/wave314/track3/patch.diff` | 7624 | `94089fc007afb1a4d6dea091bff3d386faed3160fd67621d41dd96437809d22e` |
| `scratch/wave315/SUMMARY.md` | 3231 | `32d515f28df4b56035b98a7124209d4abb757ba2acedc6f46252c22c7033c3f8` |
| `scratch/wave315/track2/REPORT.md` | 21443 | `cb0c7e88f769170dc9443b017e113eca15557f5a2d787f3e0e6b3605f3aa86e0` |
| `scratch/wave315/track3/patch.diff` | 5202 | `88e57d5cf935562eb2dac405bf382d46d2023e8731edfab1257597e33238f64e` |
| `scratch/wave316/SUMMARY.md` | 3467 | `0fa3d396508ae5b855814a95b826f578ee425171613acd9542d5b989e6f9c19a` |
| `scratch/wave316/track2/REPORT.md` | 22773 | `3d638c8b4bb6afa842cf82b70760473ec28ff2e990646943e43dbe3ca404953b` |
| `scratch/wave316/track3/P107.patch` | 6705 | `41aae86d1ee3d464a5e7a96be9fa929521f375fb5e9089015472f111e2effde8` |
| `scratch/wave317/SUMMARY.md` | 2859 | `369133e2622717ad109b7595db806b73b7233bd21f37c5e58f45a9f50beb8321` |
| `scratch/wave317/track2/REPORT.md` | 24477 | `49fcacc59c8acdc53f9831562b4415884d39af917fa56333e007af228b4b0ff9` |
| `scratch/wave317/track3/P108.patch` | 5546 | `208acd1d45933a4739594728e736c16f7961f0ac666a402d820fad09c17dc182` |
| `scratch/wave318/SUMMARY.md` | 3472 | `014583520468e94d17c412f5eedf738c05427cf757a83370a68559eb921c9991` |
| `scratch/wave318/track2/REPORT.md` | 14545 | `4869bd483130b8b9c01c70072762d6891592d2e0b4a9690520af7089e63f4039` |
| `scratch/wave318/track3/P109.patch` | 7591 | `ed429c3922d440ad288381a7d6b3c8e5e82dc45cdcb6fad53b1c1d4ab1f0f334` |
| `scratch/wave319/SUMMARY.md` | 2482 | `ae5456400587b9c1c7c1158d5f15b418efea7ed70e79410e1fd8c226d849e559` |
| `scratch/wave319/track2/REPORT.md` | 19681 | `d42c44cd6a377ebb3ecfa101d817cb554099bcbb9f80078f5ff92f112b44a10a` |
| `scratch/wave320/track2/REPORT.md` | 20196 | `c94100bf25f482bf81c2775f8b747179dd8699988ed709b10cb50df3b7d247aa` |
| `scratch/wave320/track3/P110.patch` | 5242 | `4ea25e230dcedab45da46f3040e64ad77347d1208b1a54181623172bc11f5cc4` |
| `scratch/wave321/SUMMARY.md` | 5243 | `23fa998fc0cd07ec4d24b2440eabf9c85c21aa726a59ecb0f013a36d581825aa` |
| `scratch/wave321/track_b/prereg.md` | 9831 | `ed593060e9f70936b2c95295724b326ffc477e8ac586cd67902b0c8e840dcd15` |
| `scratch/wave321/track_c/P111.patch` | 8060 | `4386675841549968eddc5c4c83155d671eab7f968f4bffbbb1a9190d6ac5e229` |
| `scratch/wave322/SUMMARY.md` | 2577 | `1a117e8ab77cc3f30f304ec77f6554f879514cd2104c0d5b7f1553910c331745` |
| `scratch/wave322/track_b/RESULT.md` | 21185 | `9ec417e0ef889a913361166691459699e68a117eff427d77481e823e74ccb956` |
| `scratch/wave322/track_c/P112.patch` | 5269 | `e2d0755f0144cef69b09090bca7e0ab53f5e508ca9178977dfeda3c696b42d46` |
| `scratch/wave323/SUMMARY.md` | 3541 | `b718864fc475a439b4090d3f22312b0ab3d07097ec42c28f7e268ec017a9a310` |
| `scratch/wave323/track_b/RESULT.md` | 16251 | `f8062fb700d60903ccbf002cc1f471792cc3ef89b8fb403f56a0f3f037fa6b50` |
| `scratch/wave323/track_c/P113.patch` | 8246 | `d397f904693164f87322760f6b232ce121744658ce236779c4870b6b32e58e9a` |
| `scratch/wave324/SUMMARY.md` | 3874 | `365b8ce4ca5f663ccdc76621c3ae01a5c2e96f09c1cdbc31b52533beae91e11a` |
| `scratch/wave324/track_b/RESULT.md` | 17580 | `3d39368af327c33983341613d3d8b49334978ab52f0abe77e26c876ea00dc010` |
| `scratch/wave324/track_c/P114.patch` | 5840 | `77948a8c00a0bab9d559595d29d7b1a48e671a0d8d2584fd2529dd29455a121a` |
| `scratch/wave325/SUMMARY.md` | 3792 | `50421d25a141ac627bca25a1dc8e3c9912367478b6a114afe8b03c9656498a87` |
| `scratch/wave325/track_b/REPORT.md` | 19157 | `b725ffc1210a41b5e24e35ec804bda30198ec6f5630ff6e52cfe3d73fb6236ab` |
| `scratch/wave325/track_c/P115.patch` | 8793 | `e960f3151e8ba0131910d9c0efaf61498575d0ae35dd44c58357f0b4056f4729` |
| `scratch/wave326/SUMMARY.md` | 3686 | `a0850ea2ad20dc4dbf287ac07222b42e02ad67698a72a6fe97106dc15c0d3f78` |
| `scratch/wave326/track-b/SUMMARY.md` | 21505 | `aea0a47ee882cc6da483b9effd883000bd8064accacd28e262397c144655e064` |
| `scratch/wave326/track-c/P116.patch` | 4859 | `481a98ba51a02691da2c2f9623abc1004f76c03bff0f365eb32dea17546ed59e` |
| `scratch/wave328/SUMMARY.md` | 4585 | `b50abcee357f116ed6c153301f8d19befabf19f9f3369da7a1e08d378998b6d8` |
| `scratch/wave328/track-b/REPORT.md` | 13409 | `c10e38d6770fa51a6252adc5f91eca6b6ab253a555a77acadfd77ffa64f7b75c` |
| `scratch/wave328/track-b/registry_h1_h138.tsv` | 15589 | `05700e4c04661824ef78ead6ddc1670e981bdfdfa210e3f280788c3bd8802428` |
| `scratch/wave328/track-c/P117.patch` | 7133 | `f0fe739ef675947e964d6a20df8d0ffd380b83431fb1eac42d43d9b2a081eede` |
| `scratch/wave329/SUMMARY.md` | 3592 | `fafa13f4fef80bb6eff6535f6dea876b64297ef0ddcf294f6cf7f284696b6b5e` |
| `scratch/wave329/hseries/REPORT.md` | 21641 | `7e9d0cab75526d7f1e7562d198bf1f69fcd3e4a6b79da5bf42cd9656b88ae3bd` |
| `scratch/wave329/player118/P118.patch` | 5134 | `664e3ad1becc4053bc077478d0aad09645d013a9bed51f6fc005481418b2fb73` |
| `scratch/wave330/SUMMARY.md` | 3392 | `05c71bc9746ff1ac326f5cdc9ba1c379aa417ef9ce02d6918e1d5a009b7f9aa9` |
| `scratch/wave330/track2/REPORT.md` | 22200 | `035687be62bf198351c436be045b88d5762b7de83faa4b930245f9fc832ec4bd` |
| `scratch/wave330/track3/patch.diff` | 8312 | `9981e274bc13d1ec7dbc955c870f94a854f61c7e264558b0ce4978df8b15cf35` |
| `scratch/wave331/SUMMARY.md` | 5070 | `5bcdcd26d819a7fb6da5301c5fe3b954045148d001db28201d977e1a4c401641` |
| `scratch/wave331/track2/REPORT.md` | 17662 | `3d4f967c19a93beb401f6e60e1a3152286c808a25d2ecf6954df945e88f57269` |
| `scratch/wave331/track3/P120.patch` | 6303 | `6842e292332dca0f40e27c7a93f12d715d88cca95d839c90d949c5a7c299e8e8` |
| `scratch/wave332/SUMMARY.md` | 2077 | `3c33604c773ca415702c19753964fa1aa066c800779fe8d4094f64e8ea6811d9` |
| `scratch/wave332/track2/REPORT.md` | 19763 | `4688023f12f81fe3e0f857a5578ce211e68d55d6347fae014b193a683090e587` |
| `scratch/wave332/track3/P121.patch` | 4752 | `d1bd38c1b502d060dea21e0d15041fb7ce3dd43c72441c0f3689ec7f97cf0f64` |
| `scratch/wave333/SUMMARY.md` | 3707 | `b4f1b127f86322ff5b62442f96118f1fdc20d7d970f311d63a1962017fabf626` |
| `scratch/wave333/track2/REPORT.md` | 23417 | `272809ca20960866e21f85a793eb131cf73d243663e860b3730b840dc9658e8c` |
| `scratch/wave333/track3/P122.patch` | 10265 | `e2d5607b0509e18edcb0e456d96a6b226e0641e18f2fc59822e761e6192c2e77` |
| `scratch/wave334/SUMMARY.md` | 3648 | `9a25509dfed36505c2051412910a0a63528a068e8a1d7323b53a98c4dda94eea` |
| `scratch/wave334/track2/REPORT.md` | 41979 | `34eb25f123ba7766ad74d3918730423c461832b26b966dac464a18de961ba9af` |
| `scratch/wave334/track3/P123.patch` | 5651 | `822a285d730aa597a258aef63d40f35d5b515d4b28cab3dec8040fea57f0abe5` |
| `scratch/wave334/track4/patch.diff` | 6848 | `896345fd4ca8af1f640a92e1bc3ffdeb5e43ef8db70b244a30536060c7be41d2` |
| `scratch/wave335/SUMMARY.md` | 3519 | `6a346f9149dce6c7c14627a9ff61834d5f7cc36866f5d62640a80b09a40b6840` |
| `scratch/wave335/track2/REPORT.md` | 44090 | `a003d1d7f90e02f47783466f1ae7e59fdb020e29762216cd69df5eb538cd68d7` |
| `scratch/wave335/track3/P124.patch` | 7712 | `98b55a5da4579d01604225e4999ea903aada28fe081ab87485f652eb97efea17` |
| `scratch/wave335/track4/inherit_extended_analyze.patch` | 6959 | `48ef9c14522663e9779a623ed3795d4080f1daa20bde88bbf6d489738ffa4beb` |
| `scratch/wave336/SUMMARY.md` | 3316 | `e5ab248a338763fd60a852e9c7d44b3fdf60e7ae54ff8fe4334464067779a7b3` |
| `scratch/wave336/track2/REPORT.md` | 46357 | `6ac9439094ff54edd8b9543ffb11933f2c791c08769d6f93204e595393e8e504` |
| `scratch/wave336/track3/P125.patch` | 5855 | `6ab94d09bbcff23407def31ccf970d549cbc9c8bce3744af845b21f7e0e34dea` |
| `scratch/wave336/track4/ai_mlp_weights_to_pt.patch` | 2885 | `0e666e08673640884c08f655f4b442bd8af9ce17d4a2dc4f8b6b3c5785d3a573` |
| `scratch/wave337/SUMMARY.md` | 1909 | `886da204f4f330aa94dfc2e3dad5b361ae78bd3539f7abc24630f48dd52fe8b4` |
| `scratch/wave337/track2/REPORT.md` | 23959 | `5946efbd7371d93327dd938c37f741fa2e78c97248e41863fe6401f2ece2d7a4` |
| `scratch/wave337/track3/p126.patch` | 8343 | `9eb00699e2fa6a2d2b84d132fbc67ddeb0ae9e30b329349af256f794150c8af1` |
| `scratch/wave338/SUMMARY.md` | 2067 | `ebad34fe9de843f82abf03d59510b448bd6782437562650270c57ebf3ac7eea7` |
| `scratch/wave338/track2/REPORT.md` | 23935 | `5a0859f99050d11306f25c43fed741214cec85ddff8339d816990db966c38abb` |
| `scratch/wave338/track3/p127.patch` | 5306 | `5eabb626d1fee6b8c836303e2fd2ace45b3ab2baf79f1496b625dbb9a4d1b998` |
| `scratch/wave338/track4/0002-wrapper-test-no-assert.patch` | 1592 | `312668dfcd93ba539b1582a2e95076f2ceabd8858d861cb9d9199c677f30617b` |
| `scratch/wave340/SUMMARY.md` | 591 | `b240bcc39512fc47bbabaa06ca2da52ded633ad0697f062de53fdabc098d555e` |
| `scratch/wave340/trackC/p128.patch` | 7834 | `f791e33e893109756801703dc68efcefcfdb1658fbc2378f63f37ac074b184b5` |
| `scratch/wave341/SUMMARY.md` | 2655 | `803431aff60a87653a986b10faced38ea8d6e023960ab62b443f4fe790720aec` |
| `scratch/wave341/track4/p129.patch` | 6089 | `a18d842a902ff8ee189a1df8856a2149d6b0db70ec7e980180908d135bb0b3e4` |
| `scratch/wave342/SUMMARY.md` | 2987 | `6515f2e102d1a6405425775326e3c4ad317ed0f3e5022d1a86a79933efaf8ec4` |
| `scratch/wave342/track2/REPORT.md` | 8958 | `d2e772a19d4c41814028ba2e71281d5983a61a178a6048f0472d324f5be9432a` |
| `scratch/wave342/track3/P130.patch` | 7913 | `8fcf82abccf762641f0dee9e69fc7721e124c75a0f44ffa9d2ad16f77e31521b` |
| `scratch/wave342/track5/REPORT.md` | 4589 | `88d3dc22636cb3670f1bf1b55dcec01c8cec2834c1ca8e2188c1c57a54a1c543` |
| `scratch/wave342/track5/stream-buffer-quadratic.patch` | 6652 | `a17a084269d1389140f19c37ec4dfb929c64cb9d5fd8862e23da3b632ecd319c` |
| `scratch/wave343/SUMMARY.md` | 2412 | `49b979740fec9c42ab6d7b043b7df8877af00aba1a0d43e2d92e197e946df5ef` |
| `scratch/wave343/track2/REPORT.md` | 12766 | `9b7d41466e228f44cc158384daddb53c9018112df969e27fd263a8acf660b69d` |
| `scratch/wave343/track3/p131.patch` | 6400 | `40bfec69d5e63f2a197b3be43777655676a0fc4ff7ae9010f6f3e6376ebab921` |
| `scratch/wave344/SUMMARY.md` | 2610 | `68d63913d6c6ef3a242ce2d341c64538e3516be264c55040fb8dc051421e7d01` |
| `scratch/wave344/track2/REPORT.md` | 12470 | `88b137b73b76b51644cce8ecd4492cd4f14e954229f9978f083ce2882a08f0ef` |
| `scratch/wave344/track3/p132.patch` | 8122 | `cfec7cea01833f2c8abc7bdd626eda1ee5f4592ad480eb9ce5d5ad555d985dcb` |
| `scratch/wave345/SUMMARY.md` | 1573 | `2511b3f74674f3c280c2cba3421188ff11d93ab536befe0b116c2815d65fe19c` |
| `scratch/wave345/track2/REPORT.md` | 12910 | `62a9d916a89d839139045b896c54eec577ed3d80f0674507ed25f0632f182281` |
| `scratch/wave345/track3/p133.patch` | 6408 | `7c8686641d22fb82d99c8d50c291e7885af0ef189e98b91dda67674210731d5d` |
| `scratch/wave346/SUMMARY.md` | 2238 | `e6ffb599e596200cfff29bbc1515a640ceafe36b81d16d1a7a91bc74f499abac` |
| `scratch/wave346/track2/H191_PREREG.md` | 13642 | `261104072b3b8c3123cc9b22569df38395756f2978468ab814419dd95211a1b4` |
| `scratch/wave346/track3/P134.patch` | 8080 | `fb26d1d457026c19dbc6706828cde30ae72105198f5f9603263441d78b55fcba` |
| `scratch/wave347/SUMMARY.md` | 2285 | `1922846616e355b89999b7256daf319b8f3677bf38e087116f99daf909883ae2` |
| `scratch/wave347/track2_H192_prereg.md` | 14226 | `f369d10af7ae03262cfb3714e977e2885f88a0195c735ddccb44692bf04f8c9d` |
| `scratch/wave347/track3_P135.patch` | 6692 | `6e78783bc1ff6811f02714a30fe1c840af777bc7ab7c263f558f0c9e3f4e54ce` |
| `scratch/wave348/SUMMARY.md` | 2653 | `e7944ee6454c4bc5cabc18379f91c6e59768b682ad0674e022433eb725c69820` |
| `scratch/wave348/p136.patch` | 8240 | `761e91d6257415382cffed1cf43f1e5a50ed91035042ac982e4926b84ca68599` |
| `scratch/wave348/track2_h193_preregistration.md` | 15343 | `ed1dc895ab9680717ef359f60cd43c0be4b93e28ba9864920df4a1469587bdf6` |
| `scratch/wave348/track4_benchmark.patch` | 4887 | `b509c920969e0851d96214b304fd712cd782ba56ba3686ac172a1ab74157a09b` |
| `scratch/wave348/track4_failopen_audit.md` | 6147 | `42d62d47316aac604d2ad268f407498ef9d1e06800d227fda53c18baaac1979d` |
| `scratch/wave348/track6_checker_residual.md` | 8475 | `a600d60f3213fe8ef8df6ec59547ac0de9d60eabeec3e2e6195848122140c928` |
| `scratch/wave349/SUMMARY.md` | 3191 | `5b28e05039c402a060b093870c7664fd3167af58c3b67fa098c40f72c9ca31b4` |
| `scratch/wave349/p137.patch` | 6733 | `957f95f995e12c87bff2118c137e3534a7bb981c18d7c670fa616a35f0016b11` |
| `scratch/wave349/track2_h194_preregistration.md` | 20353 | `146a97e177c27ad64d06272ad267e42671d40bc24bf3e5da5383dd442ed7ca8a` |
| `scratch/wave349/track4_d7d4_gate_check.patch` | 5865 | `2e0c8bef7409fa21b95366e517b0782a299ca246c46e3e1915c4fd313a241319` |
| `scratch/wave349/track6_checker_residual.md` | 8496 | `6e97799299daf0cb8f25204f0e93f8daf9c6f32ce15f265da32b2b15c77bf457` |
| `scratch/wave350/SUMMARY.md` | 3050 | `7a0093cebe78202cd4c76b50c31493de3dc33f6e62324441478e0f2b7ab11440` |
| `scratch/wave350/p138.patch` | 8398 | `9ba914f6e9130453dc094ca6f4b33a3100bf45a5d1cdf5e17bfe7a1f1fcc5627` |
| `scratch/wave350/track2_h195_preregistration.md` | 21050 | `d2f3a8a2a79205330d2071a371e8e7d7acfc97e1b9ce61fe89800aa159fd7295` |
| `scratch/wave350/track4_inherit_form2_precalib_stage.patch` | 5463 | `537c98a86b8f760dba9b48f45adfcb9d813549e144e12e2bd3ed9b68cd7fd414` |
| `scratch/wave350/track6_checker_residual.md` | 6424 | `49dddefc0139dcb09e80b0fc1a097801313ef852353be6e5f78e46acb6ab74d1` |
| `scratch/wave350/track6_ci_harness.patch` | 3193 | `e32c679f0ffc77ded1bbddaf3453306bbc65dad24c4aa0a0a53069a01d9d0a76` |
| `scratch/wave351/SUMMARY.md` | 2451 | `da5746a726f689fc6396de978b3f392cfb380fa17df85179a8204fa8e3e7b1fa` |
| `scratch/wave351/p139.patch` | 6710 | `c6c967b429c52a35032a407c540ea787390187ac16fdcd35e04527b0ec436c2c` |
| `scratch/wave351/track2_h196_preregistration.md` | 18618 | `806a2ca741872b74c4034af97ea169713d3681882243874015facf4abd494c7d` |
| `scratch/wave351/track4_cross_stage.patch` | 1542 | `fd64c9a9fb3c74b1d0b8849d9a970e1d089fa07347dd6e85768a5ba44d2dd87a` |
| `scratch/wave352/SUMMARY.md` | 5065 | `85fbf0d8a8d43781fe0dfd615820ba0b95b9574d9eb052d6e4ee43a08c9429eb` |
| `scratch/wave352/track2_H197.md` | 21025 | `58b9239b4e0e92f7a3d35e7cd2ea54cfd678d954f72ac62e9d5cba82b5adac60` |
| `scratch/wave352/track3_P140.patch` | 8285 | `e302dce6166930cf77579f04edea976bbe43fce74dc91566c7843a63899b4fac` |
| `scratch/wave353/SUMMARY.md` | 5143 | `73427dd94d7607cfaf9fe4849df8c59f610a4e15ef4357d78b5943a28a5a369a` |
| `scratch/wave353/track2_H198.md` | 14634 | `e0266f80fb4b5aeedb14d45cb9498d9f342e41e512d415ce6b5e1ea0df6d04e2` |
| `scratch/wave353/track3_P141.patch` | 6784 | `b6ae6d610855ebe0ad00c14195b75f4630d8b64141b6cfb92c1c651341a8f2e6` |
| `scratch/wave353/track4_failopen.patch` | 5378 | `b533bf296b708b49e26e594c9d56e698329924a41c2e497c18e6d9c992697908` |
| `scratch/wave354/SUMMARY.md` | 4570 | `4ec16d3d72f50029ee5e4e4469ae842ebfc0b314db4066abac800db66f1d288a` |
| `scratch/wave354/p142.patch` | 8357 | `fbdff98fd6a58e9f8abd7d7556239fd9d2cfc23abd3ca7e4136b3616ab15fd62` |
| `scratch/wave354/track_a_h199.md` | 13191 | `0721c4b9fc5ab401151d27bb903e6ddb807d87caed36a8479e6001741af03849` |
| `scratch/wave355/SUMMARY.md` | 4703 | `d507fd8e025a8aa0608a352aa08112e291990c0b4455d6143e16f523231d2349` |
| `scratch/wave355/p143.patch` | 7326 | `f22b6662b365998848334640a3ccb32ef6362407a4ef107c3edd7b1333a797fa` |
| `scratch/wave355/track_a_h200.md` | 17582 | `5f496a35801b8da36709af9417e71f8843961907fc003b35c99ed4257df03f7f` |
| `scratch/wave356/SUMMARY.md` | 4770 | `16c1989e5cc47afad6d707e8e507546242f0a69e18417433cba29e9b6058a87c` |
| `scratch/wave356/track_a_h201.md` | 19525 | `a9d4fbd0a5e6b9c49e90dd3c1e920eeaf4031afd8960eb12b123dee9db922c16` |
| `scratch/wave356/track_c.patch` | 13089 | `3479acadadb1ab1f62c67128a49fa0012b8aa3d6241e43a647a66e34e21a0317` |
| `scratch/wave357/SUMMARY.md` | 4685 | `da5f1abd2092f62e7ec1e8baf7c20661a7944ddf79f4e5c345e7f6fdd559ba94` |
| `scratch/wave357/track-a-h202/PREREGISTRATION.md` | 20822 | `353ad34863d47f0fab90c8adfc32f4a78185acd91b9f9d6224e8e6803d1d005e` |
| `scratch/wave357/track-b-p145/p145.patch` | 7371 | `8a20f6f8e9440214b4043d2cdb454633b7542c250d460f900a39ebb17152895d` |
| `scratch/wave357/track-c-audit/sparse_rank_probe_failclosed.patch` | 3803 | `d82fb46474ab68965efc3cf7a5102b426c644ed567673382eb292f2320b5172c` |
| `scratch/wave358/SUMMARY.md` | 4653 | `92018db776ade0eb977babbdda2f80df9487c9a666514b2ee2388a18e70e5006` |
| `scratch/wave358/track-a-h203/PREREGISTRATION.md` | 20008 | `529823fb957032dcd9e958cf35f5ed99ea0eef93357c46a195e97f107d70aac2` |
| `scratch/wave358/track-c-audit/ai_eval_fast_failclosed.patch` | 6863 | `79998166d8ea3e000c25cc4dc02989afe77cf5d50177b97da9d3a5b6308fc0a3` |
| `scratch/wave359/SUMMARY.md` | 4750 | `0a2a488ab57bfef8e2c5da5b6786e01a5e6e68d4a6d725af962f5423c5b5f1cf` |
| `scratch/wave359/track-a-h204/PREREGISTRATION.md` | 21206 | `c87edc55a47baea00a3ef12dbaadfa130ad514f7a6c0fa1136065a0b91fde3a5` |
| `scratch/wave359/track-b-p147/p147.patch` | 7478 | `10d98f43cedc48fb0c6411a81ccd15f5b88b1f787240ab9218cf5c6ff23f228c` |
| `scratch/wave359/track-c-audit/fix.patch` | 7656 | `e9950fadaa0f3c8b745b3cba29b1cad81df138f6f25abd4e4bd2d5bc74e967dc` |
| `scratch/wave360/SUMMARY.md` | 4545 | `56b235c77690a7b7a60ff5d22927b2666351dc11e6b519f2b0b635c17a5d3768` |
| `scratch/wave360/track-a-h205/PREREGISTRATION.md` | 20412 | `d737d9671f7bf871bba1f2516d47347d43a6c11f0e872bb0245931cd2328ca4b` |
| `scratch/wave360/track-c-audit/fix.patch` | 8693 | `79d6e512e41b97502f271a32b19c9b2731a4a1603fa904169dcf5a9e890464a9` |
| `scratch/wave361/SUMMARY.md` | 3155 | `8d95c23deff9e9b06ddfa9d05e75732ffec77542e1931d748e8719bca804521c` |
| `scratch/wave361/track_a_audit.md` | 11138 | `6fdce1f54ab63321d95cb0a0b1740ece1d26814308f3241c306ea331e88fb87d` |
| `scratch/wave361/track_b_h206.md` | 18105 | `2563aa00281d62299f91b3aa75ec309f6ccd076a7998ba671952066749a0c0e7` |
| `scratch/wave362/SUMMARY.md` | 3392 | `884c34b2114300a6561477084ce4a224fc286b1aa328581b31d0c20fe8e96d53` |
| `scratch/wave362/track2_fix.patch` | 2733 | `374182706155fd785a45e54e53c8b1fd5545ace14b0fd28d7583d627de64d594` |
| `scratch/wave362/track3_design.md` | 10730 | `67f55b4d7595887ea288842184a41d84d4b2d45b7b5c2bbe4f25e0bdf7e3c190` |
| `scratch/wave363/SUMMARY.md` | 3563 | `7dbda7c3e14ee1bec5b7b179d1a0456c4fedb0e8fef18227e74e81333ac1b307` |
| `scratch/wave363/track3_design.md` | 12358 | `3ba65e5d7e134c3e7a77ab2d10c3b81fb6298472e1f54243fcf4ca6398c7be37` |
| `scratch/wave364/SUMMARY.md` | 3966 | `fa81a2834014fe7d84dd133679b6f457186cb45df7d7e735a02d6b89a8f1488f` |
| `scratch/wave364/track2_audit/track2_fix.patch` | 4277 | `c5a17f47d5b2b10fe5961ded6b90c12820704995e8d9501204d286e83015563c` |
| `scratch/wave364/track3_design/H209_prereg.md` | 14253 | `4860100870b4d76a8f628b92a0decabfe7cf498f5a0184d73e7faceaadd30bef` |
| `scratch/wave365/SUMMARY.md` | 4017 | `4bd8d61759c132e713da78ea142817a5d5e32d6252333f04e90ee4baddb3f8c8` |
| `scratch/wave365/track2_audit/neural_probe.patch` | 5786 | `234881a2c5d24c9cfdc16b620f205912a08450a8bc68e6384143a8837288b043` |
| `scratch/wave365/track3_design/REPORT.md` | 17309 | `147138286d290e8871014a45234720c187a43e01c5e8dba87787113a35982861` |
| `scratch/wave366/SUMMARY.md` | 4009 | `212b09aa083a4a88d1d909602ad870a0686da570557ce0f450982c753fc7485f` |
| `scratch/wave366/track_b/inherit_synthetic_logic_test.patch` | 7632 | `46dcb3d89dc5650806acd2cb1fcc58cc5f34472ee1f5f600ac88bfb903e5f7cc` |
| `scratch/wave366/track_c/preregistration.md` | 10971 | `8f405d27e96d34ea62950253c0874c5bb5a3a2d6b9b2129b1fa1550544010347` |
| `scratch/wave367/SUMMARY.md` | 3168 | `4c3513a561d492ebbba8e030c60960ebd819eb9b4a05ecafae98c9e284b6e441` |
| `scratch/wave367/track_b/preregistration.md` | 13666 | `c29dd278babddd21cd80938a2105ca6175b809cc073f353d51d9e03083fca5bb` |
| `scratch/wave368/SUMMARY.md` | 3548 | `37f6d37d610d23cedd676715073181d50054e1ce68a108c6cf6c49ff3b17a59d` |
| `scratch/wave368/track_b_h213.md` | 16147 | `4a43a2d4e70f76f2cce989b9c8507a06e87feda8cf4d06c19b4d119c4feae7cc` |
| `scratch/wave369/SUMMARY.md` | 3065 | `9c64c05d52d34f7f9c3327ac0350a5c9f881bdaefef9c25b855a757934d80970` |
| `scratch/wave369/track2_h214/PREREGISTRATION.md` | 26252 | `58cded75dbe4d5af2e5a0c30210c1de77fb62c71676f8e8705f899d4f9b0c6ab` |
| `scratch/wave370/SUMMARY.md` | 2223 | `6320ec427fcfe2da2ecb48fefd85074728f50bc943f94324ae919dc81e22683e` |
| `scratch/wave370/track2_h215/H215_PREREG.md` | 19538 | `649c8cc8e48c1c5dff64157240dd508a4cfe9c76867d89463e76fe4cc77e29d6` |
| `scratch/wave371/H216_prereg.md` | 12036 | `de98c26a957c8c2a29c30ceffbcf4d68833a8532184b9558648a5700a33cf4a3` |
| `scratch/wave371/SUMMARY.md` | 2942 | `4236e2e2d0ea923303eb920fde7974c330b3dd284cbd16b1b299a5c48466684b` |
| `scratch/wave372/H217_prereg.md` | 14674 | `e5dd845db95aa28261929514f428962aec05403f49a5fb4842b3a2db27874df8` |
| `scratch/wave372/SUMMARY.md` | 2879 | `d069ee1774f465239975dea2d41b6017a560f10e13ef950ec8e5947222b47331` |
| `scratch/wave373/SUMMARY.md` | 3351 | `67696f308278338d31b7d1baecb49f510c67936c3afe6e8f3fecbd22ff9967ca` |
| `scratch/wave373/T2/REPORT.md` | 20422 | `807ebbdc4b99fa2213b2f465902202af7d88ce28477bff01f2b25db03a85d914` |
| `scratch/wave374/SUMMARY.md` | 3939 | `daf618c2282d98a844cc3411c44174256ae6b046113cf03571f4128e152dec03` |
| `scratch/wave374/T2/REPORT.md` | 20266 | `6300ed0b70fa1f5e4b0b66691aea6aafa0f13999f576cf59f788dd0d23821249` |
| `scratch/wave375/SUMMARY.md` | 4426 | `6dd7c968dddc444727dd03acb2efabc95d244f302b5629759f0a3fc9b53ee31b` |
| `scratch/wave375/T2/REPORT.md` | 17400 | `8111a794118c962ee09bed1044fcf9bd23b7fc53150d879ba777f94a9e2c9053` |
| `scratch/wave376/SUMMARY.md` | 4438 | `eb4d02c46ee76d26a2a4ca3c114f0e662ccfafd5d0b2518dcb195624a552c600` |
| `scratch/wave376/T2/REPORT.md` | 21524 | `b5991b4f7aac0518f059514ce6c81aeb0988a7fac7a08d74e4a6d705678250bc` |
| `scratch/wave377/track-b/report.md` | 24228 | `d3c7a72c821008686170a20f5d2734d473bd75f2ad5e0513bb1ca6811b368a86` |
| `scratch/wave378/SUMMARY.md` | 4581 | `a58a2813044bb49cb1d1c4aec20aba42627aa13657b1c9d90b66e5c83cb081ae` |
| `scratch/wave378/audit/report.md` | 9521 | `07b1a6969581e2c502b059e40df1e97f40305fb375abee1852140fe5b8ba55ea` |
| `scratch/wave379/SUMMARY.md` | 4589 | `5db5faee50acfb4f66e1632e0ca022947457efabda62cbed20f74fc9e9712a78` |
| `scratch/wave379/track-b/reanchored/P144-reanchored.patch` | 10605 | `b81a944ea9fdb82daf9afba71cd1b544759fc6223a362f7253ea6cd169072401` |
| `scratch/wave379/track-b/reanchored/P146-reanchored.patch` | 10737 | `7ccacf0ab29c3bc552f90dcc5b6eae7de808f96e2af72443bd6411c47f472efb` |
| `scratch/wave379/track-b/reanchored/P148-reanchored.patch` | 10763 | `83cab1b176c9228190f6996f9c14fa2328c55762b9c7530e3393ab6cbd2e1e1c` |
| `scratch/wave379/track-b/reanchored/P152-reanchored.patch` | 7679 | `d23c2e12323c7d06054515589eeca465e4fdce4e5aa0d4da2fc00a37f4436402` |
| `scratch/wave379/track-b/reanchored/P153-reanchored.patch` | 7091 | `760a3758da9b1037890cf783f3e2a8b6015a3877bfedce9254f51a67fdfa6a4b` |
| `scratch/wave379/track-b/reanchored/P154-reanchored.patch` | 7498 | `a6ee36020f1a6f1642f735af3deeb79163ed5c5a03c5167c63db9d8985e987ce` |
| `scratch/wave379/track-b/reanchored/P155-reanchored.patch` | 7901 | `c4de1c813913a1dceee64fa3880fad28c513cef2e8b97b2b1a65844b8bd9eb75` |
| `scratch/wave379/track-b/reanchored/P156-reanchored.patch` | 8471 | `ab5e7590afcc0b950a21ab05b3fea5e83ee017f72ff918b3f3be0920d5597c31` |
| `scratch/wave379/track-b/reanchored/P157-reanchored.patch` | 7820 | `7a1746d063961cdc986d783df5fae4888bf689ea975b53916a4cf92de6e4ebe3` |
| `scratch/wave379/track-b/reanchored/P158-reanchored.patch` | 8405 | `653a26ea7c5b85556262a643d5c434d5d357a9f52c2dfc10da1f2e1caf8e6c9c` |
| `scratch/wave379/track-b/reanchored/P159-reanchored.patch` | 8048 | `dc316bc6ae0588b3782f8e9862f36a06322ed86fb1de580a45e874cfe9860c9f` |
| `scratch/wave379/track-b/reanchored/P160-reanchored.patch` | 9191 | `715aa9c37c9c15df73bc916944fac1021e37ca23b27ec5167d1e54db0f2bd327` |
| `scratch/wave380/SUMMARY.md` | 4743 | `4b4598376bca7ab68a519671cd3782ac675feb9d024f663cce5ae08565467a39` |
| `scratch/wave381/SUMMARY.md` | 5184 | `f5e125c8caec9a56cb973e5d5349beef6c19b318083efbf26456423409673f9d` |
| `scratch/wave382/SUMMARY.md` | 4407 | `83e78baaafca87459a5cdf9c2005bf7857e091096d5c3a6d1d307c92dae4cd0b` |
| `scratch/wave383/SUMMARY.md` | 5454 | `8f20139ac55307993abff267a1ba87a174c6e0ccdbe6e545ad035e62d8c6903f` |
| `scratch/wave384-decision/track1-benchmarks/REPORT.md` | 23332 | `038dc3252820eddba8a7f7a536fe125643feef4b7b793cff4969c6e117d919f8` |
| `scratch/wave384-decision/track10-f3-draft/REPORT.md` | 8229 | `4633d751c7cab407277b9b11669110fdc9ca549ea56082e54fba8448ea184c76` |
| `scratch/wave384-decision/track11-f3-landing/REPORT.md` | 2949 | `ad04c0e1d9a8b19d4f65579d4b0a45a063426d0ab3c5ae04cccc077f80e50a67` |
| `scratch/wave384-decision/track2-codec-release/REPORT.md` | 13783 | `0152714a228906b337f9e6416a45d8ebf8bbcc8371ed1ee1406011426b2ca961` |
| `scratch/wave384-decision/track3-players-release/REPORT.md` | 18844 | `88518be3f460121c379718872fd5e45b8a79d9c6adabac0adeb4e73fbfed18bd` |
| `scratch/wave384-decision/track4-form2-decision/REPORT.md` | 13592 | `c946efc83c9f748f13092bef66b5d5c9f75874f2099c45d2b0f52a42488f4e60` |
| `scratch/wave384-decision/track4-review/REPORT.md` | 8647 | `2edce2b8daba03061d8e6ca763b3b204ab1ef20e27159b5aa4023fa562277c9f` |
| `scratch/wave384-decision/track5-decisions/REPORT.md` | 18143 | `864163aa37577faac88723c067afa49b1bdaebe83e4f1e6ac03e8de23fbc1da2` |
| `scratch/wave384-decision/track6-devils-advocate/REPORT.md` | 21626 | `6811969f6263ac38c98c4501a4733e72fd36bccd1e1280282cf22d867e851573` |
| `scratch/wave384-decision/track7-benchmark-execution/REPORT.md` | 17107 | `697d52c77667e0f9d0454aa61175c7f4008d03e1f00c7839fd069c807cb131b7` |
| `scratch/wave384-decision/track8-gap-closure/REPORT.md` | 11538 | `3ea5f387d93d024fd329a6c23b03a073ca373c126a126bf701b3a11d8b6757f4` |
| `scratch/wave384-decision/track9-release-engineering/REPORT.md` | 15572 | `e9a948d079618fa9b77f26bdda9542e3f040364ae0fcea1884f340cd1c7765ef` |
| `scratch/wave385/SUMMARY.md` | 4564 | `02c671ecb80b70f0506ef09282b4ab3a55e696e3d13d6230cf4c7460998acaaf` |
| `scratch/wave385/track3-preview/REPORT.md` | 18697 | `a23895ec0e42cc3cfb49c259884976c88edc891a8503215f97025ba691b9286e` |
| `scratch/wave385/track4-players/patches/P149-android-remove-soft-hyphens.patch` | 8317 | `487fea865204d95c81ba9144450559b742f5503615cfb4a5a270a94037346a9c` |
| `scratch/wave385/track4-players/patches/P150-windows-remove-soft-hyphens.patch` | 10839 | `df787f03af2b6bd804f770c6d43253e70dfa33bee6d8f064f9dd3a8f36638b48` |
| `scratch/wave385/track4-players/patches/P151-reanchored-after-P149P150.patch` | 7470 | `35ce310ddd351a0e8c3bd3deb085e498578d2fd8768bd44bdfa0d6d345611f3e` |
| `scratch/wave385/track5-release-eng/REPORT.md` | 9390 | `8b608813664c73bb2c687bbbced20633a4f382b20f186cb67ffabc63729109f2` |
| `scratch/wave385/track6-compression/PREREG-e9-probe.md` | 7057 | `e45095d95be8884e587eb7e46ab080dd35d0dcd0394dfa40bea56c8628cbab73` |
| `scratch/wave385/track6-compression/REPORT.md` | 6130 | `7fdd9133a09540373c1e0aca37197bf298627e18bb625f2d53e6002d59b0fdb5` |
| `scratch/wave385/track6-compression/RUNBOOK-remeasure-e8.md` | 9038 | `dc6a19114df9bb98d228fac13152a27fa0f0ddc350da31dbc035a1387630fefe` |
| `scratch/wave386/SUMMARY.md` | 2900 | `16296a22d3b5c8005316d5ffcb8461dfae5d534961e36d318ac44efbd5c3eae7` |
| `scratch/wave387/SUMMARY.md` | 2502 | `53dda7c7cbb717c29f68b496559b301f9cb97b10fcc5ec1d85b588d126805df8` |
| `scratch/wave388/SUMMARY.md` | 3125 | `d380b78880cb69b48c058990035dc0febd78220ed7f13e94da36b4a274310423` |
| `scratch/wave390/SUMMARY.md` | 2832 | `c64dcfb7a9eae836b1494b007b0066012e24de5730f9a039041f5715c10f5c72` |
| `scratch/wave391/SUMMARY.md` | 2460 | `6df36e90ed27b5e5c24fe8d9e6e581f5c88261b3bc8770a2cbf06cf134dc01b2` |
| `scratch/wave391/track-preview-sequence/REPORT.md` | 17394 | `5aa636449fb105806cba2aebcb59bf9f1ff6427b98565f73ce0d35b92895b14f` |
| `scratch/wave392/SUMMARY.md` | 6060 | `daba6b5da9c6c1e11c67257e28ab8b9bdc9bc9763357e9a6a15d23deb36d610f` |
| `scratch/wave393/SUMMARY.md` | 3467 | `572a43fa706b255f8531f0636dfba450c7cfa5d49a9223619334866e10656a25` |
| `scratch/wave393/track3-preview-rehearsal/REPORT.md` | 11303 | `c66cb08e91fe93a2bd9be905235f002f0f37a09e547381c903edb83a35a5f108` |
| `scratch/wave394/SUMMARY.md` | 3239 | `c5ad40009126f895877cc8d3baa5badc76efff25e5a7eff1f2187083f8d85229` |
| `scratch/wave394/track2-player-t6/REPORT.md` | 9460 | `d1fcf4ccae8c57211f0e58788a4920a7506f72bb5f41941fb80e3e46d3fccfe4` |
| `scratch/wave394/track3-landing-order/REPORT.md` | 26194 | `acf02b1c83f9b5eabd6035955fc88300abee5c391022875933540faddc2e3363` |
| `scratch/wave395/SUMMARY.md` | 2377 | `776dd5f242752c7c4345c95ea4dd49c39474116cab2f13c0b7182c6bd352c0c3` |
| `scratch/wave395/track2-player-t7/REPORT.md` | 9238 | `e4bc52d87b2960cc6d55bd5ef04e84483f3515bc1ecaf914c8c2c66d9b480558` |
| `scratch/wave395/track2-player-t7/patches/FIX-P104-P108-rotate-dedupe-row-scope.patch` | 2103 | `248638fcc803b2b6fa0ebe8de77312d3cb38e291ca404eed182be8767cd8e712` |
| `scratch/wave396/SUMMARY.md` | 2787 | `983b5a4fbab04de6c2bda329541255f27ec5f25d455ccdd8a4050598c2e3d786` |
| `scratch/wave396/track1-player-t8/REPORT.md` | 9758 | `a8f5965d6d59b2e94b2fa93430d5fa9a305a8321765066241bef0929bcbeb44f` |
| `scratch/wave397/SUMMARY.md` | 3090 | `d1cf689ac231315e142e274f1d5635a0f551e6b98f04c1f708a4de4e8b52fa13` |
| `scratch/wave397/track-player-t9/REPORT.md` | 11538 | `e07f2b7212c8526a0f91b9a7084271803328f1ed3f81450c4a7cd6a8bf685c0e` |
| `scratch/wave398/SUMMARY.md` | 4349 | `b48e9b86662aa0d7e852fefe8660a8d40fbef96902dd1cdc67c1aa22e7d733ca` |
| `scratch/wave398/track-player-layout/REPORT.md` | 5994 | `966fc44e2e3b95297bada1e6a2dd2254bba5d25f91ef2a1f8e6378b4bc83e2e0` |
| `scratch/wave398/track-player-layout/patches/FIX-layout-overflow-flowrow-scrollviewer-final.patch` | 7643 | `b96f9f813123c4286c379e5df5c3688eb58a3023c8b1d2d7f83605ec9efa2782` |
| `scratch/wave399/SUMMARY.md` | 2126 | `91a3af54cd81a1d6499bf28a00086874a06aba18b4e964edba5473cd79840b74` |
| `scratch/wave400/SUMMARY.md` | 2729 | `fc8797f3b41c48ae88ae6cea0eb3d2bc818ad9196f9a8133802a55f2ad01b149` |
| `scratch/wave401/SUMMARY.md` | 2848 | `3ad4423fe8e5b05509b7dc029700229389464df1d09bdbbf417e1a4c8d91e167` |
| `scratch/wave401/track-remeasure-prep/REPORT.md` | 17635 | `d0e6c1ab9fdbb65e5c196d47ebdce788730e55dad574fa6d13f7a0ead942c172` |
| `scratch/wave401/track-tool-queue/REPORT.md` | 12203 | `9eaa8c2dc1cd9d83e7d5b57a445f4e18b169af892fe1fb9bc3e09ae152407529` |
| `scratch/wave402/SUMMARY.md` | 2230 | `bd0af1c43fbb0cbc2bb97a7447a82cf0442d2cf290d22fba435a2b4354e02439` |
| `scratch/wave402/track-player-rehearsal/REPORT.md` | 10000 | `aaf8cdf03830ecc506c0d48e2dfb7a9f1f16a162bd3cc671af2d6ee1cdd8c183` |
| `scratch/wave402/track-player-rehearsal/work/apply.json` | 21302 | `a793b405272a36872cbe71798ab4a05f6073049459f7f170dc73d0341617ab0c` |
| `scratch/wave403/SUMMARY.md` | 2903 | `fe3a7c24d6d2305362c59b320d84c3a80e2d28306425137c40a0d6a845302fd6` |
| `scratch/wave404/SUMMARY.md` | 2730 | `74efb86b5c8373a7d90c0cd4756d51e4279e5ef09599617aa435df3cf61dfc82` |
| `scratch/wave405/SUMMARY.md` | 3202 | `48f7f2eb2fbf2ffde7c88bbd8ddd0dc02312731b8bfcbe8a5dfdb5936b5ad889` |
| `scratch/wave406/SUMMARY.md` | 3534 | `2a3e6b746e07b97fe574f9cc7355701ae5bd2356b67a44cf24d1da9c81b719ff` |
| `scratch/wave406/handoff-inventory-player.md` | 26018 | `886a9e6eb8a56b83d94ca03be573fb35310022b759a9e9b34d4d5c9d9a1f63a5` |
| `scratch/wave406/handoff-inventory-research.md` | 69565 | `a7f92e49be289a71c8a93c6c8e6beaf74a479f315105448ecad66604db17e395` |
| `scratch/wave406/handoff-inventory-tools.md` | 16032 | `af3c76b887f08aeb5bbebeaa44705e459297bdb993dc7e3671a1b32c628b85ed` |
| `scratch/wave406/plan-crosscheck-1.md` | 9274 | `78b7ceaba87d6d27efc249b0372217c70f3572c5927bb139d1af66c0ee96a5c3` |
| `scratch/wave406/plan-crosscheck-2.md` | 7727 | `6f045c6e60921dc4ca33f87bbbb542ee04825d904deb3a1905b65980325a4103` |
| `scratch/wave406/track-benchmark/REPORT.md` | 8688 | `6696988c6ae630e60bc55f2b5a37d306929047a08bc9afc6d3c7178d2985205a` |

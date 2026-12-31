# Wave216 Track2 — PREREGISTRATION (written before any measurement)

## H11: Arithmetic-payload tail truncation (encoder-only, current syntax)

FORMAT.md (freeze F ed230ad): methods 1 and 3 use a binary range coder;
"the decoder reads payload bits in order and reads zero bits past the
end of the payload". Encoder finishing emits pending+1 flush bits then
zero-pads to a byte boundary, and the payload is stored as `ue(len)`
followed by `len` bytes in the leaf bitstream.

- **Tier A (spec-provable, exactly measurable on existing .fls):**
  strip trailing zero bytes from each method-1/3 payload (and C4-excess
  vm=1 payload). Decoder sees identical bit sequence (zeros past end),
  so decode is bit-identical by spec. `ue(len)` is recomputed at the
  shorter length (charged). Exact file saving computed per frame:
  frames are byte-aligned records, so saving =
  ceil(payload_bits/8) - ceil((payload_bits - saved_bits)/8) summed
  over frames, where saved_bits = 8*stripped_bytes + ue_old - ue_new
  summed over leaves in the frame. No new side-info, no format change,
  per-leaf independence and seek preserved.
- **Tier B (NOT measured here; bound only):** truncate up to 4 tail
  bytes even when nonzero, admitted per leaf only if encoder-side
  re-decode of the truncated payload reproduces the exact residual
  sequence. Crude upper bound charged here: min(4, len) bytes +
  ue-delta bits per arithmetic payload. Tier B needs an encoder trial
  (post-freeze); this track only bounds it.

Distinctness: not H1 (no side-info recoding), not H5 / wave179-idea1
(no entropy-state carry, ue(len)+flush kept, leaves stay independent),
not H9/H10, not container audit (wave179, killed), not warm-up
(wave179-idea3). Keyword check of docs/*.md for trailing-zero/strip:
no prior test found.

## Population (existing artifacts only, no encodes/builds)
Sets from wave213/track2 per_file.json (all parse-exact there):
kimiko7 (cumulative e8, 36,184,718 B), mu_base_e8_4 + b12_e8_3
(e8full7 proxy, 11,430,362 B), val64 (e5, 8,843,030 B, secondary).
Parser: wave212/track1 fls_sideinfo_audit.py imported read-only,
subclassed to capture payload bytes; assertion sum(classes)==8*size
retained per file.

## Gates (frozen before measuring)
Denominator = set bytes. Kill 0.02%, advance 0.05% (house convention;
held-out scale 18,083 B / 45,206 B of 90,411,667).
- **Advance** (to encoder implementation trial) if Tier A exact saving
  >= 0.05% on kimiko7+e8full7 combined.
- **Kill H11 entirely** if Tier B upper bound < 0.02% on
  kimiko7+e8full7 combined (even perfect truncation cannot pay).
- **Undecided / queue Tier B trial** otherwise (Tier A below advance
  but Tier B bound above kill): report Tier A exact as a free
  encoder-only micro-win candidate only if > 0, claim no more.
- val64 reported as slice only; it cannot advance or kill alone.

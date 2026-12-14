# Conformance vectors (format 0.1)

Small `.flsound` files for independent decoder implementations.
`manifest.json` lists each file, its SHA-256, and for valid files the
SHA-256 of the canonical PCM (interleaved, little-endian, signed,
exactly bits/8 bytes per sample) a conforming decoder must produce.
Invalid files must be rejected (throw/error), never decoded to wrong
samples.

Format 0.1 is pre-release and may still change; these vectors pin the
current bitstream so accidental format drift is caught. Regenerate
only on a deliberate format change, and record the change in
docs/FORMAT.md.

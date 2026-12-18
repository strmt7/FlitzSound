#!/usr/bin/env python3
"""B3 deeper variant: Griffin-Lim phase recovery for stem-atom NMF.

The main probe (tools/stem_atom_nmf_probe.py) shows causal IF phase
extrapolation + sparse magnitude admits ~0% while oracle phase admits
~1%.  Griffin-Lim alternates STFT-consistency projection with
magnitude replacement: the decoder has the transmitted activations
(hence M) for a whole block, so it can run the same iterations with
no phase side information.  Whole-crop GL here is an upper bound for
block GL (block boundaries/anchors would only hurt); float iteration
is also not the integer-deterministic decoder a format would need --
both caveats favour GL, which is the point of a ceiling test.

Reuses dictionaries cached by stem_atom_nmf_probe.py --dict-out.
Usage: stem_atom_gl_probe.py --dict-prefix DIR/dict [--ks 256,64]
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import stem_atom_nmf_probe as b3


def griffin_lim(M, phi_init, length, iters_list):
    """Yield (iters, xhat) after each requested iteration count."""
    spec = M * np.exp(1j * phi_init)
    done = 0
    for target in sorted(iters_list):
        while done < target:
            x = b3.istft(spec, length)
            X = b3.stft(x)
            spec = M * np.exp(1j * np.angle(X[:, :M.shape[1]]))
            done += 1
        yield target, np.rint(b3.istft(spec, length))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--corpus", default=os.path.expanduser(
        "~/workspace/flitzsound-work/corpus"))
    ap.add_argument("--dict-prefix", required=True)
    ap.add_argument("--ks", default="256,64")
    args = ap.parse_args()
    ks = [int(v) for v in args.ks.split(",")]
    # (slice,K,config) -> [base, lane, act, admitted, blocks, cov]
    agg = {}

    def add(key, base, lane, act):
        r = agg.setdefault(key, np.zeros(6))
        r[0] += base.sum(); r[1] += lane.sum(); r[2] += act.sum()
        r[3] += (np.minimum(base, lane + act) + 1).sum()
        r[4] += len(base); r[5] += float(np.sum(lane + act < base))

    for sname, rels in b3.SLICES.items():
        for K in ks:
            Wq = np.load(f"{args.dict_prefix}-{sname}-K{K}.npz")["Wq"]
            for rel in rels:
                x = b3.read_mid(os.path.join(args.corpus, rel), 5.0, 5.0)
                spec = b3.stft(x)
                mag = np.abs(spec).astype(np.float32)
                phi = np.angle(spec).astype(np.float32)
                interior = (b3.EDGE, len(x) - b3.EDGE)
                base = b3.block_bits(b3.lpc_residual(x), interior)
                nb = len(base)
                centers = np.arange(mag.shape[1]) * b3.HOP - b3.NFFT // 2
                blk = (centers - interior[0]) // b3.BLOCK

                def act_per_block(charge):
                    out = np.zeros(nb)
                    m = (blk >= 0) & (blk < nb)
                    np.add.at(out, blk[m], charge[m])
                    return out

                phi_if = b3.phase_variant(phi, "iflag4")
                sparse = b3.sparse_code(Wq, mag, 4)
                for s in (4,):
                    M, charge = sparse[s][0], sparse[s][1]
                    act = act_per_block(charge)
                    for iters, xhat in griffin_lim(
                            M, phi_if, len(x), (1, 5, 15, 30)):
                        resid = np.rint(x - xhat).astype(np.int64)
                        lane = b3.block_bits(
                            b3.lpc_residual(resid.astype(np.float64)),
                            interior)
                        add((sname, K, f"s{s}/gl{iters}"), base, lane, act)
                # exact-magnitude GL ceiling (no activation charge;
                # K-independent, run once)
                if K != ks[0]:
                    print(f"{sname} K={K} {os.path.basename(rel)} done",
                          flush=True)
                    continue
                act0 = np.zeros(nb)
                for iters, xhat in griffin_lim(
                        mag.astype(np.float64), phi_if, len(x), (15, 30)):
                    resid = np.rint(x - xhat).astype(np.int64)
                    lane = b3.block_bits(
                        b3.lpc_residual(resid.astype(np.float64)), interior)
                    add((sname, K, f"exactmag/gl{iters}"), base, lane, act0)
                print(f"{sname} K={K} {os.path.basename(rel)} done",
                      flush=True)
    print("\nGL admitted % / forced % / coverage (LPC16+Rice, act charged)")
    for K in ks:
        for cfg in [f"s{s}/gl{i}" for s in (4,) for i in (1, 5, 15, 30)] \
                + [f"exactmag/gl{i}" for i in (15, 30)]:
            cells, tot = [], np.zeros(6)
            if cfg.startswith("exactmag") and K != ks[0]:
                continue
            for sname in b3.SLICES:
                r = agg[(sname, K, cfg)]
                tot += r
                cells.append(f"{sname} {100*(r[3]/r[0]-1):+.3f}% "
                             f"f{100*((r[1]+r[2])/r[0]-1):+.2f}% "
                             f"c{100*r[5]/r[4]:.0f}%")
            print(f"K={K} {cfg:16s} " + "  ".join(cells)
                  + f"  TOTAL {100*(tot[3]/tot[0]-1):+.3f}% "
                    f"f{100*((tot[1]+tot[2])/tot[0]-1):+.2f}% "
                    f"c{100*tot[5]/tot[4]:.0f}%")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

#!/usr/bin/env python3
"""Tiny neural predictor probe: replace LPC primary prediction.

Trains a small MLP (31 past samples -> hidden GELU -> correction to
persistence prediction) on performer-disjoint train tracks, then
compares integer residual coding cost on held-out test tracks
against the real codec's residuals from --dump-residuals
(primary = OLS LPC output, coded = after NLMS/sign-sign cascade).

Metric: optimal-Rice bits/residual (exact mean over k in 0..30 of
zigzag unary+remainder length), a screening proxy for the bitplane
coder. Also reports Laplace cross-entropy bits and an int8
fake-quantized-weights variant (per-tensor symmetric).

NumPy only. Usage:
  neural_predictor_probe.py --train a.wav b.wav ... \
      --test name=test.wav:dump.jsonl ... [--hidden 16] [--steps 3000]
"""
import argparse, json, math, sys, wave
import numpy as np

TAPS = 31


def load(path):
    """Return (rate, float64 samples in native LSB units, full scale)."""
    with wave.open(path, "rb") as w:
        rate, ch, width, n = (w.getframerate(), w.getnchannels(),
                              w.getsampwidth(), w.getnframes())
        raw = w.readframes(n)
    if width == 2:
        data = np.frombuffer(raw, dtype="<i2").astype(np.float64)
    elif width == 3:
        b = np.frombuffer(raw, dtype=np.uint8).reshape(-1, 3)
        data = (b[:, 0].astype(np.int32) | (b[:, 1].astype(np.int32) << 8)
                | (b[:, 2].astype(np.int32) << 16))
        data = np.where(data >= 1 << 23, data - (1 << 24), data)
        data = data.astype(np.float64)
    elif width == 4:
        data = np.frombuffer(raw, dtype="<i4").astype(np.float64)
    else:
        raise ValueError(f"{path}: sample width {width}")
    return rate, data.reshape(-1, ch), float(1 << (8 * width - 1))


def rice_bits(residuals):
    r = np.round(residuals).astype(np.int64)
    z = np.where(r >= 0, 2 * r, -2 * r - 1)
    return min((float(((z >> k) + 1 + k).mean()), k) for k in range(31))


def laplace_bits(residuals):
    b = float(np.abs(residuals).mean())
    return 0.0 if b == 0 else math.log2(2 * b) + math.log2(math.e)


def gelu(x):
    return 0.5 * x * (1.0 + np.tanh(
        0.7978845608028654 * (x + 0.044715 * x ** 3)))


def gelu_grad(x):
    # Derivative of the tanh GELU approximation above.
    c = 0.7978845608028654
    u = c * (x + 0.044715 * x ** 3)
    t = np.tanh(u)
    return 0.5 * (1.0 + t) + 0.5 * x * (1.0 - t * t) * c * (
        1.0 + 3.0 * 0.044715 * x * x)


class MLP:
    def __init__(self, hidden, rng):
        self.W1 = rng.normal(0, math.sqrt(2.0 / TAPS),
                             (TAPS, hidden)).astype(np.float64)
        self.b1 = np.zeros(hidden)
        self.W2 = np.zeros((hidden, 1))
        self.b2 = np.zeros(1)

    def params(self):
        return [self.W1, self.b1, self.W2, self.b2]

    def macs_per_sample(self):
        return TAPS * self.W1.shape[1] + self.W1.shape[1]

    skip = True

    def predict_windows(self, X):
        """X (N,TAPS) normalized past values -> prediction of next."""
        base = X[:, -1] if self.skip else 0.0
        return base + (gelu(X @ self.W1 + self.b1) @ self.W2
                       + self.b2)[:, 0]

    def fake_quant_int8(self):
        q = MLP.__new__(MLP)
        q.skip = self.skip
        for name in ("W1", "b1", "W2", "b2"):
            p = getattr(self, name)
            s = np.abs(p).max() / 127.0
            setattr(q, name, np.round(p / s).clip(-127, 127) * s
                    if s > 0 else p.copy())
        return q


def sample_batch(pool, rng, batch):
    # pool: all train channels concatenated with TAPS zeros between
    # them (boundary windows are negligible and harmless).
    starts = rng.integers(0, len(pool) - TAPS, batch)
    idx = starts[:, None] + np.arange(TAPS + 1)[None, :]
    w = pool[idx]
    return w[:, :TAPS], w[:, TAPS]


def train(model, tracks, steps, batch, rng):
    params = model.params()
    m = [np.zeros_like(p) for p in params]
    v = [np.zeros_like(p) for p in params]
    for step in range(1, steps + 1):
        X, y = sample_batch(tracks, rng, batch)
        h_pre = X @ model.W1 + model.b1
        h = gelu(h_pre)
        pred = (X[:, -1] if model.skip else 0.0) + \
            (h @ model.W2 + model.b2)[:, 0]
        err = pred - y
        # MSE: gradient proportional to error learns the linear part
        # far faster than sign-only smooth-L1 at these scales.
        d = 2.0 * err / batch
        gW2 = h.T @ d[:, None]
        gb2 = np.array([d.sum()])
        dh = d[:, None] @ model.W2.T
        dh_pre = dh * gelu_grad(h_pre)
        gW1 = X.T @ dh_pre
        gb1 = dh_pre.sum(axis=0)
        grads = [gW1, gb1, gW2, gb2]
        lr = 2e-3 * 0.5 * (1 + math.cos(math.pi * step / steps)) + 1e-4
        for i, (p, g) in enumerate(zip(params, grads)):
            g = g + 1e-4 * p
            m[i] = 0.9 * m[i] + 0.1 * g
            v[i] = 0.999 * v[i] + 0.001 * g * g
            mh = m[i] / (1 - 0.9 ** step)
            vh = v[i] / (1 - 0.999 ** step)
            p -= lr * mh / (np.sqrt(vh) + 1e-8)
        if step % 500 == 0:
            print(f"step {step} mean|err| {np.abs(err).mean():.6f}",
                  file=sys.stderr)


def ols_residual_blocks(data, order=32, block=16384):
    """Per-channel OLS LPC residuals, list of (residuals, rms) blocks.

    Encoder-side coefficients per block (like the codec); warm-up
    samples of each block are dropped from the residual stream.
    """
    out = []
    for ch in range(data.shape[1]):
        x = data[:, ch]
        for s in range(0, len(x) - block + 1, block):
            seg = x[s:s + block]
            win = np.lib.stride_tricks.sliding_window_view(seg, order)
            X, y = win[:-1], seg[order:]
            gram = X.T @ X
            gram.flat[::order + 1] += 1e-9 * np.trace(gram) / order + 1e-9
            coef = np.linalg.solve(gram, X.T @ y)
            res = y - X @ coef
            out.append((res, float(np.sqrt((res ** 2).mean())) + 1e-9))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--train", nargs="+", required=True)
    ap.add_argument("--test", nargs="+", required=True,
                    help="name=wav:dump.jsonl")
    ap.add_argument("--hidden", type=int, default=16)
    ap.add_argument("--steps", type=int, default=3000)
    ap.add_argument("--batch", type=int, default=4096)
    ap.add_argument("--seed", type=int, default=42)
    ap.add_argument("--mode", choices=("replace", "augment"),
                    default="replace",
                    help="replace: predict samples; augment: predict "
                         "OLS primary residuals from past residuals")
    args = ap.parse_args()

    rng = np.random.default_rng(args.seed)
    train_tracks = []
    for p in args.train:
        _, data, scale = load(p)
        train_tracks.append((data / scale).astype(np.float64))
        print(f"train {p}: {data.shape}", file=sys.stderr)

    if args.mode == "augment":
        pool = np.concatenate(
            [np.concatenate([res / rms, np.zeros(TAPS)])
             for p in args.train
             for res, rms in ols_residual_blocks(load(p)[1])])
    else:
        pool = np.concatenate(
            [np.concatenate([t[:, ch], np.zeros(TAPS)])
             for t in train_tracks for ch in range(t.shape[1])])
    model = MLP(args.hidden, rng)
    model.skip = args.mode == "replace"
    train(model, pool, args.steps, args.batch, rng)
    nparams = sum(p.size for p in model.params())
    print(f"model hidden={args.hidden} params={nparams} "
          f"MACs/sample={model.macs_per_sample()}")

    for spec in args.test:
        name, rest = spec.split("=", 1)
        wav, dump = rest.rsplit(":", 1)
        _, data, scale = load(wav)
        out = {}
        for label, m in (("float", model),
                         ("int8fq", model.fake_quant_int8())):
            res = []
            if args.mode == "augment":
                for residuals, rms in ols_residual_blocks(data):
                    xn = residuals / rms
                    win = np.lib.stride_tricks.sliding_window_view(
                        xn, TAPS)[:-1]
                    pred = np.concatenate([
                        m.predict_windows(win[s:s + 65536])
                        for s in range(0, len(win), 65536)])
                    target = residuals[TAPS:TAPS + len(pred)]
                    res.append(np.round(target - pred * rms))
                r = np.concatenate(res)
                out[label] = (rice_bits(r), laplace_bits(r), len(r))
                continue
            for ch in range(data.shape[1]):
                x = data[:, ch] / scale
                # Window starting at s covers s..s+TAPS-1, predicts
                # s+TAPS; last usable start is len(x)-TAPS-1.
                win = np.lib.stride_tricks.sliding_window_view(
                    x, TAPS)[:-1]
                pred = np.concatenate([
                    m.predict_windows(win[s:s + 65536])
                    for s in range(0, len(win), 65536)])
                target = data[TAPS:TAPS + len(pred), ch]
                res.append(np.round(target - pred * scale))
            r = np.concatenate(res)
            out[label] = (rice_bits(r), laplace_bits(r), len(r))
        prim, coded = [], []
        with open(dump) as f:
            for line in f:
                rec = json.loads(line)
                if "primary_residuals" in rec:
                    prim.extend(rec["primary_residuals"])
                    coded.extend(rec["coded_residuals"])
        prim = np.array(prim, dtype=np.float64)
        coded = np.array(coded, dtype=np.float64)
        print(f"{name}: neural float Rice {out['float'][0][0]:.4f} "
              f"(k={out['float'][0][1]}) Laplace {out['float'][1]:.4f} | "
              f"int8fq Rice {out['int8fq'][0][0]:.4f} | codec primary "
              f"Rice {rice_bits(prim)[0]:.4f} Laplace "
              f"{laplace_bits(prim):.4f} | codec coded Rice "
              f"{rice_bits(coded)[0]:.4f} Laplace {laplace_bits(coded):.4f} "
              f"| n_neural={out['float'][2]} n_codec={len(coded)}")


if __name__ == "__main__":
    main()

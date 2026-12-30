#!/usr/bin/env python3
"""FlitzSound form-2 wrapper/validator (single file, stdlib only).

Wave191 V0-V5 assembly, landed wave193 per the wave-192
re-registration amendment (docs/INHERIT_FORM2_PROTOCOL.md,
"Wave-191 re-registration"). Greg decided 2026-12-26: Form-2 A
fix + re-register. Constants below are the amendment's filled
values EXCEPT pinned_commit: a commit cannot contain its own
SHA, so pinned_commit stays None (fail-closed exit 4) in the
freeze commit F (final wrapper/probe/analyzer/amendment/checklist
bytes); the pin-fill commit then records F here, changing only
that one line. Execution HEAD must be F or a descendant of F
whose diff from F touches only that pin line (normalised-equal,
see _pin_normalized) and this sequence's stage artefacts --
enforced fail-closed in head_fn; any other post-freeze change
requires a new freeze + pin-fill. Execution is NOT authorised
before pin-fill, a valid precalib stage, and the F4
MemAvailable floors below (compile >= 1.25 GiB;
precalib/calib probe >= 256 MiB). Replay closure: replay_unverified
==0 + validator/probe replay_mismatch count equality +
disclosure; NOT replay_mismatch==0. Performer-escape disposition
(amendment blocker 4): field-sensitive equivalence -- base set
and split raw-exact, performer JSON-semantic with exact identity
partition (see check_splits_equivalence); population identity
unchanged. Checkpointing is prohibited in every stage: argv/env
are exact whitelists and any checkpoint token aborts.
Wave296 F2 amendment (docs/INHERIT_FORM2_PROTOCOL.md,
"Wave-296 new freeze"): the leaf schema is pinned to the
frozen dumps' exact 25-field writer schema (pre-99ab50e,
no entropy_mode); a 26-field leaf aborts. Absent
entropy_mode is unknown, never defaulted: the probe does
not load it and re-derives entropy bits by fresh trials.
The nlms sub-object is pinned to its two exact frozen
shapes (10 fields, or 9 without signsign_mode when
sign-sign is disabled/order/step 0); absent signsign_mode
is provably 0 and is likewise never inserted.
Wave384 F3 amendment (docs/INHERIT_FORM2_PROTOCOL.md,
"Wave-384 new freeze F3"): MemAvailable floors amended to
measured-RSS-justified values only -- compile 2 GiB ->
1.25 GiB, precalib/calib probe 2 GiB -> 1 GiB; validator
and calib analyzer stay 1 GiB; gate/topk8 probe and
analyzer stay max(1 GiB, 4x calib peak RSS). Hypothesis,
gate/kill arithmetic, population, accounting, disclosures
and attempt accounting are unchanged; no gate reading
exists. Decision provenance: Greg delegated all decisions
to Muse 2026-12-30; floors justified by precalib a1
(bf0b415) measured peak RSS -- compile 817452 KiB
(proc_poll:10), probe 33196 KiB, analyzer 27204 KiB.
Wave389 F4 amendment (docs/INHERIT_FORM2_PROTOCOL.md,
"Wave-389 new freeze F4"): probe and calib analyzer
floors 1 GiB -> 256 MiB; gate/topk8 probe and analyzer
max(1 GiB, 4x calib peak RSS) -> max(256 MiB, 4x calib
peak RSS); compile 1.25 GiB, validator-start 1 GiB and
the watcher criterion unchanged. Reason: wave388
calib3 aborted rc4 pre-invocation after the ~39 min
in-process validator, MemAvailable 486772736 B < 1 GiB
at the probe check, no attempt consumed; the validator
did leaf-validate the held-out dumps in that aborted
run (disclosed, carried into verdict disclosures).
Hypothesis, gate/kill arithmetic, population, accounting,
disclosures and attempt accounting unchanged; no gate
reading exists. Muse decision under Greg's 2026-12-30
delegation, not Greg ratification. No further lowering
without new measured evidence.
Usage: inherit_form2_wrapper.py <calib3|gate-topk3|gate-topk8>
       <abs-splits> <abs-dumpdir>   (exit 0|3|4, 2 usage)
       inherit_form2_wrapper.py precalib <abs-splits>
       <abs-validation-dumpdir> <abs-staging-manifest.json>
       inherit_form2_wrapper.py --dry-run
Internal: --measure (spec JSON on stdin, one JSON line out).
"""
# Untracked-shadowing guard (wave198): this file's directory is
# sys.path[0] when run as a script, so an untracked tools/<name>.py
# (or package) would shadow the stdlib module of the same name
# before any clean-tree check could run, and wrapper_sha256 would
# still record this file alone. Refuse before importing anything:
# builtins only (every import below is itself shadowable). The
# head_fn clean-tree check separately rejects any other untracked
# file under tools/ before the analyzer/synthetic-test children run.
for _shadow_name in ("hashlib", "json", "os", "re", "resource",
                     "signal", "stat", "subprocess", "tempfile",
                     "time", "collections", "datetime", "copy"):
    _shadow_dir = (__file__.rsplit("/", 1)[0]
                   if "/" in __file__ else ".")
    for _shadow_rel in (_shadow_name + ".py",
                        _shadow_name + "/__init__.py",
                        _shadow_name + ".so"):
        try:
            with open(_shadow_dir + "/" + _shadow_rel, "rb"):
                pass
        except OSError:
            continue
        raise SystemExit(
            "refusing to run: untracked stdlib shadow "
            + _shadow_dir + "/" + _shadow_rel
            + " beside wrapper (remove it; clean tree required)")
del _shadow_name, _shadow_dir, _shadow_rel
import hashlib, json, os, re, resource, signal, stat, subprocess
import sys, tempfile, time
from collections import Counter
from datetime import datetime, timezone

CONSTANTS = {
    # Pin-fill owed: freeze commit F, recorded by the pin-fill
    # commit changing only this line (see header). None aborts
    # exit 4; never guess it. Keep exactly this one-line form:
    # _pin_normalized binds it.
    "pinned_commit": "3c5ddeef52433ed2810962282d1321cb58a2b473",
    "splits_label": "wave5-ai-data/splits387.json",
    "splits_sha256":
        "9805da6ce4eeeebd57ab5c8459eca4e1313e80be9ddc333dc61694d0b125d443",
    "dumpdir_label": "wave191-registration/staged-dumps",
    "dump_set_sha256":
        "2c01a7ba402658617e1c6a7ea1d172ead837ac220f726e0a3ea5ef61f45cc688",
    "dump_count": 105, "total_dump_bytes": 194617772,
    "calib3": [("01_beethoven_eroica3_scherzo.jsonl", 2650679),
               ("06_schubert_sonata_d784_andante.jsonl", 1400192),
               ("07_bach_goldberg_var4_ishizaka.jsonl", 5352671)],
    "dump_effort": 5,            # uniform header effort, all 105
    "compile_rss_method": "proc_poll:10",  # amendment Execution pins
    "residual_bound": "disclosed exposure, no bound claimed: the "
        "validator does not bound residual magnitude; bundled/Rice "
        "INT64_MIN negation sites are pre-empted only as stated in "
        "the amendment, and any overflow in probe scoring on the "
        "frozen dumps would surface as an invalid attempt "
        "(aggregate/schema mismatch), never as a verdict",
    "accounting_arm": "fix+re-register",
    "precalib": "validation split, --max-tracks 3, topk 3, dumps "
        "staged byte-identically by "
        "tools/inherit_form2_precalib_stage.py; smoke only, never "
        "gate tuning/threshold/population choice",
}


# ===== nlms_replay.py =====
"""Wave189 V1: NLMS/sign-sign/combiner replay transcription (scratch).

Exact Python transcription of apply_nlms_encode (encode direction
only) from core/src/codec.cpp at repo head 0c14fc9:
  apply_nlms_encode :3918, nlms_stage_encode/NlmsCascade :3417-3600,
  signsig_stage :3699, combiner_stage :3800, signsig_apply :3901,
  cascade_prediction_rev :2990, kCascadePastClamp=2^44 /
  kCascadeAccClamp=2^62 :2956-2957, legality tables :4112-4140
  (values re-verified at 0c14fc9; same sets validator_core had).

Purpose: validator replay of usable kind-3 leaves must reproduce
the probe's replay_mismatch count exactly (probe
inherit_extended_probe.cpp:671-672: coded_cur =
apply_nlms_encode(prim, lf.spec); mismatch iff coded_cur != coded;
fresh cascade per leaf; warmup does NOT prime NLMS state).

Equivalence simplifications vs C++ (each argued, each tested):
1. One int64 history, no int32 mirror. C++ reads the mirror only
   when the exact window max fits int32, in which case every window
   value was stored exactly; otherwise it reads int64 history. A
   single exact history therefore yields identical windows.
2. Exact window max_mag everywhere. NLMS already uses the exact
   deque maximum. Sign-sign/combiner use max_seen (an upper bound)
   to pick fast32 vs cascade_prediction_rev and pass it as
   max_mag. Using the exact window max instead is identical:
   - if exact max <= 2^40 the plain dot product equals the clamped
     loop, because past clamp 2^44 cannot bind and
     sum|weights| <= 2^22 (per-tap clamp 2^17 at order<=32, scaled
     (2^17*32)/order above; combiner sub-filters likewise), so
     |acc| and every partial sum <= 2^22 * 2^40 = 2^62 = acc clamp;
   - if exact max > 2^40 both take the clamped loop, transcribed
     below newest-tap-first (j descending) exactly as C++.
   Combiner sub-predictions: C++ passes the full-order max_mag;
   exact sub-window max <= that, same argument per sub-filter.
3. Truncating division via explicit trunc helper. C++ `/` truncates
   toward zero and the adapt delta (v + ((v>>63)&4095)) >> 12 is
   trunc(v/4096); Python // floors and would be wrong for v < 0.
4. Scalar path is the spec; SIMD kernels are documented
   bit-identical in codec.cpp and are not transcribed.

Overflow discipline: Python ints are unbounded, C++ int64 is not.
Every intermediate that C++ holds in int64 is range-checked here;
a value outside int64 raises Abort (corruption/provenance failure,
disclosed) instead of returning a Python-only answer. Bounds that
hold by construction (factor_q12, energy, clamped acc) are checked
anyway so a transcription error fails loudly, not silently.

DECISION-POINTS (not settled here, see NOTES.md):
- Sign-sign exact step sets are stricter than validate_spec
  (1..256); aborting on e.g. classic step 3 is [PROPOSED].
- VALUE_BOUND envelope for dump values is [PROPOSED]; this module
  only enforces the int64 envelope C++ itself imposes.
- replay_mismatch > 0 is reported, not a kill (wave188 s2.2);
  requiring == 0 would be a Greg-level redefinition.
"""
from collections import deque

I64_LO, I64_HI = -(1 << 63), (1 << 63) - 1
PAST_CLAMP = 1 << 44   # kCascadePastClamp, codec.cpp:2956
ACC_CLAMP = 1 << 62    # kCascadeAccClamp, codec.cpp:2957

K_NLMS_ORDERS = (8, 16, 32, 64, 128, 256)
K_NLMS_ALL_MUS = (256, 384, 512, 768, 1024, 1536, 2048, 3072, 4096,
                  5120, 6144, 7168, 8192, 10240, 12288, 14336, 16384)
K_SIGNSIG_STEPS = (2, 4, 8, 16, 32, 64, 128, 256)
K_LONG_DENSE = (1, 2, 4, 8)
K_LONG_COMBINER = (2, 4, 8)


class Abort(Exception):
    pass


def _i64(v, what):
    if not (I64_LO <= v <= I64_HI):
        raise Abort(f"{what}: outside int64 (C++ would overflow)")
    return v


def _clamp(v, lo, hi):
    return lo if v < lo else hi if v > hi else v


def trunc_div(a, b):
    """C++ truncating division; b > 0 at every call site here."""
    if b <= 0:
        raise Abort("trunc_div: non-positive divisor")
    q = abs(a) // b
    return q if a >= 0 else -q


def _sign(v):
    return (v > 0) - (v < 0)


def weight_clamp(order):
    # codec.cpp adapt/signsig: order>32 ? (1<<17)*32/order : 1<<17
    return (1 << 17) * 32 // order if order > 32 else 1 << 17


def cascade_prediction_rev(weights_rev, past_oldest, max_mag):
    """codec.cpp:2990. weights_rev[j] pairs past_oldest[j]."""
    order = len(weights_rev)
    if max_mag <= (1 << 40):
        acc = 0
        for j in range(order):
            acc += weights_rev[j] * past_oldest[j]
        _i64(acc, "cascade acc (plain)")
        return (acc + (1 << 13)) >> 14  # arithmetic/floor shift
    acc = 0
    for j in range(order - 1, -1, -1):  # newest tap first, as C++
        clamped = _clamp(past_oldest[j], -PAST_CLAMP, PAST_CLAMP)
        acc = _clamp(_i64(acc + weights_rev[j] * clamped,
                          "cascade acc+term (clamped)"),
                     -ACC_CLAMP, ACC_CLAMP)
    return (acc + (1 << 13)) >> 14


class _Window:
    """Last `order` stage-input residuals, oldest first, zero-padded
    before segment start (fresh cascade per leaf, probe parity)."""

    def __init__(self, order):
        self.order = order
        self.buf = deque([0] * order, maxlen=order)

    def past(self):
        return list(self.buf)

    def max_mag(self):
        # cascade_max_mag / window_max_mag: max(1, max |past|)
        m = 1
        for v in self.buf:
            a = -v if v < 0 else v
            if a > m:
                m = a
        return m

    def push(self, residual):
        self.buf.append(residual)


class NlmsStage:
    """NlmsCascade encode direction (step_encode)."""

    def __init__(self, order, mu_q14):
        if order not in K_NLMS_ORDERS:
            raise Abort(f"NLMS order {order!r} illegal")
        if mu_q14 not in K_NLMS_ALL_MUS:
            raise Abort(f"NLMS mu_q14 {mu_q14!r} illegal")
        self.order, self.mu_q14 = order, mu_q14
        self.weights = [0] * order  # reversed taps, as C++
        self.window = _Window(order)

    def step_encode(self, residual):
        _i64(residual, "nlms input residual")
        past = self.window.past()
        max_mag = self.window.max_mag()
        # prepare(): smallest shift with (max_mag >> shift) <= 4096
        x_shift = 0 if max_mag <= 4096 else min(
            40, (max_mag - 1).bit_length() - 12)
        prediction = cascade_prediction_rev(self.weights, past, max_mag)
        xs = [p >> x_shift for p in past]  # floor, as C++ arithmetic >>
        energy = 4096 + sum(x * x for x in xs)
        _i64(energy, "nlms energy")
        error = _i64(residual - prediction, "nlms error")
        # adapt() BEFORE pushing current residual into history
        e_scaled = _clamp(error >> x_shift, -65536, 65536)
        factor_q12 = trunc_div(
            _i64(self.mu_q14 * e_scaled * 4096, "nlms factor numerator"),
            energy)
        wc = weight_clamp(self.order)
        for i in range(self.order):
            v = _i64(factor_q12 * xs[i], "nlms adapt v")
            delta = trunc_div(v, 4096)
            self.weights[i] = _clamp(self.weights[i] + delta, -wc, wc)
        self.window.push(residual)
        return error


def nlms_stage_encode(residuals, order, mu_q14):
    stage = NlmsStage(order, mu_q14)
    return [stage.step_encode(r) for r in residuals]


class SignsigStage:
    """signsig_stage encode direction (dense, mode 0)."""

    def __init__(self, order, step):
        classic, long_ = order in K_NLMS_ORDERS, order in (512, 1024)
        if not (classic or long_):
            raise Abort(f"signsign order {order!r} illegal")
        legal = K_SIGNSIG_STEPS if classic else K_LONG_DENSE
        if step not in legal:  # [PROPOSED] exact step set
            raise Abort(f"signsign step {step!r} not in legal set")
        self.order, self.step = order, step
        self.weights = [0] * order
        self.window = _Window(order)

    def step_encode(self, v):
        _i64(v, "signsig input")
        past = self.window.past()
        prediction = cascade_prediction_rev(
            self.weights, past, self.window.max_mag())
        error = _i64(v - prediction, "signsig error")
        sign_err = _sign(error)
        if sign_err != 0:
            signed_step = self.step * sign_err
            wc = weight_clamp(self.order)
            for j in range(self.order):
                self.weights[j] = _clamp(
                    self.weights[j] + signed_step * _sign(past[j]),
                    -wc, wc)
        self.window.push(v)  # history = stage input (residual)
        return error


class CombinerStage:
    """combiner_stage encode direction (mode 1, orders 512/1024)."""

    def __init__(self, order, base_step):
        if order not in (512, 1024):
            raise Abort(f"combiner order {order!r} illegal "
                        "(signsig_apply throws)")
        if base_step not in K_LONG_COMBINER:  # [PROPOSED] step set
            raise Abort(f"combiner step {base_step!r} not in legal set")
        self.order, self.base_step = order, base_step
        self.orders = (order // 16, order // 4, order)
        self.steps = (4 * base_step, 2 * base_step, base_step)
        self.weights = [[0] * o for o in self.orders]
        self.cw = [16384 // 3] * 3  # 5461 each, integer division
        self.window = _Window(order)

    def step_encode(self, v):
        _i64(v, "combiner input")
        past = self.window.past()  # oldest first, full order
        preds = []
        for k in range(3):
            sub = past[self.order - self.orders[k]:]
            sub_max = max([1] + [abs(x) for x in sub])
            preds.append(cascade_prediction_rev(
                self.weights[k], sub, sub_max))
        acc = 0
        for k in range(3):
            acc = _clamp(_i64(acc + self.cw[k] * _clamp(
                preds[k], -PAST_CLAMP, PAST_CLAMP), "combiner acc+term"),
                -ACC_CLAMP, ACC_CLAMP)
        prediction = (acc + (1 << 13)) >> 14
        error = _i64(v - prediction, "combiner error")
        sign_err = _sign(error)
        if sign_err != 0:
            for k in range(3):
                self.cw[k] = _clamp(
                    self.cw[k] + 16 * self.base_step * sign_err
                    * _sign(preds[k]), -16384, 16384)
            for k in range(3):
                signed_step = self.steps[k] * sign_err
                wc = (1 << 17) * 32 // self.orders[k]  # orders[k] >= 32
                sub = past[self.order - self.orders[k]:]
                wk = self.weights[k]
                for j in range(self.orders[k]):
                    wk[j] = _clamp(wk[j] + signed_step * _sign(sub[j]),
                                   -wc, wc)
        self.window.push(v)
        return error


def signsig_apply_encode(residuals, nlms):
    if "signsign_mode" not in nlms:
        # Frozen nlms9 shape: validate_leaf admits it only with
        # sign-sign disabled, so replay must never reach here;
        # absent is never defaulted at a consumer either.
        raise Abort("signsign replay on absent signsign_mode")
    mode, order, step = (nlms["signsign_mode"], nlms["signsign_order"],
                         nlms["signsign_step"])
    if mode == 1:
        stage = CombinerStage(order, step)
    elif mode == 0:
        stage = SignsigStage(order, step)
    else:
        raise Abort(f"signsign_mode {mode!r} illegal")
    return [stage.step_encode(r) for r in residuals]


def apply_nlms_encode(residuals, nlms):
    """codec.cpp:3918 with dump nlms dict. NLMS off => identity,
    sign-sign alone is inert (probe parity). Fresh state per call
    (per leaf). Input list is not mutated."""
    if not nlms["enabled"]:
        return list(residuals)
    coded = nlms_stage_encode(residuals, nlms["order"], nlms["mu_q14"])
    if nlms["stage2_enabled"]:
        coded = nlms_stage_encode(coded, nlms["stage2_order"],
                                  nlms["stage2_mu_q14"])
    if nlms["signsign_enabled"]:
        coded = signsig_apply_encode(coded, nlms)
    return coded

# ===== validator_core.py =====
"""Wave190 form-2 validator CORE V0+V1+V2-guards (scratch, synthetic-only).

Wave171 core + wave172 GAP-1/2/3 fail-closed patch (V0, applied
verbatim) + wave189 NLMS/sign-sign/combiner replay transcription
(V1, nlmspy, codec.cpp at 0c14fc9) replacing the
replay_unverified stub. NOT the probe, never reads held-out dumps,
fills no pre-registration blank (population counts are parameters),
decides no Greg decision-point (see NOTES.md). Wave190 V2 adds
population.py (enumeration/hashing/calib-3) plus, here, bool/float
type checks in the charged helpers (V0 minor gap) and an
extent-before-allocation pre-pass in replicate_partition (GAP-9).
replay_unverified is
retained in counts for schema stability and is now
unreachable-by-construction: every usable leaf is replayed, and an
illegal cascade spec aborts instead of counting unverified.
"""
import json, re


class Abort(Exception): pass

def _no_dup(pairs):
    d = {}
    for k, v in pairs:
        if k in d: raise Abort(f"duplicate key {k!r}")
        d[k] = v
    return d
def _reject_const(x): raise Abort(f"non-finite constant {x}")
def strict_loads(text):
    try:
        return json.loads(text, object_pairs_hook=_no_dup,
                          parse_constant=_reject_const)
    except Abort: raise
    except Exception as e: raise Abort(f"strict JSON: {e}")
def is_int(x): return type(x) is int

HEADER_FIELDS = ["type","format","version","sample_rate","channels",
    "bits_per_sample","effort","frame_samples","total_samples"]
# Frozen-dump leaf schema, exact field set AND order: the
# residual_dump_line writer before 99ab50e (2026-12-20) added
# entropy_mode. The hash-pinned staged dumps (held-out and
# precalib validation) carry these 25 fields and no
# entropy_mode; the current writer's 26-field leaf is a
# different schema and aborts here (wave295 F2 amendment).
# Absent entropy_mode means unknown, never -1 and never
# reconstructed; no validator/probe/analyzer quantity
# reads it. For entropy_method != 3 (and kind 0/1) the
# historical value was necessarily -1; for method 3 it was
# one of {0,1,2}: mode 3 (bundle/mlp union, 3d631c6
# 2026-12-20T00:54Z) and mode 4 (bundled escape, 99ab50e
# 2026-12-20T02:52Z) both postdate the 2026-12-19 encoder
# binary that generated the held-out dumps and, reused,
# the validation dumps (wave296 track1 proof).
LEAF_FIELDS = ["type","frame","frame_offset","stream",
    "decorrelation_mode","generalized_k","stream_bits","wasted_bits",
    "segment_offset","segment_len","depth","predictor_kind","order",
    "shift","coeffs","cross_coeffs","pitch_lag","pitch_gain_q10",
    "constant_value","nlms","entropy_method","warmup",
    "warmup_values","primary_residuals","coded_residuals"]
NLMS_FIELDS = ["enabled","order","mu_q14","stage2_enabled",
    "stage2_order","stage2_mu_q14","signsign_enabled",
    "signsign_order","signsign_step","signsign_mode"]
# Second exact frozen nlms shape: NLMS_FIELDS minus
# signsign_mode. The field and mode 1 were created together
# in 94eae93 (2026-12-17, default signsig_mode=0), so a
# pre-field writer could only have used mode 0: absent ==
# 0 is a provable constant, unlike entropy_mode. Frozen
# distribution (wave296 track2b scan): held-out 384/777
# leaves in 33/105 files wholly nlms9 (all sign-sign
# disabled, order 0, step 0), 393/777 in 72 files wholly
# nlms10 (signsign_mode uniformly 0); validation 235/235
# nlms10. No file mixes shapes; the set does. Absent is
# never inserted into the leaf (exact-schema pin, as for
# entropy_mode): consumers are absence-aware or unreachable
# (see validate_leaf / check_leaf_equivalence).
NLMS_FIELDS_LEGACY9 = [f for f in NLMS_FIELDS
                       if f != "signsign_mode"]
def _nlms_emission_shape(leaf):
    """Exact frozen nlms shape of a raw leaf: "nlms10",
    "nlms9", or None (non-object / extra / missing /
    reordered). Classifies only; validate_leaf aborts on
    None."""
    if type(leaf) is not dict: return None
    n = leaf.get("nlms")
    if type(n) is not dict: return None
    keys = list(n)
    if keys == NLMS_FIELDS: return "nlms10"
    if keys == NLMS_FIELDS_LEGACY9: return "nlms9"
    return None
# codec.cpp:4096-4125 tables (transcribed 7f0f801)
K_NLMS_ORDERS = (8,16,32,64,128,256)
K_NLMS_MUS_CLASSIC = (512,1024,2048,4096,6144,8192,12288,16384)
K_NLMS_ALL_MUS = (256,384,512,768,1024,1536,2048,3072,4096,5120,
                  6144,7168,8192,10240,12288,14336,16384)
K_SIGNSIG_STEPS = (2,4,8,16,32,64,128,256)          # codec.cpp:4098
K_LONG_DENSE = (1,2,4,8); K_LONG_COMBINER = (2,4,8) # codec.cpp:4104-4105
VALUE_LO, VALUE_HI = -(1<<62), (1<<62)-1            # DESIGN s6.4 [PROPOSED]
EXTENT_CAP = 1<<22                                  # DESIGN s6.4 [PROPOSED]
I32_LO, I32_HI = -(1<<31), (1<<31)-1

def _charged_int(v, what):
    # bool is an int subclass and floats compare equal to ints:
    # either would silently charge a wrong-but-plausible number.
    if not is_int(v): raise Abort(f"{what}: not int (bool/float?)")
    return v
def nlms_stage_header_bits(mu):  # codec.cpp:4133-4135
    _charged_int(mu, "mu_q14")
    return 6 if mu in K_NLMS_MUS_CLASSIC else 10
def ue_bits(v):                                     # codec.cpp:1728
    _charged_int(v, "ue_bits value")
    if v < 0: raise Abort("ue_bits of negative")
    return 2*((v+1).bit_length()-1)+1
def se_bits(v):
    _charged_int(v, "se_bits value")
    return ue_bits(-2*v if v <= 0 else 2*v-1)  # probe:329
def header_bits(leaf):
    """probe.cpp:339-356 transcription."""
    bits = 3+6+5+sum(se_bits(c) for c in leaf["coeffs"])+1
    n = leaf["nlms"]
    if n["enabled"]:
        bits += nlms_stage_header_bits(n["mu_q14"])+1
        if n["stage2_enabled"]:
            bits += nlms_stage_header_bits(n["stage2_mu_q14"])
        bits += 1
        if n["signsign_enabled"]: bits += 6
    return bits
def _width(leaf, arm):
    # Fail closed: an unknown arm must never silently mean "fixed"
    # (accounting_arm is recorded, never silently switched).
    if arm not in ("frozen", "fixed"):
        raise Abort(f"unknown accounting arm {arm!r}")
    width = leaf["stream_bits"] if arm == "frozen" else \
        leaf["stream_bits"]-leaf["wasted_bits"]
    if width < 1: raise Abort("effective width < 1")
    return width
def charged_base(leaf, entropy_bits, arm):
    """arm in {'frozen','fixed'}: probe:678-681 vs codec:4260/9666."""
    _charged_int(entropy_bits, "entropy_bits")
    if entropy_bits < 0: raise Abort("negative entropy_bits")
    return header_bits(leaf)+leaf["warmup"]*_width(leaf, arm) \
        +entropy_bits
def charged_candidate(leaf, age, warm, entropy_bits, arm):
    """probe.cpp:762-785 transcription."""
    _charged_int(age, "age"); _charged_int(warm, "warm")
    _charged_int(entropy_bits, "entropy_bits")
    if age < 0 or warm < 0 or entropy_bits < 0:
        raise Abort("negative age/warm/entropy_bits")
    width = _width(leaf, arm)
    hdr = header_bits(leaf)-sum(se_bits(c) for c in leaf["coeffs"])-3
    if age >= 2: hdr += ue_bits(age-2)
    return hdr+warm*width+entropy_bits
def integer_verdict(incr, denom):  # DESIGN s10, integers only
    _charged_int(incr, "incremental"); _charged_int(denom, "denominator")
    if denom <= 0: return "invalid"
    if incr*10000 >= 3*denom: return "pass"
    if incr*10000 >= 2*denom: return "near_miss"
    return "kill"

def expected_stream_bits(bps, channels, mode, stream):
    """CORRECTED table: codec.cpp decorrelate 9043-9090 / decode
    10198-10206. Wave161 DESIGN s6.2 proposed table is WRONG for
    modes 2/3 stream 0 (said bps+1, actual bps) and omits mode 4."""
    for _v, _w in ((bps, "bps"), (channels, "channels"),
                   (mode, "mode"), (stream, "stream")):
        _charged_int(_v, _w)
    if not (0 <= mode <= 4): raise Abort("decorrelation_mode")
    if channels == 2 and stream not in (0, 1):
        raise Abort("stream")
    if channels != 2 or mode == 0: return bps
    if mode == 4: return bps+1 if stream == 0 else bps+2
    if mode == 1: return bps+1
    return bps if stream == 0 else bps+1  # modes 2,3

def _exact(obj, fields, what):
    if type(obj) is not dict or list(obj) != fields:
        raise Abort(f"{what}: field set/order != writer emission")
def _ints(obj, fields, what):
    for f in fields:
        if not is_int(obj[f]): raise Abort(f"{what}.{f}: not int")
def _i32(v, what):
    if not (I32_LO <= v <= I32_HI): raise Abort(f"{what}: outside int32")

def validate_header(h):
    _exact(h, HEADER_FIELDS, "header")  # codec.cpp:2750-2761
    if h["type"] != "header" or h["format"] != "flitzsound-residual-dump" \
            or h["version"] != 1: raise Abort("header identity")
    _ints(h, HEADER_FIELDS[3:8], "header")
    if not (1 <= h["sample_rate"] <= 768000): raise Abort("sample_rate [P]")
    if not (1 <= h["channels"] <= 8): raise Abort("channels")  # kMaxChannels:58
    if h["bits_per_sample"] not in (8,16,24,32): raise Abort("bps [P]")
    if not (0 <= h["effort"] <= 10): raise Abort("effort [P]")
    if not (1 <= h["frame_samples"] <= 1<<20):  # kMaxFrameSamples:59
        raise Abort("frame_samples")
    if h["total_samples"] is not None and not (
            is_int(h["total_samples"]) and h["total_samples"] >= 0):
        raise Abort("total_samples")
    return h

def validate_leaf(leaf, header):
    _exact(leaf, LEAF_FIELDS, "leaf")   # frozen 25-field schema
    if leaf["type"] != "leaf": raise Abort("leaf type")
    _ints(leaf, [f for f in LEAF_FIELDS if f not in
                 ("type","coeffs","cross_coeffs","nlms",
                  "warmup_values","primary_residuals",
                  "coded_residuals")], "leaf")
    n = leaf["nlms"]
    nlms_shape = _nlms_emission_shape(leaf)
    if nlms_shape is None:
        _exact(n, NLMS_FIELDS, "nlms")  # raises
    for f in ("enabled","stage2_enabled","signsign_enabled"):
        if type(n[f]) is not bool: raise Abort(f"nlms.{f}: not bool")
    _ints(n, [f for f in (NLMS_FIELDS if nlms_shape == "nlms10"
                          else NLMS_FIELDS_LEGACY9)
              if not f.endswith("enabled")], "nlms")
    if nlms_shape == "nlms9":
        # Exact frozen legacy shape only: absent signsign_mode
        # (provably 0, see NLMS_FIELDS_LEGACY9) is admitted
        # solely where the frozen leaves have it -- sign-sign
        # disabled, order 0, step 0 -- and is never inserted.
        # Enabled/order/step nonzero with absent mode aborts:
        # that combination is not a frozen shape, whatever a
        # pre-94eae93 writer might in principle have emitted.
        if n["signsign_enabled"] or n["signsign_order"] != 0 \
                or n["signsign_step"] != 0:
            raise Abort("nlms9 signsign not disabled/order0/step0")
    elif n["signsign_mode"] not in (0, 1):
        # Writer legality (signsig_mode is only ever 0/1),
        # checked even when sign-sign is disabled; _validate_spec
        # adds the enabled/order/step legality below.
        raise Abort("signsign_mode")
    for f in ("coeffs","cross_coeffs"):
        if type(leaf[f]) is not list or any(not is_int(c) for c in leaf[f]):
            raise Abort(f"{f}: not int array")
        for c in leaf[f]: _i32(c, f)
    for f in ("warmup_values","primary_residuals","coded_residuals"):
        if type(leaf[f]) is not list or any(not is_int(c) for c in leaf[f]):
            raise Abort(f"{f}: not int array")
        for c in leaf[f]:
            if not (VALUE_LO <= c <= VALUE_HI): raise Abort(f"{f}: VALUE_BOUND [P]")
    if not (VALUE_LO <= leaf["constant_value"] <= VALUE_HI):
        raise Abort("constant_value VALUE_BOUND [P]")
    bps, ch = header["bits_per_sample"], header["channels"]
    mode, stream = leaf["decorrelation_mode"], leaf["stream"]
    if not (0 <= stream < ch): raise Abort("stream")
    if not (0 <= mode <= 4): raise Abort("decorrelation_mode")
    if ch != 2 and mode != 0: raise Abort("mode in non-stereo")  # 9043
    if leaf["stream_bits"] != expected_stream_bits(bps, ch, mode, stream):
        raise Abort("stream_bits != decorrelate() table")
    if mode == 4:
        if not (-2048 <= leaf["generalized_k"] <= 2048):  # decoder 10190
            raise Abort("generalized_k")
    elif leaf["generalized_k"] != 0:
        raise Abort("generalized_k nonzero outside mode 4 [P]")
    wasted = leaf["wasted_bits"]  # cap codec.cpp:9595,10223
    if not (0 <= wasted <= min(leaf["stream_bits"]-1, 31)):
        raise Abort("wasted_bits")
    if leaf["frame"] < 0 or leaf["frame_offset"] < 0: raise Abort("frame")
    _i32(leaf["frame"], "frame")
    if leaf["segment_offset"] < 0 or leaf["segment_len"] < 0 \
            or leaf["warmup"] < 0: raise Abort("negative extent")
    if leaf["segment_offset"]+leaf["segment_len"] > EXTENT_CAP:
        raise Abort("EXTENT_CAP [P]")
    if leaf["warmup"] > leaf["segment_len"]: raise Abort("warmup>seg_len")
    if not (0 <= leaf["depth"] <= 32): raise Abort("depth [P]")
    kind = leaf["predictor_kind"]
    # entropy_method: write_leaf returns -1 kind0/1, else
    # 0..3. entropy_mode is absent from the frozen schema
    # (see LEAF_FIELDS) and is not defaulted or checked.
    em = leaf["entropy_method"]
    if kind in (0,1):
        if em != -1: raise Abort("entropy_method kind0/1")
    elif not (0 <= em <= 3): raise Abort("entropy_method")
    _validate_spec(leaf)
    # array-length-by-kind: record creation codec.cpp:7383-7400
    seg, warm = leaf["segment_len"], leaf["warmup"]
    if kind == 0:
        if leaf["primary_residuals"] or leaf["coded_residuals"] or warm:
            raise Abort("kind0 arrays/warmup [P]")
    elif kind == 1:
        if leaf["primary_residuals"] or warm or \
                len(leaf["coded_residuals"]) != seg:
            raise Abort("kind1 arrays [P]")
    else:
        if len(leaf["warmup_values"]) > warm: pass  # G3 prelim counts it
        if len(leaf["primary_residuals"]) > seg or \
                len(leaf["coded_residuals"]) > seg:
            raise Abort("residual array longer than segment [P]")
    return leaf

def _validate_spec(leaf):
    """validate_spec codec.cpp:8551-8623, dump-visible fields only.
    synth_block/section_history absent from dump: identity gaps."""
    kind, order, shift = leaf["predictor_kind"], leaf["order"], leaf["shift"]
    n = leaf["nlms"]
    if not (0 <= kind <= 7): raise Abort("kind")
    if kind == 6:
        if not (0 <= order <= 32): raise Abort("kind6 order")
        if order > 0:
            if not (8 <= shift <= 20): raise Abort("kind6 shift")
            s = sum(abs(c) for c in leaf["coeffs"])
            if s > min(64<<shift, 1<<22): raise Abort("kind6 sum_abs")
    if kind == 2 and not (1 <= order <= 4): raise Abort("kind2 order")
    if kind in (3,4,5,7):
        if not (1 <= order <= 32): raise Abort("order")
        if not (8 <= shift <= 20): raise Abort("shift")
        s = sum(abs(c) for c in leaf["coeffs"]+leaf["cross_coeffs"])
        if s > min(64<<shift, 1<<22): raise Abort("sum_abs")
        if kind == 5 and len(leaf["cross_coeffs"]) != 8:
            raise Abort("kind5 cross count")
        if kind in (3,4,7) and leaf["cross_coeffs"]:
            raise Abort("cross_coeffs nonempty [P]")
        if len(leaf["coeffs"]) != order: raise Abort("len(coeffs)!=order [P]")
    if n["enabled"]:
        for o, mu in ((n["order"], n["mu_q14"]),
                      (n["stage2_order"], n["stage2_mu_q14"])
                      if n["stage2_enabled"] else (None, None)):
            if o is not None and (o not in K_NLMS_ORDERS
                                  or mu not in K_NLMS_ALL_MUS):
                raise Abort("NLMS stage legality")
    if n["signsign_enabled"]:  # checked even if NLMS off (8598)
        o, step, smode = n["signsign_order"], n["signsign_step"], \
            n["signsign_mode"]
        classic, long_ = o in K_NLMS_ORDERS, o in (512,1024)
        if not (classic or long_): raise Abort("signsign order")
        if smode not in (0,1) or (smode == 1 and not long_):
            raise Abort("signsign mode")
        # exact step sets from write_leaf tables 4229-4255 [P: stricter
        # than validate_spec 1..256; genuine encoder emits only these]
        legal = K_SIGNSIG_STEPS if classic else \
            (K_LONG_COMBINER if smode == 1 else K_LONG_DENSE)
        if step not in legal: raise Abort("signsign step set [P]")
    if kind in (4,7):
        lo, hi = (16, 4096) if kind == 4 else (4097, 1<<20)
        # kind7 hi is kMaxSectionLag=1<<23 if section_history (8614),
        # absent from dump: conservative abort above 1<<20 [P]
        if not (lo <= leaf["pitch_lag"] <= hi): raise Abort("pitch_lag")
        if not (-2048 <= leaf["pitch_gain_q10"] <= 2048):
            raise Abort("pitch_gain")

# --- probe substring extraction equivalence (probe.cpp:155-307) ---
def probe_get_int(line, key, dflt=0):
    pat = f'"{key}":'; p = line.find(pat)
    if p < 0: return dflt
    m = re.match(r'[ \t\n\v\f\r]*[+-]?\d+', line[p+len(pat):])  # stoll
    if not m: raise Abort(f"probe stoll would throw on {key}")
    v = int(m.group())
    if not (-(1<<63) <= v <= (1<<63)-1): raise Abort("stoll out_of_range")
    return v
def probe_get_int_after(line, key, frm):
    p = line.find(key, frm)
    if p < 0: return 0
    p += len(key); neg = p < len(line) and line[p] == '-'
    if neg: p += 1
    v, digits = 0, 0
    while p < len(line) and line[p].isdigit():
        v = v*10+int(line[p]); p += 1; digits += 1
        if v > (1<<63): raise Abort("get_int_after overflow (UB in probe)")
    return -v if neg else v
def probe_get_array(line, key):
    pat = f'"{key}":['; p = line.find(pat)
    if p < 0: return []
    p += len(pat); e = line.find(']', p)
    if e < 0: return []
    out, cur = [], line[p:e]
    while cur:
        m = re.match(r'[ \t\n\v\f\r]*[+-]?\d+', cur)  # strtoll
        if not m: break
        v = int(m.group())
        if not (-(1<<63) <= v <= (1<<63)-1):
            raise Abort("strtoll clamping in probe get_array")
        out.append(v); cur = cur[m.end():].lstrip(', ')
    return out
def probe_load_splits(text):
    """Exact mirror incl. silent-break semantics probe.cpp:208-231:
    patterns require space after colon; first entry missing either
    pattern truncates ALL later entries; duplicate base overwrites."""
    info, pos = {}, 0
    while True:
        q = text.find('.flac"', pos)
        if q < 0: break
        f0 = text.rfind('"', 0, q)+1
        base = text[f0:q]
        pp = text.find('"performer": "', q)
        sp = text.find('"split": "', q)
        if pp < 0 or sp < 0: break
        p0, s0 = pp+14, sp+10
        p1, s1 = text.find('"', p0), text.find('"', s0)
        if p1 < 0 or s1 < 0: break  # substr npos: probe would misread
        info[base] = (text[p0:p1], text[s0:s1]); pos = s1
    return info
def _unescape_probe_performer(raw):
    """JSON-decode the raw substring the probe extracted as performer.

    The probe (load_splits) does substring extraction, so a performer
    written with JSON escapes (e.g. \\u2019 in genuine splits387) is
    seen by the probe in raw escaped form while strict JSON parsing
    yields the decoded character. Performer is stored by the probe
    but never read (no grouping/output use; analyzer/wrapper schemas
    have no performer field), so its JSON-semantic value is the right
    equivalence notion. This decoding is applied ONLY to performer:
    base (map key vs dump filename) and split (compared verbatim to
    the probe's split argument) remain raw-exact below, because an
    escape there changes what the probe actually selects.
    Fail-closed: undecodable raw content or a lone surrogate aborts.
    """
    if "\\" not in raw: return raw
    try:
        decoded = json.loads('"' + raw + '"')
    except Exception:
        raise Abort("splits performer raw form not valid JSON string "
                    "content")
    if type(decoded) is not str or \
            any(0xD800 <= ord(c) <= 0xDFFF for c in decoded):
        raise Abort("splits performer lone surrogate")
    return decoded
def check_splits_equivalence(text):
    parsed = strict_loads(text)
    if type(parsed) is not dict: raise Abort("splits not object")
    want = {}
    for k, v in parsed.items():
        if type(v) is not dict or set(v) != {"performer","split"} \
                or type(v["performer"]) is not str \
                or type(v["split"]) is not str:
            raise Abort("splits entry shape")
        if any(c in k+v["performer"]+v["split"] for c in '"\\') or \
                any(ord(c) < 0x20 or 0xD800 <= ord(c) <= 0xDFFF
                    for c in k+v["performer"]+v["split"]):
            raise Abort("splits string hazard")
        if k.endswith(".flac"): want[k[:-5]] = (v["performer"], v["split"])
        elif not k.endswith(".wav"): raise Abort("splits key extension")
    probe = probe_load_splits(text)
    # Base set exact: catches silent-break truncation (missing bases),
    # phantom extraction (extra bases) and duplicate-base overwrite
    # (collapsed bases) exactly as the former dict equality did.
    # Strict duplicate keys (incl. escape-disguised, e.g. "a.flac" vs
    # "\\u0061.flac") already abort in strict_loads' pairs hook.
    if set(probe) != set(want):
        raise Abort("splits probe-extraction != strict parse "
                    "(spacing/order/break divergence)")
    raw_by_performer = {}
    for base, (performer, split) in want.items():
        raw_performer, raw_split = probe[base]
        # Split raw-exact: probe compares it verbatim ("heldout"), so
        # "held\\u006fut" must abort even though it decodes equal.
        if raw_split != split:
            raise Abort("splits probe-extraction != strict parse "
                        "(split raw form divergence)")
        if _unescape_probe_performer(raw_performer) != performer:
            raise Abort("splits probe-extraction != strict parse "
                        "(performer divergence)")
        # Performer identity partition exact: one strict performer
        # must have one raw probe form. Mixed encodings of the same
        # performer (literal vs \\uXXXX) would be distinct strings
        # to the probe, so they still abort -- decoding must not
        # mask a probe-visible distinction.
        if raw_by_performer.setdefault(performer, raw_performer) \
                != raw_performer:
            raise Abort("splits performer mixed raw encodings")
    return parsed
def check_leaf_equivalence(line, leaf):
    """Extracted (probe load_track 243-307) == strict-parsed."""
    scalar = [("frame",0),("stream",0),("decorrelation_mode",0),
              ("predictor_kind",0),("order",0),("shift",12),
              ("stream_bits",16),("wasted_bits",0),("depth",0),
              ("segment_offset",0),("segment_len",0),("warmup",0)]
    field = {"predictor_kind":"predictor_kind"}
    for key, dflt in scalar:
        if probe_get_int(line, key, dflt) != leaf[key]:
            raise Abort(f"equivalence: {key}")
        _i32(leaf[key], key)  # probe narrows to int/size_t
    for key in ("coeffs","warmup_values","primary_residuals",
                "coded_residuals"):
        if probe_get_array(line, key) != leaf[key]:
            raise Abort(f"equivalence: {key}")
    np_ = line.find('"nlms":{')
    if np_ < 0: raise Abort("equivalence: nlms absent (probe defaults)")
    n = leaf["nlms"]
    checks = [('"enabled":true' , n["enabled"]),
              ('"stage2_enabled":true', n["stage2_enabled"]),
              ('"signsign_enabled":true', n["signsign_enabled"])]
    for pat, want in checks:
        if (line.find(pat, np_) >= 0) != want:
            raise Abort(f"equivalence: {pat}")
    for key, want in (('"order":',n["order"]),('"mu_q14":',n["mu_q14"]),
                      ('"stage2_order":',n["stage2_order"]),
                      ('"stage2_mu_q14":',n["stage2_mu_q14"]),
                      ('"signsign_order":',n["signsign_order"]),
                      ('"signsign_step":',n["signsign_step"]),
                      # Frozen nlms9: absent in leaf and line;
                      # the probe's get_int_after defaults an
                      # absent key to 0, and absent == 0 is
                      # proven. Comparison only -- the value
                      # is never inserted into the leaf. A line
                      # carrying signsign_mode != 0 against an
                      # nlms9 leaf still aborts here.
                      ('"signsign_mode":',
                       n.get("signsign_mode", 0))):
        if probe_get_int_after(line, key, np_) != want:
            raise Abort(f"equivalence: nlms {key}")

def read_dump_text(text, expect_effort=None):
    """Strict reader: header first+only, LF-terminated, no blanks.
    Writer LF-terminates every line (codec.cpp:2761,2810)."""
    if not text.endswith("\n") or "\r" in text:
        raise Abort("dump not LF-terminated / CR present [P: M6]")
    lines = text[:-1].split("\n") if text else []
    if not lines: raise Abort("empty dump")
    if any(not ln for ln in lines): raise Abort("blank line")
    header = validate_header(strict_loads(lines[0]))
    if expect_effort is not None and header["effort"] != expect_effort:
        raise Abort("effort mismatch/non-uniform")
    leaves, nlms_shape = [], None
    for ln in lines[1:]:
        leaf = strict_loads(ln)
        if type(leaf) is dict and leaf.get("type") == "header":
            raise Abort("second header")
        # One frozen dump is one writer emission: nlms shape
        # is uniform within every frozen file (166/166), so a
        # mixed dump aborts. The dump SET legitimately mixes
        # (33 nlms9 + 72 nlms10 held-out files); validate_all
        # therefore counts shapes per file, never refuses them.
        leaf_shape = _nlms_emission_shape(leaf)
        if leaf_shape is not None:
            if nlms_shape is None: nlms_shape = leaf_shape
            elif leaf_shape != nlms_shape:
                raise Abort("mixed nlms9/nlms10 shapes in dump")
        validate_leaf(leaf, header); check_leaf_equivalence(ln, leaf)
        leaves.append(leaf)
    return header, leaves

def lpc_predict(x, n, coeffs, shift):  # codec.cpp:2882-2902
    acc = sum(coeffs[i]*x[n-1-i] for i in range(len(coeffs)))
    if shift > 0: acc += 1 << (shift-1)
    return acc >> shift  # Python >> is floor = arithmetic shift

def replicate_partition(leaves):
    """G3 stages probe.cpp prepare_frame 528-600 + prepare 645-681.
    Returns disjoint partition of kind-3 leaves + audit counts.
    Coded replay: apply_nlms_encode(prim, nlms) per usable leaf,
    fresh cascade, warmup does not prime (probe.cpp:671-672);
    mismatch is per-leaf boolean, counted, leaf stays usable
    (wave188 s2.2: reported, not a kill -- DECISION-POINT)."""
    # GAP-9 extent-before-partition: validate every extent BEFORE
    # allocating any per-(frame,stream) list, so an unvalidated or
    # corrupt leaf cannot size an allocation. Same EXTENT_CAP [P]
    # validate_leaf enforces; no GAP-5 frame_samples rule baked in
    # (ratification-pending, wave173).
    for lf in leaves:
        for _f in ("segment_offset", "segment_len", "warmup"):
            if not is_int(lf[_f]) or lf[_f] < 0:
                raise Abort(f"partition extent {_f}: not non-neg int")
        if lf["segment_offset"]+lf["segment_len"] > EXTENT_CAP:
            raise Abort("partition extent > EXTENT_CAP [P] (GAP-9)")
    order = sorted(range(len(leaves)), key=lambda i: (
        leaves[i]["frame"], leaves[i]["stream"],
        leaves[i]["segment_offset"], i))
    streams, known = {}, {}
    for lf in leaves:
        key = (lf["frame"], lf["stream"])
        need = lf["segment_offset"]+lf["segment_len"]
        if len(streams.get(key, [])) < need:
            streams[key] = streams.get(key, [])+[0]*(need-len(streams.get(key, [])))
            known[key] = known.get(key, [])+[0]*(need-len(known.get(key, [])))
    for i in order:  # prepare_frame reconstruction, later wins
        lf = leaves[i]; key = (lf["frame"], lf["stream"])
        x, kn = streams[key], known[key]
        for j in range(min(lf["warmup"], lf["segment_len"])):
            if j < len(lf["warmup_values"]):
                x[lf["segment_offset"]+j] = lf["warmup_values"][j]
                kn[lf["segment_offset"]+j] = 1
        if lf["predictor_kind"] != 3: continue
        if lf["order"] < 1 or len(lf["coeffs"]) != lf["order"]: continue
        for j, prim in enumerate(lf["primary_residuals"]):
            pos = lf["segment_offset"]+lf["warmup"]+j
            if pos >= len(x): break
            if pos < lf["order"] or not all(
                    kn[pos-t] for t in range(1, lf["order"]+1)): continue
            x[pos] = prim+lpc_predict(x, pos, lf["coeffs"], lf["shift"])
            kn[pos] = 1
    counts = dict(total_kind3=0, preliminary=0, excluded_guard=0,
                  hole=0, primary_mismatch=0, replay_mismatch=0,
                  replay_unverified=0, usable=0,
                  sum_base_warm_wasted=0, scored_warm_positive=0)
    for lf in leaves:
        if lf["predictor_kind"] != 3: continue
        counts["total_kind3"] += 1
        if not lf["coeffs"] or len(lf["primary_residuals"]) < 1024 or \
                len(lf["warmup_values"]) != lf["warmup"] or \
                len(lf["coded_residuals"]) != len(lf["primary_residuals"]):
            counts["preliminary"] += 1; continue
        if not (1 <= lf["order"] <= 32) or \
                len(lf["coeffs"]) != lf["order"] or \
                not (0 <= lf["shift"] <= 31) or \
                lf["stream"] not in (0,1) or \
                lf["warmup"]+len(lf["primary_residuals"]) != lf["segment_len"]:
            counts["excluded_guard"] += 1; continue
        key = (lf["frame"], lf["stream"])
        x, kn = streams[key], known[key]
        hist = min(64, lf["segment_offset"])
        if lf["segment_offset"] < lf["order"] and \
                lf["warmup"] < lf["order"]-lf["segment_offset"]:
            raise Abort("hist abort (DESIGN s6.5 stage 3)")
        if lf["segment_offset"]+lf["segment_len"] > len(x) or not all(
                kn[lf["segment_offset"]-hist:lf["segment_offset"]+lf["segment_len"]]):
            counts["hole"] += 1; continue
        seg = x[lf["segment_offset"]-hist:
                lf["segment_offset"]+lf["segment_len"]]
        prim = [seg[hist+lf["warmup"]+j]-lpc_predict(
                    seg, hist+lf["warmup"]+j, lf["coeffs"], lf["shift"])
                for j in range(len(lf["primary_residuals"]))]
        if prim != lf["primary_residuals"]:
            counts["primary_mismatch"] += 1; continue
        try:
            coded_cur = apply_nlms_encode(prim, lf["nlms"])
        except Abort as e:
            raise Abort(f"replay: {e}")
        if coded_cur != lf["coded_residuals"]:
            counts["replay_mismatch"] += 1
        counts["usable"] += 1
        counts["sum_base_warm_wasted"] += lf["warmup"]*lf["wasted_bits"]
        if lf["warmup"] > 0: counts["scored_warm_positive"] += 1
        # warmup relation on scored usable (stride 1): DESIGN s6.5
        want = min(lf["segment_len"],
                   max(0, lf["order"]-lf["segment_offset"]))
        if lf["warmup"] != want:
            raise Abort("warmup relation violation on usable leaf")
    parts = sum(counts[k] for k in ("preliminary","excluded_guard",
                "hole","primary_mismatch","usable"))
    assert parts == counts["total_kind3"], counts
    return counts

# ===== population.py =====
"""Wave190 form-2 validator V2: population / hashing / calib-3.

Scratch, synthetic-only. Implements wave188-queue V2 slice per
wave161-form2 DESIGN s5/s6.1 and the probe's actual population
semantics (inherit_extended_probe.cpp load_splits + main job list,
read at repo head 0c14fc9; probe NOT compiled/run):

- Splits: strict JSON + probe-extraction equivalence (validator_core
  check_splits_equivalence, incl. the probe's silent-break truncation
  semantics: a first entry missing the exact '"performer": "' /
  '"split": "' spacing truncates ALL later entries in the probe, so
  equivalence fails and we abort -- never accept a truncated
  population). Heldout .flac count and heldout .wav count must equal
  the expected counts (defaults 105 / 6, DESIGN s6.1; parameters exist
  only so synthetic fixtures can be small -- the wrapper must use the
  defaults, cf. wave171 "population counts are parameters").
- Dumpdir: exactly the regular files <base>.jsonl for the heldout
  .flac bases. Any extra/missing entry, subdirectory, symlink, fifo/
  socket/device, hidden entry, or non-UTF-8 name aborts. Base rules
  (DESIGN s6.1): no slash/quote/backslash/control/colon, no leading
  dot, non-empty.
- Hashing: splits SHA-256 over raw bytes; dump-set SHA-256 over
  bytewise-sorted "<filename>:<size>:<sha256>" LF-terminated lines
  (filename = dump filename incl. .jsonl, size decimal unpadded,
  hex lowercase; DESIGN s6.1 wave-42/47/48). Per-file hash is streamed
  in chunks; size/inode are re-checked across the read so a file
  changing under us aborts instead of hashing a torn population.
- Calib-3: bytewise first 3 dump filenames with sizes (DESIGN
  CONSTANTS calib3). This is also exactly the probe's --max-tracks 3
  selection: main() sorts directory .jsonl names with std::sort
  (bytewise), filters to heldout splits entries, resizes to 3; with
  the population check above the filter is the identity, so first-3
  filenames == probe jobs. NOTE filename order, not base order: they
  differ when one base is a prefix of another ("a-b.jsonl" < "a.jsonl"
  bytewise because '-' < '.', while base "a" < "a-b"). Probe and
  DESIGN agree on filename; see NOTES.md ambiguity A2.

Nothing here fills a pre-registration blank or takes a Greg decision:
check_constants() only compares a computed population against
caller-supplied constants and aborts on any None/blank (unfilled
amendment) or mismatch. accounting_arm / mismatch-gate semantics are
not touched. Uniform-effort header read (DESIGN s4) is NOT in V2.
"""
import hashlib
import os
import stat



EXPECTED_HELDOUT_FLAC = 105   # DESIGN s6.1
EXPECTED_HELDOUT_WAV = 6      # DESIGN s6.1
CALIB_N = 3                   # --max-tracks 3 / calib3 stage
_CHUNK = 1 << 20


def _check_base(base, what):
    if not base:
        raise Abort(f"{what}: empty base")
    if base.startswith("."):
        raise Abort(f"{what}: leading-dot base {base!r}")
    for c in base:
        if c in '/"\\:' or ord(c) < 0x20 or ord(c) == 0x7F:
            raise Abort(f"{what}: forbidden char in base {base!r}")


def parse_splits(raw, expected_flac=EXPECTED_HELDOUT_FLAC,
                 expected_wav=EXPECTED_HELDOUT_WAV):
    """raw: splits file bytes. Returns dict with heldout bases etc.

    Fail-closed on: non-UTF-8, strict-JSON violation (incl. duplicate
    keys), entry shape, string hazards, probe-extraction divergence
    (spacing / break-truncation / duplicate-base overwrite), unknown
    extension, duplicate base across .flac/.wav, forbidden base chars,
    and heldout counts != expected.
    """
    if type(raw) is not bytes:
        raise Abort("splits: raw bytes required")
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError:
        raise Abort("splits: not UTF-8")
    parsed = check_splits_equivalence(text)
    flac, wav, seen_base = [], [], {}
    for key, entry in parsed.items():
        if key.endswith(".flac"):
            base, bucket = key[:-5], flac
        else:  # check_splits_equivalence already rejected other exts
            base, bucket = key[:-4], wav
        _check_base(base, "splits")
        if base in seen_base:
            raise Abort(f"splits: duplicate base {base!r} "
                        f"({seen_base[base]} and {key})")
        seen_base[base] = key
        if entry["split"] == "heldout":
            bucket.append(base)
    if len(flac) != expected_flac:
        raise Abort(f"splits: heldout .flac {len(flac)} "
                    f"!= {expected_flac}")
    if len(wav) != expected_wav:
        raise Abort(f"splits: heldout .wav {len(wav)} "
                    f"!= {expected_wav}")
    return {
        "entries": parsed,
        "heldout_flac_bases": sorted(flac, key=lambda b: b.encode()),
        "heldout_wav_bases": sorted(wav, key=lambda b: b.encode()),
        "splits_sha256": hashlib.sha256(raw).hexdigest(),
    }


def _hash_file(path_bytes, expect_size, expect_ino):
    h = hashlib.sha256()
    fd = os.open(path_bytes, os.O_RDONLY | os.O_NOFOLLOW
                 | getattr(os, "O_NONBLOCK", 0))
    try:
        st = os.fstat(fd)
        if not stat.S_ISREG(st.st_mode) or st.st_ino != expect_ino \
                or st.st_size != expect_size:
            raise Abort("dump file changed between lstat and open")
        read = 0
        while True:
            chunk = os.read(fd, _CHUNK)
            if not chunk:
                break
            h.update(chunk)
            read += len(chunk)
        st2 = os.fstat(fd)
        if read != expect_size or st2.st_size != expect_size \
                or st2.st_ino != expect_ino:
            raise Abort("dump file changed while hashing")
    finally:
        os.close(fd)
    return h.hexdigest()


def enumerate_dumpdir(dumpdir, heldout_flac_bases):
    """Exactly {<base>.jsonl} regular files; returns sorted entries.

    Entries: [{"filename","base","size","sha256"}] sorted bytewise by
    filename (independent of directory listing order).
    """
    want = {}
    for base in heldout_flac_bases:
        _check_base(base, "dumpdir")
        name = base + ".jsonl"
        if name in want:
            raise Abort(f"dumpdir: duplicate expected {name!r}")
        want[name] = base
    root = os.fsencode(dumpdir)
    try:
        with os.scandir(root) as it:
            dir_entries = list(it)
    except OSError as e:
        raise Abort(f"dumpdir: cannot list ({e.strerror or e})")
    seen = {}
    for de in dir_entries:
        raw_name = de.name  # bytes because root is bytes
        try:
            name = raw_name.decode("utf-8")
        except UnicodeDecodeError:
            raise Abort("dumpdir: non-UTF-8 entry name")
        if name.startswith("."):
            raise Abort(f"dumpdir: hidden entry {name!r}")
        st = de.stat(follow_symlinks=False)
        if stat.S_ISLNK(st.st_mode):
            raise Abort(f"dumpdir: symlink entry {name!r}")
        if not stat.S_ISREG(st.st_mode):
            raise Abort(f"dumpdir: non-regular entry {name!r}")
        if name not in want:
            raise Abort(f"dumpdir: unexpected file {name!r}")
        seen[name] = (st.st_size, st.st_ino)
    missing = sorted(set(want) - set(seen))
    if missing:
        raise Abort(f"dumpdir: missing {len(missing)} dump(s), "
                    f"first {missing[0]!r}")
    entries = []
    for name in sorted(seen, key=lambda n: n.encode()):
        size, ino = seen[name]
        digest = _hash_file(os.path.join(root, name.encode()), size, ino)
        entries.append({"filename": name, "base": want[name],
                        "size": size, "sha256": digest})
    return entries


def dump_set_sha256(entries):
    """DESIGN s6.1 format; entries need not be pre-sorted."""
    lines = []
    for e in sorted(entries, key=lambda e: e["filename"].encode()):
        lines.append(f"{e['filename']}:{e['size']}:{e['sha256']}\n")
    return hashlib.sha256("".join(lines).encode()).hexdigest()


def calib3(entries):
    """Bytewise first CALIB_N (filename, size); == probe --max-tracks 3
    job list under a validated population (see module docstring)."""
    ordered = sorted(entries, key=lambda e: e["filename"].encode())
    if len(ordered) < CALIB_N:
        raise Abort(f"calib3: only {len(ordered)} dump(s)")
    return [(e["filename"], e["size"]) for e in ordered[:CALIB_N]]


def validate_population(splits_raw, dumpdir,
                        expected_flac=EXPECTED_HELDOUT_FLAC,
                        expected_wav=EXPECTED_HELDOUT_WAV):
    """Full V2 population record (no constants consulted/filled)."""
    sp = parse_splits(splits_raw, expected_flac, expected_wav)
    entries = enumerate_dumpdir(dumpdir, sp["heldout_flac_bases"])
    return {
        "splits_sha256": sp["splits_sha256"],
        "dump_set_sha256": dump_set_sha256(entries),
        "dump_count": len(entries),
        "total_dump_bytes": sum(e["size"] for e in entries),
        "calib3": calib3(entries),
        "entries": entries,
        "heldout_wav_bases": sp["heldout_wav_bases"],
    }


def check_constants(pop, constants):
    """Compare against amendment constants; abort on blank/mismatch.

    Reads only; fills nothing. calib3 constant may be list of
    [filename, size] or (filename, size) pairs.
    """
    for key in ("splits_sha256", "dump_set_sha256", "dump_count",
                "total_dump_bytes", "calib3"):
        if constants.get(key) is None:
            raise Abort(f"constants: {key} unfilled (blank amendment)")
    for key in ("splits_sha256", "dump_set_sha256", "dump_count",
                "total_dump_bytes"):
        if constants[key] != pop[key]:
            raise Abort(f"constants: {key} mismatch")
    want = [(n, s) for n, s in constants["calib3"]]
    if want != list(pop["calib3"]):
        raise Abort("constants: calib3 mismatch")
    return True

# ===== schemas.py =====
"""Wave191 V3: form-2 output schemas (DESIGN s7, emitters at 0fcb149).

Probe stdout 5 lines, per-leaf 21 fields, analyzer, meta schema 1,
redaction, %.6f raw-text checks. Scratch/synthetic only.
Emitter truths overriding DESIGN text where they differ (flagged):
- inherit_frame/track_bits are int|null (probe opt_bits), not int.
- analyzer pct = 100.0*incr/denom; probe pct = incr/denom*100.
"""
import json, re
from datetime import datetime, timezone



STDOUT_HEADER = ["split","stride","topk","threads","split_entries",
                 "dumps_present","tracks_to_run","gate_labelled"]
STDOUT_COUNTS = ["tracks_done","usable_leaves","scored_usable",
                 "primary_mismatch","replay_mismatch","excluded_guard",
                 "dump_order_violations","candidate_skips",
                 "header_version_bad"]
AGG_FIELDS = ["scope","denom_bits","form0_bits","union_bits",
              "incremental_bits","incremental_pct","form0_pct","leaves",
              "inherit_applicable","codebook_applicable",
              "codebook_admitted","codebook_wins_base","age_hist",
              "best_age_hist"]
FINISH_FIELDS = AGG_FIELDS[1:]  # analyzer finish(): no scope
GATE_FIELDS = ["gate","frame_incremental_pct","pass","note"]
ROW_FIELDS = ["track","frame","stream","seg_off","seg_len",
              "frame_samples","header_frame_samples","order","shift",
              "n_primary","base_bits","inherit_frame_bits",
              "codebook_frame_bits","codebook_frame_age",
              "inherit_track_bits","codebook_track_bits",
              "codebook_track_age","union_frame_bits","union_track_bits",
              "incr_frame_bits","incr_track_bits"]
ANALYZER_FIELDS = ["rows","frame","track","tracks_with_incr_gt0",
                   "tracks_total","max_track_share_of_incr","top_tracks",
                   "strata_by_header_frame_samples",
                   "strata_by_frame_samples","gate_frame_pct",
                   "gate_pass_ge_0.03pct"]
META_FIELDS = ["schema","stage","created_utc","pinned_commit",
               "binary_sha256","compiler_version","compile_flags",
               "python_version","splits_label","splits_sha256",
               "dumpdir_label","dump_set_sha256","dump_count",
               "dump_effort","wrapper_sha256","git_status_porcelain",
               "attempt_valid"]
# compile? inserted before probe; then probe, analyzer (DESIGN s7.4)
INVOCATION_FIELDS = ["argv","env","exit_code","wall_s","peak_rss_kib",
                     "peak_rss_method"]
ENV_ORDER = ["PATH","LC_ALL","OMP_NUM_THREADS","PYTHONUTF8",
             "PYTHONHASHSEED"]
STAGES = ("calib3","gate-topk3","gate-topk8")
_PCT_RE = r'-?\d+\.\d{6}'

def _exact_order(obj, fields, what):
    if type(obj) is not dict or list(obj) != fields:
        raise Abort(f"{what}: field set/order != emitter")
def _exact_set(obj, fields, what):
    if type(obj) is not dict or set(obj) != set(fields):
        raise Abort(f"{what}: field set != schema")
def _nonneg_ints(obj, fields, what):
    for f in fields:
        if not is_int(obj[f]) or obj[f] < 0:
            raise Abort(f"{what}.{f}: not non-negative int")
def _is_num(x):
    return type(x) in (int, float)  # bool excluded: type is bool

def _pct_text(line, field, expected_text, what):
    m = re.search(r'"%s":(%s)(?=[,}])' % (field, _PCT_RE), line)
    if not m:
        raise Abort(f"{what}.{field}: not %%.6f raw text")
    if m.group(1) != expected_text:
        raise Abort(f"{what}.{field}: text {m.group(1)} != "
                    f"recomputed {expected_text}")

def _check_agg(obj, line, scope, what):
    _exact_order(obj, AGG_FIELDS, what)
    if obj["scope"] != scope:
        raise Abort(f"{what}.scope != {scope}")
    _nonneg_ints(obj, [f for f in AGG_FIELDS if f not in
                       ("scope","incremental_pct","form0_pct",
                        "age_hist","best_age_hist","incremental_bits")],
                 what)
    if not is_int(obj["incremental_bits"]):
        raise Abort(f"{what}.incremental_bits: not int")
    # incremental = form0 - union by construction (probe UnionAgg)
    if obj["incremental_bits"] != obj["form0_bits"] - obj["union_bits"]:
        raise Abort(f"{what}: incremental != form0-union")
    if not (obj["union_bits"] <= obj["form0_bits"] <= obj["denom_bits"]):
        raise Abort(f"{what}: union<=form0<=denom violated")
    for f in ("age_hist","best_age_hist"):
        h = obj[f]
        if type(h) is not list or len(h) != 31 or \
                any(not is_int(v) or v < 0 for v in h):
            raise Abort(f"{what}.{f}: not [31 non-neg int]")
    if sum(obj["age_hist"]) != obj["codebook_admitted"]:
        raise Abort(f"{what}: sum(age_hist) != codebook_admitted")
    if sum(obj["best_age_hist"]) != obj["codebook_applicable"]:
        raise Abort(f"{what}: sum(best_age_hist) != codebook_applicable")
    d = obj["denom_bits"]
    # Probe division order: double(incr)/double(denom)*100 (printf %.6f).
    # Python format is round-half-even, C printf round-half-away on
    # exact binary ties: flagged ambiguity, exact ties abort here.
    _pct_text(line, "incremental_pct",
              f"{(obj['incremental_bits']/d*100 if d else 0.0):.6f}", what)
    _pct_text(line, "form0_pct",
              f"{((d-obj['form0_bits'])/d*100 if d else 0.0):.6f}", what)
    return obj

def check_probe_stdout(text):
    """Exactly 5 LF lines (DESIGN s7.1). Returns record dict."""
    if type(text) is bytes:
        try: text = text.decode("utf-8")
        except UnicodeDecodeError: raise Abort("stdout: not UTF-8")
    if "\r" in text or not text.endswith("\n"):
        raise Abort("stdout: not LF-terminated / CR present")
    lines = text[:-1].split("\n")
    if len(lines) != 5 or any(not ln for ln in lines):
        raise Abort(f"stdout: {len(lines)} lines, want exactly 5 non-blank")
    hdr, counts, frame, track, gate = (strict_loads(ln) for ln in lines)
    _exact_order(hdr, STDOUT_HEADER, "stdout.header")
    if type(hdr["split"]) is not str or not hdr["split"]:
        raise Abort("stdout.header.split")
    _nonneg_ints(hdr, STDOUT_HEADER[1:-1], "stdout.header")
    if type(hdr["gate_labelled"]) is not bool:
        raise Abort("stdout.header.gate_labelled: not bool")
    _exact_order(counts, STDOUT_COUNTS, "stdout.counts")
    _nonneg_ints(counts, STDOUT_COUNTS, "stdout.counts")
    _check_agg(frame, lines[2], "frame", "stdout.frame")
    _check_agg(track, lines[3], "track", "stdout.track")
    _exact_order(gate, GATE_FIELDS, "stdout.gate")
    if gate["gate"] != "frame_incremental_pct>=0.03" or \
            gate["note"] != "pass authorises whole-file 20s trial only":
        raise Abort("stdout.gate: literal mismatch")
    if type(gate["pass"]) is not bool:
        raise Abort("stdout.gate.pass: not bool")
    d = frame["denom_bits"]
    _pct_text(lines[4], "frame_incremental_pct",
              f"{(frame['incremental_bits']/d*100 if d else 0.0):.6f}",
              "stdout.gate")
    return {"header": hdr, "counts": counts, "frame": frame,
            "track": track, "gate": gate}

def _opt_bits(v, what):
    if v is not None and (not is_int(v) or v < 0):
        raise Abort(f"{what}: not int|null >=0")

def check_per_leaf_text(text):
    """21-field rows (DESIGN s7.2). Empty text = 0 rows (partial)."""
    if type(text) is bytes:
        try: text = text.decode("utf-8")
        except UnicodeDecodeError: raise Abort("per-leaf: not UTF-8")
    if text == "":
        return []
    if "\r" in text or not text.endswith("\n"):
        raise Abort("per-leaf: not LF-terminated / CR present")
    rows, prev_key = [], None
    for ln in text[:-1].split("\n"):
        if not ln:
            raise Abort("per-leaf: blank line")
        r = strict_loads(ln)
        _exact_order(r, ROW_FIELDS, "per-leaf row")
        if type(r["track"]) is not str or not r["track"]:
            raise Abort("per-leaf.track")
        _nonneg_ints(r, ["frame","stream","seg_off","frame_samples",
                         "header_frame_samples","order","shift",
                         "n_primary","base_bits","union_frame_bits",
                         "union_track_bits","incr_frame_bits",
                         "incr_track_bits"], "per-leaf")
        if not is_int(r["seg_len"]) or r["seg_len"] < 1:
            raise Abort("per-leaf.seg_len < 1")
        for scope in ("frame","track"):
            _opt_bits(r[f"inherit_{scope}_bits"], f"inherit_{scope}")
            _opt_bits(r[f"codebook_{scope}_bits"], f"codebook_{scope}")
            age = r[f"codebook_{scope}_age"]
            if (r[f"codebook_{scope}_bits"] is None) != (age is None):
                raise Abort(f"per-leaf: codebook_{scope} bits/age pairing")
            if age is not None and (not is_int(age)
                                    or not (2 <= age <= 32)):
                raise Abort(f"per-leaf: codebook_{scope}_age not in 2..32")
            # Recompute union/incr exactly as analyzer add() does.
            base = r["base_bits"]
            inh, cod = r[f"inherit_{scope}_bits"], r[f"codebook_{scope}_bits"]
            form0 = base if inh is None else min(base, inh)
            uni = form0 if cod is None else min(form0, cod)
            if r[f"union_{scope}_bits"] != uni or \
                    r[f"incr_{scope}_bits"] != form0 - uni:
                raise Abort(f"per-leaf: union/incr_{scope} != recomputed")
        key = (r["track"], r["frame"], r["stream"], r["seg_off"])
        if prev_key is not None and key <= prev_key:
            raise Abort("per-leaf: rows not strictly increasing "
                        "(unsorted or duplicate key)")
        prev_key = key
        rows.append(r)
    return rows

def _check_finish(obj, what):
    _exact_set(obj, FINISH_FIELDS, what)
    _nonneg_ints(obj, [f for f in FINISH_FIELDS if f not in
                       ("incremental_pct","form0_pct","age_hist",
                        "best_age_hist","incremental_bits")], what)
    if not is_int(obj["incremental_bits"]) or \
            obj["incremental_bits"] != obj["form0_bits"] - obj["union_bits"]:
        raise Abort(f"{what}: incremental != form0-union")
    if not (obj["union_bits"] <= obj["form0_bits"] <= obj["denom_bits"]):
        raise Abort(f"{what}: union<=form0<=denom violated")
    for f in ("age_hist","best_age_hist"):
        h = obj[f]
        if type(h) is not list or len(h) != 31 or \
                any(not is_int(v) or v < 0 for v in h):
            raise Abort(f"{what}.{f}: not [31 non-neg int]")
    if sum(obj["age_hist"]) != obj["codebook_admitted"] or \
            sum(obj["best_age_hist"]) != obj["codebook_applicable"]:
        raise Abort(f"{what}: hist sums != admitted/applicable")
    d = obj["denom_bits"]
    # Analyzer division order: 100.0*incr/denom. Exact float equality:
    # json.dumps repr round-trips doubles exactly.
    for f, want in (("incremental_pct",
                     100.0*obj["incremental_bits"]/d if d else 0.0),
                    ("form0_pct",
                     100.0*(d-obj["form0_bits"])/d if d else 0.0)):
        if not _is_num(obj[f]) or float(obj[f]) != want:
            raise Abort(f"{what}.{f} != analyzer recomputation")
    return obj

def check_analyzer_text(text):
    """Analyzer output (DESIGN s7.3). Field order insignificant."""
    if type(text) is bytes:
        try: text = text.decode("utf-8")
        except UnicodeDecodeError: raise Abort("analyzer: not UTF-8")
    if "\r" in text or not text.endswith("\n"):
        raise Abort("analyzer: not LF-terminated / CR present")
    obj = strict_loads(text)
    _exact_set(obj, ANALYZER_FIELDS, "analyzer")
    _nonneg_ints(obj, ["rows","tracks_with_incr_gt0","tracks_total"],
                 "analyzer")
    if obj["tracks_with_incr_gt0"] > obj["tracks_total"]:
        raise Abort("analyzer: tracks_with_incr_gt0 > tracks_total")
    _check_finish(obj["frame"], "analyzer.frame")
    _check_finish(obj["track"], "analyzer.track")
    total_incr = obj["frame"]["incremental_bits"]
    top = obj["top_tracks"]
    if type(top) is not list or len(top) > 10:
        raise Abort("analyzer.top_tracks: not list <=10")
    if len(top) != min(10, obj["tracks_total"]):
        raise Abort("analyzer.top_tracks: length != min(10,tracks_total)")
    prev = None
    for t in top:
        _exact_set(t, ["track","incr_frame_bits","denom_bits",
                       "share_of_incr"], "analyzer.top_tracks[]")
        if type(t["track"]) is not str or not t["track"]:
            raise Abort("analyzer.top_tracks.track")
        if not is_int(t["incr_frame_bits"]) or \
                not is_int(t["denom_bits"]) or t["denom_bits"] < 0:
            raise Abort("analyzer.top_tracks bits")
        want = t["incr_frame_bits"]/total_incr if total_incr else 0.0
        if not _is_num(t["share_of_incr"]) or \
                float(t["share_of_incr"]) != want:
            raise Abort("analyzer.top_tracks.share_of_incr")
        cur = (-t["incr_frame_bits"], t["track"])
        if prev is not None and cur < prev:
            raise Abort("analyzer.top_tracks: order (decr incr, "
                        "ties alphabetical)")
        prev = cur
    want_max = (top[0]["incr_frame_bits"]/total_incr
                if top and total_incr else 0.0)
    if not _is_num(obj["max_track_share_of_incr"]) or \
            float(obj["max_track_share_of_incr"]) != want_max:
        raise Abort("analyzer.max_track_share_of_incr")
    for f in ("strata_by_header_frame_samples",
              "strata_by_frame_samples"):
        s = obj[f]
        if type(s) is not dict:
            raise Abort(f"analyzer.{f}: not object")
        for k, v in s.items():
            if not re.fullmatch(r'0|[1-9]\d*', k):
                raise Abort(f"analyzer.{f}: non-decimal key {k!r}")
            _check_finish(v, f"analyzer.{f}[{k}]")
    if not _is_num(obj["gate_frame_pct"]) or \
            float(obj["gate_frame_pct"]) != \
            float(obj["frame"]["incremental_pct"]):
        raise Abort("analyzer.gate_frame_pct != frame pct")
    if type(obj["gate_pass_ge_0.03pct"]) is not bool or \
            obj["gate_pass_ge_0.03pct"] != \
            (float(obj["gate_frame_pct"]) >= 0.03):
        raise Abort("analyzer.gate_pass_ge_0.03pct")
    return obj

# --- meta schema 1 (DESIGN s7.4) ---
_LABEL_RE = re.compile(r'[A-Za-z0-9._/-]+')
def check_label(label, what="label"):
    if type(label) is not str or not _LABEL_RE.fullmatch(label) or \
            label.startswith("/") or ".." in label:
        raise Abort(f"{what}: bad label {label!r}")
    return label

def _check_invocation(inv, what):
    if inv is None:
        return None
    _exact_order(inv, INVOCATION_FIELDS, what)
    argv = inv["argv"]
    if type(argv) is not list or not argv or \
            any(type(a) is not str for a in argv):
        raise Abort(f"{what}.argv")
    for a in argv:  # redacted: no absolute path survives (s8.6)
        if a.startswith("/") or re.search(r'(^|[\s:=])/(home|tmp|usr|var)/', a):
            raise Abort(f"{what}.argv: unredacted absolute path {a!r}")
    env = inv["env"]
    if type(env) is not dict or \
            [k for k in ENV_ORDER if k in env] != list(env) or \
            any(type(v) is not str for v in env.values()):
        raise Abort(f"{what}.env: keys/order/values")
    if not is_int(inv["exit_code"]):
        raise Abort(f"{what}.exit_code: not int")
    if not _is_num(inv["wall_s"]) or float(inv["wall_s"]) < 0:
        raise Abort(f"{what}.wall_s")
    if not is_int(inv["peak_rss_kib"]) or inv["peak_rss_kib"] <= 0:
        raise Abort(f"{what}.peak_rss_kib: not int > 0")
    m = inv["peak_rss_method"]
    if m not in ("rusage_children","cgroup_peak") and not (
            type(m) is str and re.fullmatch(r'proc_poll:[1-9]\d*', m)):
        raise Abort(f"{what}.peak_rss_method")
    return inv

def check_meta(obj, text=None):
    """Meta dict (+ optional raw text for wall_s 6-decimal check)."""
    if type(obj) is not dict:
        raise Abort("meta: not object")
    keys = list(obj)
    want_no_compile = META_FIELDS + ["probe","analyzer"]
    want_compile = META_FIELDS + ["compile","probe","analyzer"]
    if keys not in (want_no_compile, want_compile):
        raise Abort("meta: key set/order != schema 1")
    if obj["schema"] != 1 or not is_int(obj["schema"]):
        raise Abort("meta.schema != 1")
    if obj["stage"] not in STAGES:
        raise Abort("meta.stage")
    ts = obj["created_utc"]
    if type(ts) is not str or not re.fullmatch(
            r'\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z', ts):
        raise Abort("meta.created_utc format")
    try:
        datetime.strptime(ts, "%Y-%m-%dT%H:%M:%SZ").replace(
            tzinfo=timezone.utc)
    except ValueError:
        raise Abort("meta.created_utc: invalid date")
    if type(obj["pinned_commit"]) is not str or not re.fullmatch(
            r'[0-9a-f]{40}', obj["pinned_commit"]):
        raise Abort("meta.pinned_commit: not 40 lowercase hex")
    for f in ("splits_sha256","dump_set_sha256","wrapper_sha256"):
        if type(obj[f]) is not str or not re.fullmatch(
                r'[0-9a-f]{64}', obj[f]):
            raise Abort(f"meta.{f}: not 64 lowercase hex")
    if obj["binary_sha256"] is not None and not (
            type(obj["binary_sha256"]) is str and re.fullmatch(
                r'[0-9a-f]{64}', obj["binary_sha256"])):
        raise Abort("meta.binary_sha256")
    for f in ("compiler_version","compile_flags","python_version",
              "git_status_porcelain"):
        if type(obj[f]) is not str:
            raise Abort(f"meta.{f}: not str")
    if type(obj["attempt_valid"]) is not bool:
        raise Abort("meta.attempt_valid: not bool")
    check_label(obj["splits_label"], "meta.splits_label")
    check_label(obj["dumpdir_label"], "meta.dumpdir_label")
    if not is_int(obj["dump_count"]) or obj["dump_count"] < 0:
        raise Abort("meta.dump_count")
    if not is_int(obj["dump_effort"]) or not (0 <= obj["dump_effort"] <= 10):
        raise Abort("meta.dump_effort")
    for f in ("compile","probe","analyzer"):
        if f in obj:
            _check_invocation(obj[f], f"meta.{f}")
            if f in ("probe","analyzer") and obj[f] is not None and \
                    obj[f]["peak_rss_method"] != "rusage_children":
                raise Abort(f"meta.{f}: method must be rusage_children")
    if text is not None:
        present = sum(1 for f in ("compile","probe","analyzer")
                      if obj.get(f) is not None)
        found = re.findall(r'"wall_s": (\d+\.\d{6})(?=[,\n])', text)
        if len(found) != present or \
                len(re.findall(r'"wall_s":', text)) != present:
            raise Abort("meta.wall_s: not exactly six decimals")
        invs = [obj[f] for f in ("compile","probe","analyzer")
                if obj.get(f) is not None]
        for txt, inv in zip(found, invs):
            if abs(float(txt) - float(inv["wall_s"])) > 1e-9:
                raise Abort("meta.wall_s text/value mismatch")
    return obj

def check_meta_text(text):
    if type(text) is bytes:
        text = text.decode("utf-8")
    if "\r" in text or not text.endswith("\n") or text.endswith("\n\n"):
        raise Abort("meta: LF / single final newline")
    return check_meta(strict_loads(text), text)

def serialize_meta(meta):
    """json indent=2, ensure_ascii=False, wall_s six decimals, LF."""
    check_meta(meta)
    import copy
    m = copy.deepcopy(meta)
    placeholders = {}
    for i, f in enumerate(("compile","probe","analyzer")):
        if m.get(f) is not None:
            ph = f"__WALL_S_{i}__"
            placeholders[ph] = f"{float(m[f]['wall_s']):.6f}"
            m[f]["wall_s"] = ph
    text = json.dumps(m, indent=2, ensure_ascii=False)
    for ph, val in placeholders.items():
        text = text.replace(f'"{ph}"', val)
    return text + "\n"

def redact_bytes(data, replacements):
    """Exact replacements, longest first (DESIGN s8.6). Bytes in/out."""
    if type(data) is str:
        data = data.encode()
    for src, dst in sorted(replacements, key=lambda p: -len(p[0])):
        if src:
            data = data.replace(src.encode(), dst.encode())
    return data

# ===== effort.py =====
"""Wave191: uniform-effort header read + streaming dump validation.

DESIGN s4: header of all dumps, effort JSON int identical across
all, equal to constants dump_effort; absent/non-uniform/mismatch =
pre-compile abort. Header-only read is bounded (1 MiB first line);
full validation streams line by line, one track's leaves in memory.
"""
import os, stat


HEADER_LINE_CAP = 1 << 20  # [PROPOSED] bound; genuine header ~200 B

def _open_regular(path):
    try:
        fd = os.open(os.fsencode(path), os.O_RDONLY | os.O_NOFOLLOW
                     | getattr(os, "O_NONBLOCK", 0))
    except OSError as e:
        raise Abort(f"dump open (symlink/missing?): {e.strerror or e}")
    st = os.fstat(fd)
    if not stat.S_ISREG(st.st_mode):
        os.close(fd)
        raise Abort(f"dump not regular file: {path!r}")
    return fd

def read_header_only(path):
    """First line only, strict; returns validated header dict."""
    fd = _open_regular(path)
    try:
        buf = b""
        while b"\n" not in buf and len(buf) <= HEADER_LINE_CAP:
            chunk = os.read(fd, 65536)
            if not chunk:
                break
            buf += chunk
    finally:
        os.close(fd)
    if b"\n" not in buf:
        raise Abort("dump header: no LF within cap / empty file")
    line = buf.split(b"\n", 1)[0]
    if b"\r" in line or not line:
        raise Abort("dump header: CR/blank first line")
    try:
        text = line.decode("utf-8")
    except UnicodeDecodeError:
        raise Abort("dump header: not UTF-8")
    return validate_header(strict_loads(text))

def uniform_dump_effort(dumpdir, filenames, expect_effort=None):
    """Effort identical across all named dumps; abort otherwise."""
    if not filenames:
        raise Abort("uniform effort: no dumps")
    efforts = []
    for name in filenames:
        h = read_header_only(os.path.join(dumpdir, name))
        efforts.append(h["effort"])  # validate_header: int 0..10
    if len(set(efforts)) != 1:
        raise Abort(f"dump effort non-uniform: {sorted(set(efforts))}")
    if expect_effort is not None:
        if not is_int(expect_effort):
            raise Abort("constants dump_effort: not int (blank?)")
        if efforts[0] != expect_effort:
            raise Abort(f"dump effort {efforts[0]} != constants "
                        f"{expect_effort}")
    return efforts[0]

def stream_validate_dump(path, expect_effort=None):
    """Streaming equivalent of read_dump_text + partition counts.

    Returns (header, partition_counts, nlms_shape) where
    nlms_shape is "nlms9"/"nlms10" (None for a header-only
    dump); mixed nlms shapes within the dump abort, as in
    read_dump_text. Leaves of one track are held
    (replicate_partition needs them); arrays are extent-capped by
    validate_leaf. Leaf-count cap 2^24 per DESIGN s6.4 COUNT_CAP [P].
    """
    fd = _open_regular(path)
    leaves, header, n, nlms_shape = [], None, 0, None
    try:
        with os.fdopen(fd, "rb") as fh:
            for raw in fh:
                n += 1
                if not raw.endswith(b"\n") or b"\r" in raw:
                    raise Abort("dump line not LF-terminated / CR [P]")
                line = raw[:-1]
                if not line:
                    raise Abort("dump blank line")
                try:
                    text = line.decode("utf-8")
                except UnicodeDecodeError:
                    raise Abort("dump line not UTF-8")
                obj = strict_loads(text)
                if header is None:
                    header = validate_header(obj)
                    if expect_effort is not None and \
                            header["effort"] != expect_effort:
                        raise Abort("effort mismatch/non-uniform")
                    continue
                if type(obj) is dict and obj.get("type") == "header":
                    raise Abort("second header")
                leaf_shape = _nlms_emission_shape(obj)
                if leaf_shape is not None:
                    if nlms_shape is None: nlms_shape = leaf_shape
                    elif leaf_shape != nlms_shape:
                        raise Abort("mixed nlms9/nlms10 "
                                    "shapes in dump")
                validate_leaf(obj, header)
                check_leaf_equivalence(text, obj)
                leaves.append(obj)
                if len(leaves) > (1 << 24):
                    raise Abort("COUNT_CAP leaves per dump [P]")
    except Abort:
        raise
    except OSError as e:
        raise Abort(f"dump read: {e.strerror or e}")
    if header is None:
        raise Abort("empty dump")
    return header, replicate_partition(leaves), nlms_shape

# ===== cross_stage.py =====
"""Wave191 V5: validity checklist, cross-stage, reporting audit.

DESIGN s8.3/s10 + wave188 s2.2 replay closure (RECOMMENDED closure,
marked as such; Greg decided form-2 A fix+re-register 2026-12-26,
replay-gate ratification still amendment business):
  replay_unverified == 0 AND validator replay_mismatch ==
  probe replay_mismatch AND mismatch > 0 disclosed verbatim.
  Explicitly NOT replay_mismatch == 0.
"""
from collections import Counter



# Greg 2026-12-26: Form-2 A fix + re-register. Constants must record
# exactly this arm; any other value = verdict under wrong arm.
EXPECTED_ACCOUNTING_ARM = "fix+re-register"
REPLAY_DISCLOSURE = (
    "replay_mismatch>0 disclosed: dump coded_residuals predate the "
    "current NLMS cascade and are diagnostic only; base bits use the "
    "current cascade on primary residuals; stream-1 cross context is "
    "conditioned on stale dump coded residuals. Mismatch does not "
    "exclude leaves and is not a kill (wave188 s2.2).")

_STAGE_TOPK = {"calib3": 3, "gate-topk3": 3, "gate-topk8": 8}
_STAGE_TRACKS = {"calib3": 3, "gate-topk3": 105, "gate-topk8": 105}
_AGG_CMP = ["denom_bits","form0_bits","union_bits","incremental_bits",
            "leaves","inherit_applicable","codebook_applicable",
            "codebook_admitted","codebook_wins_base","age_hist",
            "best_age_hist"]

def stage_verdict(incr, denom):
    return integer_verdict(incr, denom)  # pass|near_miss|kill|invalid

def _agg_from_rows(rows, scope):
    """Analyzer add()/finish() integer fields recomputed from
    per-leaf rows (wave203): probe/analyzer aggregates that do
    not match their own rows are not self-consistent, however
    exactly probe and analyzer agree with each other."""
    agg = {"denom_bits": 0, "form0_bits": 0, "union_bits": 0,
           "leaves": 0, "inherit_applicable": 0,
           "codebook_applicable": 0, "codebook_admitted": 0,
           "codebook_wins_base": 0, "age_hist": [0] * 31,
           "best_age_hist": [0] * 31}
    for r in rows:
        base = r["base_bits"]
        inh = r[f"inherit_{scope}_bits"]
        cod = r[f"codebook_{scope}_bits"]
        age = r[f"codebook_{scope}_age"]
        form0 = base if inh is None else min(base, inh)
        if inh is not None:
            agg["inherit_applicable"] += 1
        union = form0
        if cod is not None:
            union = min(form0, cod)
            agg["codebook_applicable"] += 1
            if cod < base:
                agg["codebook_wins_base"] += 1
            agg["best_age_hist"][age - 2] += 1
            if cod < form0:
                agg["codebook_admitted"] += 1
                agg["age_hist"][age - 2] += 1
        agg["denom_bits"] += base
        agg["form0_bits"] += form0
        agg["union_bits"] += union
        agg["leaves"] += 1
    agg["incremental_bits"] = agg["form0_bits"] - agg["union_bits"]
    return agg

def _rows_agg_reasons(rows, frame, track, analyzer_rec):
    """Reasons probe/analyzer aggregates, track summary, or
    strata do not recompute from rows; [] iff fully consistent.
    Rows/analyzer are schema-validated by callers first."""
    reasons = []
    for scope, agg in (("frame", frame), ("track", track)):
        want = _agg_from_rows(rows, scope)
        for who, got in (("probe", agg),
                         ("analyzer", analyzer_rec[scope])):
            for f in _AGG_CMP:
                if got[f] != want[f]:
                    reasons.append(
                        f"{who}.{scope} aggregate != rows ({f})")
                    break
    per_track = {}
    for r in rows:
        slot = per_track.setdefault(r["track"], [0, 0])
        slot[0] += r["incr_frame_bits"]
        slot[1] += r["base_bits"]
    if analyzer_rec["tracks_total"] != len(per_track):
        reasons.append("analyzer.tracks_total != rows")
    if analyzer_rec["tracks_with_incr_gt0"] != sum(
            1 for incr, _ in per_track.values() if incr > 0):
        reasons.append("analyzer.tracks_with_incr_gt0 != rows")
    ranked = sorted(per_track.items(),
                    key=lambda kv: (-kv[1][0], kv[0]))[:10]
    if [(t["track"], t["incr_frame_bits"], t["denom_bits"])
            for t in analyzer_rec["top_tracks"]] != \
            [(name, incr, denom) for name, (incr, denom)
             in ranked]:
        reasons.append("analyzer.top_tracks != rows")
    for field, key in (
            ("strata_by_header_frame_samples",
             "header_frame_samples"),
            ("strata_by_frame_samples", "frame_samples")):
        groups = {}
        for r in rows:
            groups.setdefault(str(r[key]), []).append(r)
        want = {k: _agg_from_rows(v, "frame")
                for k, v in groups.items()}
        got = analyzer_rec[field]
        if set(got) != set(want) or any(
                got[k][f] != want[k][f]
                for k in want for f in _AGG_CMP):
            reasons.append(f"analyzer.{field} != rows")
    return reasons

def validity_checklist(stage, stdout_rec, rows, analyzer_rec, meta,
                       validator_counts=None, constants=None,
                       exit_codes=None):
    """DESIGN s10. Returns (valid, reasons, disclosures)."""
    reasons, disclosures = [], []
    if stage not in STAGES:
        return False, [f"unknown stage {stage!r}"], disclosures
    if exit_codes is not None:
        for who in ("probe","analyzer"):
            if exit_codes.get(who) != 0:
                reasons.append(f"{who} exit_code != 0")
    hdr, counts = stdout_rec["header"], stdout_rec["counts"]
    frame, track = stdout_rec["frame"], stdout_rec["track"]
    if hdr["split"] != "heldout" or hdr["stride"] != 1 or \
            hdr["threads"] != 2 or hdr["topk"] != _STAGE_TOPK[stage]:
        reasons.append("stdout header split/stride/threads/topk")
    want_labelled = stage != "calib3"
    if hdr["gate_labelled"] is not want_labelled:
        reasons.append("gate_labelled wrong for stage")
    if hdr["split_entries"] != 105 or hdr["dumps_present"] != 105:
        reasons.append("split_entries/dumps_present != 105")
    if hdr["tracks_to_run"] != _STAGE_TRACKS[stage] or \
            counts["tracks_done"] != _STAGE_TRACKS[stage]:
        reasons.append("tracks_to_run/done wrong for stage")
    for f in ("header_version_bad","primary_mismatch",
              "dump_order_violations"):
        if counts[f] != 0:
            reasons.append(f"counts.{f} != 0")
    if counts["usable_leaves"] != counts["scored_usable"]:
        reasons.append("usable != scored_usable (stride 1)")
    if frame["denom_bits"] <= 0:
        reasons.append("frame denom_bits <= 0")
    n = len(rows)
    if not (n == counts["scored_usable"] == analyzer_rec["rows"]
            == frame["leaves"] == track["leaves"]):
        reasons.append("rows/scored/analyzer/leaves count drift")
    for scope, agg in (("frame", frame), ("track", track)):
        a = analyzer_rec[scope]
        for f in _AGG_CMP:
            if a[f] != agg[f]:
                reasons.append(f"analyzer.{scope}.{f} != probe")
    reasons += _rows_agg_reasons(rows, frame, track, analyzer_rec)
    row_tracks = {r["track"] for r in rows}
    if len(row_tracks) > _STAGE_TRACKS[stage]:
        reasons.append("row tracks > tracks for stage")
    if stage == "calib3" and constants is not None and \
            constants.get("calib3"):
        calib_bases = {name[:-len(".jsonl")]
                       for name, _ in constants["calib3"]}
        if not row_tracks <= calib_bases:
            reasons.append("calib3 row tracks outside calib-3")
    if meta is not None:
        try:
            check_meta(meta)
        except Abort as e:
            reasons.append(f"meta: {e}")
        if meta.get("stage") != stage:
            reasons.append("meta.stage != stage")
        if meta.get("git_status_porcelain") != "":
            reasons.append("meta.git_status_porcelain != ''")
        # Wave199: an attempt the parent declared invalid (post-
        # invocation drift, validator-count mismatch -- reasons not
        # re-derivable from artefacts) records attempt_valid=false
        # and must never resurrect as a valid prior (precalib twin,
        # wave195). Only JSON true counts.
        if meta.get("attempt_valid") is not True:
            reasons.append("meta.attempt_valid is not true")
        if meta.get("compile_flags") != COMPILE_FLAGS:
            reasons.append("meta.compile_flags != pinned flags")
        if not (type(meta.get("binary_sha256")) is str and
                re.fullmatch(r'[0-9a-f]{64}', meta["binary_sha256"])):
            reasons.append("meta.binary_sha256 not 64 hex")
        if not meta.get("compiler_version") or \
                not meta.get("python_version"):
            reasons.append("meta compiler/python version empty")
        if constants is not None:
            for mf, cf in (("pinned_commit","pinned_commit"),
                           ("splits_label","splits_label"),
                           ("splits_sha256","splits_sha256"),
                           ("dumpdir_label","dumpdir_label"),
                           ("dump_set_sha256","dump_set_sha256"),
                           ("dump_count","dump_count"),
                           ("dump_effort","dump_effort")):
                if meta.get(mf) != constants.get(cf):
                    reasons.append(f"meta.{mf} != constants")
    if constants is not None and \
            constants.get("accounting_arm") != EXPECTED_ACCOUNTING_ARM:
        reasons.append("accounting_arm != fix+re-register "
                       "(verdict under wrong arm invalid)")
    if validator_counts is not None:
        vc_counts = validator_counts
        if vc_counts.get("replay_unverified", 0) != 0:
            reasons.append("replay_unverified != 0")
        if vc_counts.get("excluded_guard") != counts["excluded_guard"]:
            reasons.append("validator excluded_guard != probe")
        if vc_counts.get("primary_mismatch") != \
                counts["primary_mismatch"]:
            reasons.append("validator primary_mismatch != probe")
        # Replay closure: count equality + disclosure, NOT ==0.
        if vc_counts.get("replay_mismatch") != counts["replay_mismatch"]:
            reasons.append("validator replay_mismatch != probe "
                           "(count equality required)")
    if counts["replay_mismatch"] > 0:
        disclosures.append(
            f"replay_mismatch={counts['replay_mismatch']}: "
            + REPLAY_DISCLOSURE)
    return (not reasons), reasons, disclosures

def _row_key(r):
    return (r["track"], r["frame"], r["stream"], r["seg_off"])

def cross_stage_consistency(calib=None, gate=None, topk8=None):
    """DESIGN s8.3. Each arg: {rows, stdout, meta} or None.

    Returns (ok, reasons). Calib rows exact multiset subset of gate;
    gate/topk8 denom/form0/leaves/inherit_applicable + per-row
    base/inherit identical, codebook/incremental monotone; meta
    equality except stage/created_utc/invocations.
    """
    reasons = []
    if calib is not None and gate is not None:
        c = Counter(tuple(sorted(r.items())) for r in calib["rows"])
        g = Counter(tuple(sorted(r.items())) for r in gate["rows"])
        if c - g:
            reasons.append("calib rows not exact multiset subset of gate")
    if gate is not None and topk8 is not None:
        gf, tf = gate["stdout"]["frame"], topk8["stdout"]["frame"]
        gt, tt = gate["stdout"]["track"], topk8["stdout"]["track"]
        for f in ("denom_bits","form0_bits","leaves",
                  "inherit_applicable"):
            if gf[f] != tf[f] or gt[f] != tt[f]:
                reasons.append(f"gate/topk8 {f} drift")
        if tf["incremental_bits"] < gf["incremental_bits"] or \
                tt["incremental_bits"] < gt["incremental_bits"]:
            reasons.append("topk8 incremental < gate (non-monotone)")
        grow = {_row_key(r): r for r in gate["rows"]}
        trow = {_row_key(r): r for r in topk8["rows"]}
        if set(grow) != set(trow):
            reasons.append("gate/topk8 row key sets differ")
        else:
            for k in grow:
                a, b = grow[k], trow[k]
                for f in ("base_bits","inherit_frame_bits",
                          "inherit_track_bits","seg_len","n_primary"):
                    if a[f] != b[f]:
                        reasons.append(f"gate/topk8 row {f} drift at {k}")
                        break
                for scope in ("frame","track"):
                    ca, cb = a[f"codebook_{scope}_bits"], \
                        b[f"codebook_{scope}_bits"]
                    if ca is not None and (cb is None or cb > ca):
                        reasons.append(
                            f"codebook_{scope} non-monotone at {k}")
                    if b[f"incr_{scope}_bits"] < a[f"incr_{scope}_bits"]:
                        reasons.append(
                            f"incr_{scope} non-monotone at {k}")
    metas = [x["meta"] for x in (calib, gate, topk8)
             if x is not None and x.get("meta") is not None]
    if len(metas) > 1:
        base = {k: v for k, v in metas[0].items()
                if k not in ("stage","created_utc","compile",
                             "probe","analyzer")}
        for m in metas[1:]:
            other = {k: v for k, v in m.items()
                     if k not in ("stage","created_utc","compile",
                                  "probe","analyzer")}
            if other != base:
                reasons.append("cross-stage meta inequality")
    return (not reasons), reasons

def reporting_audit(stage, stdout_rec, validator_counts, constants,
                    disclosures=()):
    """Audit record: zeros shown, arm verbatim, disclosures verbatim."""
    counts = stdout_rec["counts"]
    frame = stdout_rec["frame"]
    audit = {
        "stage": stage,
        "accounting_arm": (constants or {}).get("accounting_arm"),
        "counts": {f: counts[f] for f in STDOUT_COUNTS},
        "validator_counts": dict(validator_counts or {}),
        "frame_denom_bits": frame["denom_bits"],
        "frame_incremental_bits": frame["incremental_bits"],
        "verdict": (stage_verdict(frame["incremental_bits"],
                                     frame["denom_bits"])
                    if stage != "calib3" else None),
        "disclosures": list(disclosures),
    }
    if counts["replay_mismatch"] > 0 and not any(
            "replay_mismatch" in d for d in audit["disclosures"]):
        audit["disclosures"].append(
            f"replay_mismatch={counts['replay_mismatch']}: "
            + REPLAY_DISCLOSURE)
    if audit["accounting_arm"] != EXPECTED_ACCOUNTING_ARM:
        audit["verdict"] = "invalid_wrong_arm"
    return audit

# ===== wrapper_mechanics.py =====
"""Wave191 V4: wrapper mechanics (DESIGN s1/s2/s8/s9, mock-tested).

Parent + measurement child with injectable dependencies so tests use
mock children only (never the real probe). Exit codes: 0 valid,
3 invalid attempt (files written), 4 pre-invocation abort (no files,
no suffix consumed), 2 usage.
"""
import hashlib, json, os, re, resource, signal, subprocess, sys, time
from datetime import datetime, timezone


GIB = 1 << 30
# F4 MemAvailable floors (wave389; see header). Compile
# 1.25 GiB ~= 1.64x measured compile peak RSS 817452 KiB;
# probe 256 MiB ~= 7.9x measured probe peak RSS 33196 KiB;
# analyzer 256 MiB ~= 9.6x measured analyzer RSS 27204 KiB.
# Validator-start floor stays GIB at its check site.
COMPILE_FLOOR_BYTES = 5 * GIB // 4
PROBE_FLOOR_BYTES = GIB // 4
ANALYZER_FLOOR_BYTES = GIB // 4
CONSTANT_KEYS = ["pinned_commit","splits_label","splits_sha256",
                 "dumpdir_label","dump_set_sha256","dump_count",
                 "total_dump_bytes","calib3","dump_effort",
                 "compile_rss_method","residual_bound",
                 "accounting_arm","precalib"]
COMPILE_FLAGS = "-O3 -fopenmp -std=c++20 -I core/include"

def check_constants_complete(constants):
    """Any blank/None/malformed constant aborts (exit 4 upstream)."""
    for k in CONSTANT_KEYS:
        if constants.get(k) is None or constants.get(k) == "":
            raise Abort(f"constants: {k} unfilled (blank amendment)")
    if not re.fullmatch(r'[0-9a-f]{40}', str(constants["pinned_commit"])):
        raise Abort("constants: pinned_commit not 40 lowercase hex")
    for k in ("splits_sha256","dump_set_sha256"):
        if not re.fullmatch(r'[0-9a-f]{64}', str(constants[k])):
            raise Abort(f"constants: {k} not 64 lowercase hex")
    check_label(constants["splits_label"], "splits_label")
    check_label(constants["dumpdir_label"], "dumpdir_label")
    if constants["dump_count"] != 105:
        raise Abort("constants: dump_count != 105")
    if not is_int(constants["total_dump_bytes"]) or \
            constants["total_dump_bytes"] <= 0:
        raise Abort("constants: total_dump_bytes")
    c3 = constants["calib3"]
    if type(c3) not in (list, tuple) or len(c3) != 3 or any(
            type(p) not in (list, tuple) or len(p) != 2 or
            type(p[0]) is not str or not is_int(p[1]) or p[1] < 0
            for p in c3):
        raise Abort("constants: calib3 shape")
    if not is_int(constants["dump_effort"]) or \
            not (0 <= constants["dump_effort"] <= 10):
        raise Abort("constants: dump_effort")
    m = constants["compile_rss_method"]
    if m not in ("cgroup_peak","rusage_children") and not (
            type(m) is str and re.fullmatch(r'proc_poll:[1-9]\d*', m)):
        raise Abort("constants: compile_rss_method")
    if constants["accounting_arm"] != EXPECTED_ACCOUNTING_ARM:
        raise Abort("constants: accounting_arm != fix+re-register "
                    "(Greg 2026-12-26 Form-2 A)")
    return True

def derive_attempt(existing_names, stage, pinned7):
    """Next n = max existing + 1 (DESIGN s1.1). Malformed a0/a01
    names for this stage/pin abort rather than being ignored."""
    pat = re.compile(r'^inherit-form2-%s-a(\d+)-%s\.' %
                     (re.escape(stage), re.escape(pinned7)))
    best = 0
    for name in existing_names:
        m = pat.match(name)
        if m:
            if m.group(1) != str(int(m.group(1))) or int(m.group(1)) < 1:
                raise Abort(f"malformed attempt name {name!r}")
            best = max(best, int(m.group(1)))
    return best + 1

def stage_filenames(stage, attempt_n, pinned7):
    base = f"inherit-form2-{stage}-a{attempt_n}-{pinned7}"
    return {"stdout": base + ".stdout.jsonl",
            "per_leaf": base + ".per-leaf.jsonl",
            "analyzer": base + ".analyzer.json",
            "stderr": base + ".stderr.txt",
            "meta": base + ".meta.json"}

def parse_memavailable_kib(text):
    for line in text.splitlines():
        if line.startswith("MemAvailable:"):
            parts = line.split()
            if len(parts) == 3 and parts[2] == "kB" and \
                    parts[1].isdigit():
                return int(parts[1])
            raise Abort("meminfo MemAvailable malformed")
    raise Abort("meminfo: no MemAvailable")

def read_memavailable_bytes(path="/proc/meminfo"):
    with open(path) as fh:
        return parse_memavailable_kib(fh.read()) * 1024

def log_floor(log, mem_bytes, floor_bytes, what):
    # F4 R3: mandatory log-only disclosure of executed
    # headroom at probe/analyzer checks; never a refusal
    # beyond check_floor itself.
    log(f"floor check {what}: MemAvailable {mem_bytes} B, "
        f"floor {floor_bytes} B")

def check_floor(mem_bytes, floor_bytes, what):
    if mem_bytes < floor_bytes:
        raise Abort(f"MemAvailable {mem_bytes} < floor {floor_bytes} "
                    f"before {what}")

def gate_floor_bytes(calib_peak_rss_kib):
    return max(GIB // 4, 4 * calib_peak_rss_kib * 1024)

def extrapolation_ok(calib_wall_micro, total_bytes, calib_bytes):
    """wall * total/calib <= 14400 s, exact integers (DESIGN s8.2)."""
    for v in (calib_wall_micro, total_bytes, calib_bytes):
        if not is_int(v) or v < 0:
            raise Abort("extrapolation: non-int/negative input")
    if calib_bytes <= 0:
        raise Abort("extrapolation: calib_bytes <= 0")
    return calib_wall_micro * total_bytes <= 14400 * 10**6 * calib_bytes

def env_compile():
    return {"PATH": "/usr/bin:/bin", "LC_ALL": "C"}
def env_probe():
    return {"PATH": "/usr/bin:/bin", "LC_ALL": "C",
            "OMP_NUM_THREADS": "2"}
def env_analyzer():
    return {"PATH": "/usr/bin:/bin", "LC_ALL": "C",
            "PYTHONUTF8": "1", "PYTHONHASHSEED": "0"}

def compile_argv(pinned7):
    return ["g++","-O3","-fopenmp","-std=c++20","-I","core/include",
            "tools/inherit_extended_probe.cpp","-o",
            f"inherit-form2-{pinned7}"]
def probe_argv(binary, abs_splits, abs_dumpdir, per_leaf_rel, stage):
    argv = [binary, abs_splits, abs_dumpdir, "heldout", "1",
            per_leaf_rel, "--inherit-only", "--topk",
            "8" if stage == "gate-topk8" else "3"]
    if stage == "calib3":
        argv += ["--max-tracks", "3"]
    return argv
def analyzer_argv(per_leaf_rel):
    return ["python3","tools/inherit_extended_analyze.py",per_leaf_rel]
def meta_probe_argv(pinned7, stage, per_leaf_rel):
    argv = ["env:OMP_NUM_THREADS=2", f"inherit-form2-{pinned7}",
            "<splits>", "<dumpdir>", "heldout", "1", per_leaf_rel,
            "--inherit-only", "--topk",
            "8" if stage == "gate-topk8" else "3"]
    if stage == "calib3":
        argv += ["--max-tracks", "3"]
    return argv

def assemble_stderr(compile_bytes, pointer_attempt, probe_bytes,
                    analyzer_bytes, replacements=()):
    """Three sections always (DESIGN s8.6). Exactly one of
    compile_bytes / pointer_attempt must be given."""
    if (compile_bytes is None) == (pointer_attempt is None):
        raise Abort("stderr: compile bytes xor pointer attempt")
    if compile_bytes is None:
        compile_bytes = (f"(compile stderr recorded in the "
                         f"{pointer_attempt} attempt file; "
                         f"not repeated)\n").encode()
    out = b""
    for title, data in (("compile", compile_bytes),
                        ("probe", probe_bytes or b""),
                        ("analyzer", analyzer_bytes or b"")):
        out += f"--- {title} stderr ---\n".encode()
        data = redact_bytes(data, replacements)
        out += data
        if data and not data.endswith(b"\n"):
            out += b"\n"
    return out

def sha256_file(path):
    h = hashlib.sha256()
    fd = os.open(os.fsencode(path), os.O_RDONLY | os.O_NOFOLLOW
                 | getattr(os, "O_NONBLOCK", 0))
    if not stat.S_ISREG(os.fstat(fd).st_mode):
        os.close(fd)
        raise Abort(f"sha256_file: not regular: {path}")
    try:
        while True:
            chunk = os.read(fd, 1 << 20)
            if not chunk:
                break
            h.update(chunk)
    finally:
        os.close(fd)
    return h.hexdigest()

def _write_excl(path, data):
    # os.write may write partially; loop until all bytes are out
    # (a single call silently truncated artefacts on short write).
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o644)
    try:
        view = memoryview(data)
        while view:
            n = os.write(fd, view)
            if n <= 0:
                raise OSError("short write (0 bytes) on " + str(path))
            view = view[n:]
    finally:
        os.close(fd)

# --- measurement child (DESIGN s9) ---
def measure_child(spec):
    """Run exactly one target child in this fresh process.

    spec: argv, env, cwd, stdout_path|None, stderr_path,
    rss_method. SIGINT/SIGTERM forwarded to target PID only; this
    process survives and reports. Returns result dict.
    proc_poll:<ms>: sum of descendant RSS sampled every <ms> from
    before exec to after wait (amendment Execution pins; chosen
    wave 192, no fallback after failure; missed peaks between
    samples are disclosed by the method label itself -- the value
    is a sampled peak, not an exact peak). cgroup_peak aborts.
    """
    method = spec.get("rss_method", "rusage_children")
    poll_ms = None
    if type(method) is str and re.fullmatch(r"proc_poll:[1-9]\d*",
                                             method):
        poll_ms = int(method.split(":", 1)[1])
    elif method != "rusage_children":
        raise Abort(f"rss method {method!r} not implemented; "
                    f"no silent fallback (DESIGN s9)")
    for tok in list(spec.get("argv", [])) + \
            [f"{k}={v}" for k, v in spec.get("env", {}).items()]:
        if "checkpoint" in str(tok).lower():
            raise Abort("checkpointing prohibited in form-2 stages")
    # Artefact opens must not follow a planted symlink (protocol:
    # stage files O_EXCL, symlinks abort): stdout is created
    # exclusively, stderr (mkstemp capture) is NOFOLLOW+regular.
    if spec.get("stdout_path"):
        _fd = os.open(spec["stdout_path"],
                      os.O_WRONLY | os.O_CREAT | os.O_EXCL
                      | os.O_NOFOLLOW, 0o644)
        stdout_fh = os.fdopen(_fd, "wb")
    else:
        stdout_fh = subprocess.DEVNULL
    _fd = os.open(spec["stderr_path"],
                  os.O_WRONLY | os.O_CREAT | os.O_NOFOLLOW
                  | os.O_TRUNC, 0o644)
    _st = os.fstat(_fd)
    if not stat.S_ISREG(_st.st_mode) or _st.st_nlink != 1:
        os.close(_fd)
        raise Abort("stderr_path: not regular single-link file")
    stderr_fh = os.fdopen(_fd, "wb")
    t0 = time.monotonic()
    child = subprocess.Popen(spec["argv"], env=spec["env"],
                             cwd=spec["cwd"], stdout=stdout_fh,
                             stderr=stderr_fh)
    def _forward(signum, frame):
        try:
            os.kill(child.pid, signum)
        except ProcessLookupError:
            pass
    old = {}
    for sig in (signal.SIGINT, signal.SIGTERM):
        old[sig] = signal.signal(sig, _forward)
    sampled_peak_kib = 0
    try:
        if poll_ms is not None:
            while child.poll() is None:
                sampled_peak_kib = max(
                    sampled_peak_kib,
                    _descendant_rss_kib(child.pid))
                time.sleep(poll_ms / 1000.0)
            sampled_peak_kib = max(
                sampled_peak_kib, _descendant_rss_kib(child.pid))
        rc = child.wait()
    finally:
        for sig, h in old.items():
            signal.signal(sig, h)
        if stdout_fh not in (subprocess.DEVNULL,):
            stdout_fh.close()
        stderr_fh.close()
    wall_micro = int(round((time.monotonic() - t0) * 10**6))
    if poll_ms is not None:
        peak = sampled_peak_kib
    else:
        peak = resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss
    return {"exit_code": rc, "wall_s_micro": wall_micro,
            "peak_rss_kib": int(peak), "peak_rss_method": method,
            "target_pid": child.pid}

def _descendant_rss_kib(root_pid):
    """Sum VmRSS (KiB) of root_pid + all descendants, via /proc.
    Processes vanishing mid-scan are skipped (sampled peak)."""
    ppid, rss = {}, {}
    try:
        names = os.listdir("/proc")
    except OSError:
        return 0
    for name in names:
        if not name.isdigit():
            continue
        try:
            with open(f"/proc/{name}/stat", "rb") as fh:
                stat = fh.read()
            # comm may contain spaces/parens: fields after last ')'
            rest = stat[stat.rindex(b")") + 2:].split()
            ppid[int(name)] = int(rest[1])  # ppid is field 4 overall
            with open(f"/proc/{name}/status") as fh:
                for line in fh:
                    if line.startswith("VmRSS:"):
                        rss[int(name)] = int(line.split()[1])
                        break
        except (OSError, ValueError, IndexError):
            continue
    total, frontier = 0, [root_pid]
    seen = set()
    while frontier:
        pid = frontier.pop()
        if pid in seen:
            continue
        seen.add(pid)
        total += rss.get(pid, 0)
        frontier += [c for c, par in ppid.items() if par == pid]
    return total

def measure_via_subprocess(wrapper_path, spec):
    """Parent side: fresh wrapper process per invocation (s1.2).
    Spec via stdin JSON, never argv. Result one JSON line stdout."""
    proc = subprocess.run(
        [sys.executable, wrapper_path, "--measure"],
        input=json.dumps(spec).encode(), stdout=subprocess.PIPE,
        stderr=subprocess.PIPE, env=env_analyzer())
    if proc.returncode != 0:
        raise Abort(f"measurement child failed: "
                    f"{proc.stderr.decode(errors='replace')[:500]}")
    return json.loads(proc.stdout.decode().strip().splitlines()[-1])

# --- stage parent (DESIGN s8) ---
_STAGE_LOCK = ".inherit-form2-parent.lock"

def _with_stage_lock(deps, fn, *args):
    """Exclusive stage lock (wave200 audit): the wave199
    first-valid-binds guard checked prior attempts only at
    parent start and meta is written last, so a second parent
    started while the first was in flight derived the next
    attempt number, saw no valid prior, and ran a repeat valid
    gate (verdict shopping). Hold an O_EXCL lock file in
    stage_dir for the whole parent/precalib run; a stale lock
    after a crash fails closed (operator removes it)."""
    log = deps.get("log", lambda m: print(m, flush=True))
    lock_path = os.path.join(deps["stage_dir"], _STAGE_LOCK)
    try:
        fd = os.open(lock_path, os.O_WRONLY | os.O_CREAT
                     | os.O_EXCL | os.O_NOFOLLOW, 0o644)
    except FileExistsError:
        log("pre-invocation abort: stage lock held "
            "(another parent running or stale lock)")
        return 4
    except OSError:
        if not os.path.isdir(deps["stage_dir"]):
            return fn(*args, deps)  # inner handles absent dir
        raise
    try:
        os.write(fd, str(os.getpid()).encode())
        return fn(*args, deps)
    finally:
        os.close(fd)
        try:
            os.unlink(lock_path)
        except OSError:
            pass

def parent(stage, abs_splits, abs_dumpdir, deps):
    return _with_stage_lock(deps, _parent_inner, stage,
                            abs_splits, abs_dumpdir)

def _parent_inner(stage, abs_splits, abs_dumpdir, deps):
    """deps: constants, repo_root, stage_dir, validator_fn,
    measure_fn(spec)->result+stderr_bytes, mem_reader()->bytes,
    head_fn()->(head,porcelain), versions_fn()->(compiler,python),
    wrapper_sha256, prior_fn(stage)->record|None (valid prior stage
    {meta,stdout,rows,analyzer,attempt_name}), log(msg).
    Returns exit code 0|3|4. Usage (2) handled in main().
    """
    log = deps.get("log", lambda m: print(m, flush=True))
    constants = deps["constants"]
    try:
        if stage not in STAGES:
            raise Abort(f"unknown stage {stage!r}")
        check_constants_complete(constants)
        if not os.path.isabs(abs_splits) or not os.path.isabs(abs_dumpdir):
            raise Abort("splits/dumpdir must be absolute paths")
        pinned7 = constants["pinned_commit"][:7]
        stage_dir = deps["stage_dir"]
        existing = os.listdir(stage_dir) if os.path.isdir(stage_dir) else []
        attempt_n = derive_attempt(existing, stage, pinned7)
        names = stage_filenames(stage, attempt_n, pinned7)
        paths = {k: os.path.join(stage_dir, v) for k, v in names.items()}
        for p in paths.values():
            if os.path.lexists(p):
                raise Abort(f"pre-existing stage file {p}")
        attempt_name = f"{stage}-a{attempt_n}"
        # Wave199: a valid attempt of THIS stage already binds
        # (protocol: first valid gate run is the verdict, no repeat
        # valid run without re-registration). Refuse repeats of
        # calib3/gate-topk3/gate-topk8 alike; invalid attempts
        # (attempt_valid=false) do not block retry.
        if deps["prior_fn"](stage) is not None:
            raise Abort(f"valid {stage} attempt already exists; "
                        "first valid binds, re-registration required")
        # sequencing guards (pre-invocation, exit 4)
        prior_calib = prior_gate = None
        if stage in ("gate-topk3", "gate-topk8"):
            prior_calib = deps["prior_fn"]("calib3")
            if prior_calib is None:
                raise Abort("gate refused: no valid calib3 attempt")
            calib_bytes = sum(s for _, s in constants["calib3"])
            calib_inv = prior_calib["meta"]["probe"]
            wall_micro = int(round(float(calib_inv["wall_s"]) * 10**6))
            if not extrapolation_ok(wall_micro,
                                    constants["total_dump_bytes"],
                                    calib_bytes):
                raise Abort("gate refused: extrapolated wall > 14400 s")
        if stage == "gate-topk8":
            prior_gate = deps["prior_fn"]("gate-topk3")
            if prior_gate is None:
                raise Abort("topk8 refused: no valid gate attempt")
            f = prior_gate["stdout"]["frame"]
            if stage_verdict(f["incremental_bits"],
                                  f["denom_bits"]) != "near_miss":
                raise Abort("topk8 refused: gate verdict not near-miss")
        # Amendment: non-held-out precalib before ANY held-out
        # invocation. Require a fully bound valid precalib record
        # at this pin (meta + artefacts + non-vacuous outputs).
        # Bind it to the validation population re-derived here
        # from the pinned splits (SHA-verified), never to the
        # record's own dump_count/row tracks alone (wave195).
        validation_bases = _validation_bases(abs_splits, constants)
        precalib_rec = _valid_precalib_record(
            stage_dir, constants, deps["wrapper_sha256"],
            deps["repo_root"], validation_bases)
        if precalib_rec is None:
            raise Abort("held-out stage refused: no valid precalib "
                        "attempt at this pin (run precalib first)")
        # Pin rule (header): head_fn enforces HEAD == pin or a
        # descendant differing only in the pin line + stage
        # artefacts, reporting any violation via porcelain.
        head, porcelain = deps["head_fn"]()
        if porcelain != "":
            raise Abort("tree not clean / pin drift "
                        f"(tracked/untracked/shadow): {porcelain}")
        compiler_version, python_version = deps["versions_fn"]()
        check_floor(deps["mem_reader"](), GIB, "validator")
        v = deps["validator_fn"](abs_splits, abs_dumpdir, constants)
        # validator report must match constants (population/effort)
        for k in ("splits_sha256","dump_set_sha256","dump_count",
                  "total_dump_bytes"):
            if v.get(k) != constants[k]:
                raise Abort(f"validator {k} != constants")
        if [(n, s) for n, s in v.get("calib3", [])] != \
                [(n, s) for n, s in constants["calib3"]]:
            raise Abort("validator calib3 != constants")
        if v.get("dump_effort") != constants["dump_effort"]:
            raise Abort("validator dump_effort != constants")
        log(f"validator nlms_shape_files: "
            f"{v.get('nlms_shape_files')}")
        binary_rel = f"inherit-form2-{pinned7}"
        binary = os.path.join(deps["repo_root"], binary_rel)
        need_compile = not os.path.lexists(binary)
        prior_binary_sha, pointer_attempt = None, None
        if not need_compile:
            if os.path.islink(binary) or not os.path.isfile(binary):
                raise Abort("binary is symlink/non-regular; abort")
            for prior in (prior_gate, prior_calib):
                if prior is not None:
                    prior_binary_sha = prior["meta"]["binary_sha256"]
                    pointer_attempt = prior["attempt_name"]
                    break
            if prior_binary_sha is None:
                # calib retry reusing binary: prior calib record
                pc = deps["prior_fn"]("calib3") if stage == "calib3" \
                    else None
                if pc is not None:
                    prior_binary_sha = pc["meta"]["binary_sha256"]
                    pointer_attempt = pc["attempt_name"]
            if prior_binary_sha is None:
                # First held-out stage reusing the binary the valid
                # precalib stage compiled/recorded: provenance is
                # the bound precalib meta, SHA re-verified below.
                prior_binary_sha = \
                    precalib_rec["meta"]["binary_sha256"]
                pointer_attempt = precalib_rec["attempt_name"]
            if prior_binary_sha is None:
                raise Abort("binary exists with no recorded provenance; "
                            "never overwrite/reuse silently")
            if sha256_file(binary) != prior_binary_sha:
                raise Abort("binary SHA mismatch; abort sequence, "
                            "nothing deleted (s8.5)")
        # floors knowable before file creation: abort consumes no suffix
        if need_compile:
            check_floor(deps["mem_reader"](),
                        COMPILE_FLOOR_BYTES, "compile")
        probe_floor = PROBE_FLOOR_BYTES if stage == "calib3" else \
            gate_floor_bytes(prior_calib["meta"]["probe"]["peak_rss_kib"])
        _mem = deps["mem_reader"]()
        log_floor(log, _mem, probe_floor, "probe")
        check_floor(_mem, probe_floor, "probe")
        analyzer_floor = ANALYZER_FLOOR_BYTES \
            if stage == "calib3" else probe_floor
    except Abort as e:
        log(f"pre-invocation abort: {e}")
        return 4
    except (OSError, ValueError, KeyError, TypeError,
            AttributeError, subprocess.CalledProcessError) as e:
        # e.g. head_fn/versions_fn git/g++ check=True failures:
        # pre-invocation refusal (exit 4), never a traceback and
        # never an invalid-attempt 3 (no attempt was consumed).
        log(f"pre-invocation abort: {e!r}")
        return 4

    # --- attempt consumed from first file creation ---
    replacements = [(abs_splits, constants["splits_label"]),
                    (abs_dumpdir, constants["dumpdir_label"]),
                    (deps["repo_root"], "."),
                    (binary, binary_rel)]
    invocations, stderr_parts = {}, {}
    binary_sha = prior_binary_sha
    per_leaf_rel = os.path.relpath(paths["per_leaf"], deps["repo_root"])
    stdout_rel = os.path.relpath(paths["stdout"], deps["repo_root"])

    def invocation_record(spec, result, meta_argv):
        return {"argv": meta_argv, "env": spec["env"],
                "exit_code": result["exit_code"],
                "wall_s": result["wall_s_micro"] / 10**6,
                "peak_rss_kib": result["peak_rss_kib"],
                "peak_rss_method": result["peak_rss_method"]}

    def write_meta(valid=False):
        meta = {"schema": 1, "stage": stage,
                "created_utc": datetime.now(timezone.utc).strftime(
                    "%Y-%m-%dT%H:%M:%SZ"),
                "pinned_commit": constants["pinned_commit"],
                "binary_sha256": binary_sha,
                "compiler_version": compiler_version,
                "compile_flags": COMPILE_FLAGS,
                "python_version": python_version,
                "splits_label": constants["splits_label"],
                "splits_sha256": constants["splits_sha256"],
                "dumpdir_label": constants["dumpdir_label"],
                "dump_set_sha256": constants["dump_set_sha256"],
                "dump_count": constants["dump_count"],
                "dump_effort": constants["dump_effort"],
                "wrapper_sha256": deps["wrapper_sha256"],
                "git_status_porcelain": porcelain,
                "attempt_valid": valid}
        if "compile" in invocations:
            meta["compile"] = invocations["compile"]
        meta["probe"] = invocations.get("probe")
        meta["analyzer"] = invocations.get("analyzer")
        _write_excl(paths["meta"], serialize_meta(meta).encode())
        return meta

    def finish_stderr():
        data = assemble_stderr(
            stderr_parts.get("compile") if "compile" in invocations
            else None,
            None if "compile" in invocations else pointer_attempt,
            stderr_parts.get("probe", b""),
            stderr_parts.get("analyzer", b""), replacements)
        _write_excl(paths["stderr"], data)

    try:
        if need_compile:
            check_floor(deps["mem_reader"](),
                        COMPILE_FLOOR_BYTES, "compile")
            spec = {"argv": compile_argv(pinned7), "env": env_compile(),
                    "cwd": deps["repo_root"], "stdout_path": None,
                    "rss_method": constants["compile_rss_method"]}
            result = deps["measure_fn"](spec)
            stderr_parts["compile"] = result.get("stderr_bytes", b"")
            invocations["compile"] = invocation_record(
                spec, result, compile_argv(pinned7))
            if result["exit_code"] != 0 or not os.path.isfile(binary):
                binary_sha = None
                _write_excl(paths["stdout"], b"")
                _write_excl(paths["analyzer"], b"")
                finish_stderr(); write_meta()
                log("compile failed/killed: invalid attempt")
                return 3
            binary_sha = sha256_file(binary)
        # probe
        _mem = deps["mem_reader"]()
        log_floor(log, _mem, probe_floor, "probe (post-compile)")
        if _mem < probe_floor:
            # Floor fell after compile: attempt already consumed.
            # Flagged ambiguity; invalid attempt, no probe run.
            _write_excl(paths["stdout"], b"")
            finish_stderr(); write_meta()
            log("probe floor abort after attempt consumed: invalid")
            return 3
        _write_excl(paths["per_leaf"], b"")
        spec = {"argv": probe_argv(binary, abs_splits, abs_dumpdir,
                                   per_leaf_rel, stage),
                "env": env_probe(), "cwd": deps["repo_root"],
                "stdout_path": paths["stdout"],
                "rss_method": "rusage_children"}
        result = deps["measure_fn"](spec)
        stderr_parts["probe"] = result.get("stderr_bytes", b"")
        invocations["probe"] = invocation_record(
            spec, result, meta_probe_argv(pinned7, stage, per_leaf_rel))
        if result["exit_code"] < 0:  # operator kill (signal)
            finish_stderr(); write_meta()
            log("probe killed: invalid attempt, analyzer not run")
            return 3
        _mem = deps["mem_reader"]()
        log_floor(log, _mem, analyzer_floor, "analyzer")
        if _mem < analyzer_floor:
            finish_stderr(); write_meta()
            log("analyzer floor abort: invalid, retryable")
            return 3
        spec = {"argv": analyzer_argv(per_leaf_rel),
                "env": env_analyzer(), "cwd": deps["repo_root"],
                "stdout_path": paths["analyzer"],
                "rss_method": "rusage_children"}
        result = deps["measure_fn"](spec)
        stderr_parts["analyzer"] = result.get("stderr_bytes", b"")
        invocations["analyzer"] = invocation_record(
            spec, result, analyzer_argv(per_leaf_rel))
        # post checks: schemas + checklist + cross-stage
        reasons = []
        try:
            # Regular-file reads: an artefact swapped to a
            # symlink/FIFO during the run refuses, never hangs
            # or reads outside the stage dir (wave203).
            stdout_rec = check_probe_stdout(_read_regular_bytes(
                paths["stdout"], "stdout"))
            rows = check_per_leaf_text(_read_regular_bytes(
                paths["per_leaf"], "per-leaf"))
            analyzer_rec = check_analyzer_text(
                _read_regular_bytes(paths["analyzer"],
                                    "analyzer"))
        except (Abort, OSError) as e:
            stdout_rec = rows = analyzer_rec = None
            reasons.append(f"schema: {e}")
        meta = write_meta() if False else None  # meta last, below
        if stdout_rec is not None:
            # provisional meta for checklist (not yet written)
            prov = {"schema": 1, "stage": stage,
                    "created_utc": "1970-01-01T00:00:00Z",
                    "pinned_commit": constants["pinned_commit"],
                    "binary_sha256": binary_sha,
                    "compiler_version": compiler_version,
                    "compile_flags": COMPILE_FLAGS,
                    "python_version": python_version,
                    "splits_label": constants["splits_label"],
                    "splits_sha256": constants["splits_sha256"],
                    "dumpdir_label": constants["dumpdir_label"],
                    "dump_set_sha256": constants["dump_set_sha256"],
                    "dump_count": constants["dump_count"],
                    "dump_effort": constants["dump_effort"],
                    "wrapper_sha256": deps["wrapper_sha256"],
                    "git_status_porcelain": porcelain,
                    "attempt_valid": True}  # provisional; final meta records actual
            if "compile" in invocations:
                prov["compile"] = invocations["compile"]
            prov["probe"] = invocations.get("probe")
            prov["analyzer"] = invocations.get("analyzer")
            valid, why, disclosures = validity_checklist(
                stage, stdout_rec, rows, analyzer_rec, prov,
                validator_counts=v.get("counts"), constants=constants,
                exit_codes={"probe": invocations["probe"]["exit_code"],
                            "analyzer":
                            invocations["analyzer"]["exit_code"]})
            reasons += why
            for d in disclosures:
                log(f"disclosure: {d}")
            cur = {"rows": rows, "stdout": stdout_rec, "meta": prov}
            if stage == "gate-topk3" and prior_calib is not None:
                ok, why = cross_stage_consistency(
                    calib=prior_calib, gate=cur)
                reasons += why
            if stage == "gate-topk8" and prior_gate is not None:
                ok, why = cross_stage_consistency(
                    calib=prior_calib, gate=prior_gate, topk8=cur)
                reasons += why
            # stability re-verify: binary + HEAD + clean tree
            # (protocol: mismatch after = invalid; stage artefacts
            # and the pinned binary are allowlisted in head_fn)
            if sha256_file(binary) != binary_sha:
                reasons.append("binary drift after invocation")
            post_head, post_porcelain = deps["head_fn"]()
            if post_head != head:
                reasons.append("HEAD drift after invocation")
            if post_porcelain != "":
                reasons.append("tree drift after invocation: "
                               + post_porcelain)
        if not reasons:
            # Belt-and-braces with the stage lock: a valid attempt
            # of this stage appearing during the run (lock bypass,
            # manual artefact plant) invalidates this attempt
            # instead of producing a second valid verdict. Own
            # meta is not yet written, so self cannot match.
            try:
                if deps["prior_fn"](stage) is not None:
                    reasons.append(
                        "valid attempt of this stage appeared "
                        "during run; first valid binds")
            except Exception as e:  # fail closed
                reasons.append(f"prior recheck failed: {e!r}")
        finish_stderr()
        write_meta(valid=not reasons)
        if reasons:
            log(f"invalid attempt {attempt_name}: {reasons}")
            return 3
        log(f"valid stage {attempt_name}")
        return 0
    except Abort as e:
        # Floor abort before compile file creation etc.: if no stage
        # file exists yet, no suffix consumed.
        if not any(os.path.lexists(p) for p in paths.values()):
            log(f"pre-invocation abort: {e}")
            return 4
        log(f"abort after attempt consumed: {e}")
        return 3


# --- assembled wiring: real validator / prior scan / main ---
def validate_all(abs_splits, abs_dumpdir, constants):
    """Population + hashes + uniform effort + streaming partition."""
    fd = os.open(os.fsencode(abs_splits),
                 os.O_RDONLY | os.O_NOFOLLOW | getattr(os, "O_NONBLOCK", 0))
    try:
        if not stat.S_ISREG(os.fstat(fd).st_mode):
            raise Abort("splits not regular file")
        chunks = []
        while True:
            chunk = os.read(fd, 1 << 20)
            if not chunk:
                break
            chunks.append(chunk)
    finally:
        os.close(fd)
    pop = validate_population(b"".join(chunks), abs_dumpdir)
    check_constants(pop, constants)
    names = [e["filename"] for e in pop["entries"]]
    effort = uniform_dump_effort(abs_dumpdir, names,
                                 constants["dump_effort"])
    counts = {}
    nlms_shape_files = {"nlms9": 0, "nlms10": 0}
    for name in names:
        _, part, dump_shape = stream_validate_dump(
            os.path.join(abs_dumpdir, name), effort)
        # Set-level nlms mix is the frozen reality (33 nlms9 +
        # 72 nlms10 files): admitted per file, counted, and
        # asserted exact below. Population identity is already
        # hash-bound above (validate_population +
        # check_constants) before any leaf is validated;
        # validate_all runs only on that held-out population
        # (precalib validation dumps are never leaf-validated),
        # so the exact-count invariant is held-out-scoped by
        # construction.
        if dump_shape is not None:
            nlms_shape_files[dump_shape] += 1
        for k, v in part.items():
            counts[k] = counts.get(k, 0) + v
    # Disclosure invariant (wave296 track5 required fix 3):
    # hash binding makes the shape counts deterministic, so
    # any other value is a validator/population bug and
    # aborts pre-invocation. The parent logs the counts.
    if nlms_shape_files != {"nlms9": 33, "nlms10": 72}:
        raise Abort("nlms_shape_files != frozen "
                    f"{{'nlms9': 33, 'nlms10': 72}}: "
                    f"{nlms_shape_files}")
    return {"splits_sha256": pop["splits_sha256"],
            "dump_set_sha256": pop["dump_set_sha256"],
            "dump_count": pop["dump_count"],
            "total_dump_bytes": pop["total_dump_bytes"],
            "calib3": pop["calib3"], "dump_effort": effort,
            "nlms_shape_files": nlms_shape_files,
            "counts": counts}

def _prior_factory(stage_dir, constants, wrapper_sha256=None,
                   repo_root=None):
    """Latest valid prior attempt of a stage, or None.

    Re-derives validity from committed stage files (schemas +
    checklist without validator counts: counts are not stored in
    meta; equality was checked when that stage ran. Flagged gap:
    a tampered-but-self-consistent prior set is not detected here
    (wrapper_sha256 binding below stops stale-pin reuse, not
    forgery -- the hash is recorded, hence copyable);
    cross-stage/meta equality in parent() still applies.)
    """
    def prior_fn(stage):
        pinned7 = constants["pinned_commit"][:7]
        pat = re.compile(r"^inherit-form2-%s-a([1-9]\d*)-%s"
                         r"\.meta\.json$" % (re.escape(stage), pinned7))
        best = None
        if not os.path.isdir(stage_dir):
            return None
        for name in os.listdir(stage_dir):
            m = pat.match(name)
            if not m:
                continue
            attempt_n = int(m.group(1))
            names = stage_filenames(stage, attempt_n, pinned7)
            paths = {k: os.path.join(stage_dir, v)
                     for k, v in names.items()}
            try:
                # Wave199: artefacts must be regular, non-symlink,
                # single-link files (allowlisted names alone do not
                # bind content: a symlink/hardlink target outside
                # the tree is mutable after validation), stderr
                # included; reads are O_NOFOLLOW via
                # _read_regular_bytes (FIFO cannot hang the guard).
                for pth in paths.values():
                    st = os.lstat(pth)
                    if not stat.S_ISREG(st.st_mode) or st.st_nlink != 1:
                        raise Abort("prior artefact symlink/non-"
                                    "regular/hardlink")
                meta = check_meta_text(
                    _read_regular_bytes(paths["meta"], "prior meta"))
                stdout_rec = check_probe_stdout(_read_regular_bytes(
                    paths["stdout"], "prior stdout"))
                rows = check_per_leaf_text(_read_regular_bytes(
                    paths["per_leaf"], "prior per-leaf"))
                analyzer_rec = check_analyzer_text(
                    _read_regular_bytes(paths["analyzer"],
                                        "prior analyzer"))
                _check_precalib_stderr(_read_regular_bytes(
                    paths["stderr"], "prior stderr"))
                # Exact invocation binding (precalib twin): argv/env
                # recorded in meta must be the pinned ones for this
                # stage/attempt, not merely well-shaped.
                per_leaf_rel = meta["probe"]["argv"][6] \
                    if meta.get("probe") else None
                # Wave200 audit: basename-only binding accepted
                # any directory (evil/, ./, a//b, newline
                # injection); bind the exact relpath parent()
                # would have recorded (precalib twin already did).
                if repo_root is not None:
                    want_rel = os.path.relpath(
                        os.path.join(stage_dir, names["per_leaf"]),
                        repo_root)
                    if per_leaf_rel != want_rel:
                        raise Abort("prior probe per-leaf path "
                                    "!= stage relpath")
                elif not (type(per_leaf_rel) is str and
                        not per_leaf_rel.startswith("/") and
                        ".." not in per_leaf_rel.split("/") and
                        per_leaf_rel.rsplit("/", 1)[-1] ==
                        names["per_leaf"]):
                    raise Abort("prior probe per-leaf path")
                expect = {
                    "compile": (compile_argv(pinned7), env_compile(),
                                constants["compile_rss_method"]),
                    "probe": (meta_probe_argv(pinned7, stage,
                                              per_leaf_rel),
                              env_probe(), "rusage_children"),
                    "analyzer": (analyzer_argv(per_leaf_rel),
                                 env_analyzer(), "rusage_children")}
                for who, (argv, env, method) in expect.items():
                    if who not in meta:
                        continue
                    inv = meta[who]
                    if inv is None or inv["argv"] != argv or \
                            inv["env"] != env or \
                            inv["exit_code"] != 0 or \
                            inv["peak_rss_method"] != method:
                        raise Abort(f"prior meta.{who} argv/env/"
                                    "exit/method binding")
            except (Abort, OSError, KeyError, IndexError, TypeError):
                continue
            if meta["probe"] is None or meta["analyzer"] is None:
                continue
            if wrapper_sha256 is not None and \
                    meta.get("wrapper_sha256") != wrapper_sha256:
                continue
            valid, _, _ = validity_checklist(
                stage, stdout_rec, rows, analyzer_rec, meta,
                constants=constants,
                exit_codes={"probe": meta["probe"]["exit_code"],
                            "analyzer": meta["analyzer"]["exit_code"]})
            if valid and (best is None or attempt_n < best[0]):  # earliest valid binds
                best = (attempt_n,
                        {"attempt_name": f"{stage}-a{attempt_n}",
                         "meta": meta, "stdout": stdout_rec,
                         "rows": rows, "analyzer": analyzer_rec})
        return best[1] if best else None
    return prior_fn

_PIN_LINE = re.compile(
    rb'"pinned_commit": (?:None|"[0-9a-f]{40}")')

def _pin_normalized(data):
    """Wrapper bytes with the pin line masked, or None unless
    exactly one pin line exists. Pin-fill may change only that
    line; normalised freeze/pin-fill bytes must be identical."""
    out, n = _PIN_LINE.subn(b'"pinned_commit": PIN', data)
    return out if n == 1 else None

def _real_deps(repo_root, stage_dir):
    def measure_fn(spec):
        fd, stderr_path = tempfile.mkstemp(prefix=".stderr-capture-",
                                           dir=stage_dir)
        os.close(fd)
        try:
            result = measure_via_subprocess(
                os.path.abspath(__file__),
                dict(spec, stderr_path=stderr_path))
            result["stderr_bytes"] = _read_regular_bytes(
                stderr_path, "stderr capture")
            return result
        finally:
            os.unlink(stderr_path)
    def head_fn():
        # Clean-tree check, fail-closed (wave198 untracked-
        # shadowing fix). Protocol stability clause: tracked tree
        # clean except untracked stage files created in this
        # sequence, no other untracked file. The previous version
        # stripped every "??" line, so an untracked file could
        # shadow tracked code while meta recorded porcelain "":
        # FlitzSound/core/src/codec.cpp (probe __has_include first
        # branch, tools/inherit_extended_probe.cpp), core/include/
        # <stdlib-name> (-I core/include precedes system paths),
        # core/src/flitzsound/*.hpp (quote-include dir-of-file),
        # tools/<stdlib>.py (analyzer/wrapper sys.path[0]).
        # Now: the ONLY untracked paths allowed are the pinned
        # binary and this sequence's stage artefacts (exact stage/
        # attempt/pin/extension pattern in stage_dir); every other
        # non-ignored untracked path anywhere is an offender, and
        # ignored/exclude-hidden paths (invisible to porcelain;
        # .git/info/exclude, .gitignore) are offenders in shadow-
        # capable zones. Ignored files elsewhere (build*/,
        # tools/__pycache__/, *.fls) cannot be picked up by the
        # pinned compile/probe/analyzer argv+env and stay allowed.
        # Returns (head, "") iff clean; else (head, offenders).
        git = ["git", "--no-replace-objects",
               "-c", "core.fsmonitor=",
               "-c", "core.untrackedCache=false",
               "-c", "status.showUntrackedFiles=all"]
        def run(*args):
            return subprocess.run(
                git + list(args), cwd=repo_root, env=env_compile(),
                stdout=subprocess.PIPE, check=True).stdout
        head = run("rev-parse", "HEAD").decode().strip()
        offenders = []
        porcelain = run("status", "--porcelain=v1",
                        "--untracked-files=all").decode(
                            errors="surrogateescape")
        offenders += [ln for ln in porcelain.splitlines()
                      if not ln.startswith("??")]
        # ls-files --others without --exclude-standard lists ALL
        # untracked paths incl. ignored and exclude-hidden ones;
        # with --exclude-standard, only non-ignored untracked.
        others = [p for p in run("ls-files", "--others", "-z")
                  .decode(errors="surrogateescape").split("\0") if p]
        untracked = set(p for p in run(
            "ls-files", "--others", "--exclude-standard", "-z")
            .decode(errors="surrogateescape").split("\0") if p)
        pinned = CONSTANTS.get("pinned_commit")
        pin7 = pinned[:7] if type(pinned) is str and \
            re.fullmatch(r'[0-9a-f]{40}', pinned) else None
        stage_rel = os.path.relpath(stage_dir, repo_root) \
            .replace(os.sep, "/")
        artefact = re.compile(
            r'^%s/inherit-form2-(?:precalib|calib3|gate-topk3|'
            r'gate-topk8)-a[1-9]\d*-%s\.(?:stdout\.jsonl|'
            r'per-leaf\.jsonl|analyzer\.json|stderr\.txt|'
            r'meta\.json)$' % (re.escape(stage_rel),
                               re.escape(pin7 or "\0")))
        def allowed(path):
            return pin7 is not None and (
                path == f"inherit-form2-{pin7}"
                or path == stage_rel + "/" + _STAGE_LOCK
                or artefact.match(path) is not None)
        def shadow_zone(path):
            return (path == "FlitzSound"
                    or path.startswith("FlitzSound/")
                    or path.startswith("core/")
                    or (path.startswith("tools/")
                        and not path.startswith("tools/__pycache__/"))
                    or path.startswith(stage_rel + "/")
                    or ("/" not in path and path.endswith(".py")))
        for path in others:
            if allowed(path):
                # Name alone does not bind content: symlink/FIFO/
                # hardlink artefacts point outside the tree and
                # stay mutable after validation.
                try:
                    st = os.lstat(os.path.join(repo_root, path))
                    if not stat.S_ISREG(st.st_mode) or \
                            st.st_nlink != 1:
                        offenders.append("!! " + path +
                                         " (allowlisted but "
                                         "symlink/non-regular/"
                                         "hardlink)")
                except OSError:
                    offenders.append("!! " + path + " (lstat failed)")
                continue
            if path in untracked:
                offenders.append("?? " + path)
            elif shadow_zone(path):
                offenders.append("!! " + path)
        # skip-worktree (S) / assume-unchanged (lowercase) index
        # flags hide tracked modifications from porcelain/diff.
        for entry in run("ls-files", "-v", "-z").decode(
                errors="surrogateescape").split("\0"):
            if entry and entry[0] != "H":
                offenders.append(entry + " (index flag)")
        # Git lists neither FIFOs nor sockets/devices in porcelain
        # or ls-files --others, so a FIFO shadow (tools/<mod>.py,
        # core/include/<hdr>) or FIFO artefact is invisible above
        # and hangs the importer/compiler instead of aborting.
        # Scan shadow-capable zones on the filesystem for
        # non-regular, non-dir, non-symlink entries (symlinks are
        # already listed by git; tracked ones are byte-bound
        # below). __pycache__ cannot be imported from directly.
        def _scan(rel):
            full = os.path.join(repo_root, rel) if rel else repo_root
            try:
                entries = list(os.scandir(full))
            except OSError:
                return
            for de in entries:
                r = f"{rel}/{de.name}" if rel else de.name
                try:
                    st = de.stat(follow_symlinks=False)
                except OSError:
                    offenders.append(r + " (lstat failed)")
                    continue
                if stat.S_ISDIR(st.st_mode):
                    if de.name != "__pycache__" and rel:
                        _scan(r)
                elif not (stat.S_ISREG(st.st_mode) or
                          stat.S_ISLNK(st.st_mode)):
                    if rel or de.name.endswith(".py") or                             de.name.startswith("inherit-form2-"):
                        offenders.append(r + " (non-regular entry; "
                                         "invisible to git)")
        for _zone in ("tools", "core", "FlitzSound", stage_rel, ""):
            _scan(_zone)
        # Tracked-input byte binding: porcelain trusts the index
        # stat cache and clean filters (.git/config/attributes),
        # either of which can hide a modified worktree input the
        # compiler/analyzer then reads. Hash every tracked code
        # input (core/**, tools/*.py|*.cpp|*.hpp|*.h|*.c) against
        # its HEAD blob; ~106 files / few MiB, trivial vs compile.
        # (A checkout with CRLF conversion would false-offend:
        # execution is the pinned Linux tree, LF as committed.)
        import hashlib as _hl
        for rec in run("ls-tree", "-r", "-z", "HEAD").decode(
                errors="surrogateescape").split("\0"):
            if not rec or "\t" not in rec:
                continue
            meta_part, path = rec.split("\t", 1)
            fields = meta_part.split()
            if len(fields) != 3 or fields[1] != "blob":
                continue
            # FlitzSound/ included (wave200 audit): the probe's
            # first __has_include branch reads
            # ../FlitzSound/core/src/codec.cpp, which the
            # core/-only scope left unbound against filter/
            # stat-cache-hidden modification.
            if not (path.startswith(("core/", "FlitzSound/")) or
                    (path.startswith("tools/") and path.rsplit(
                        ".", 1)[-1] in ("py", "cpp", "hpp", "h", "c"))):
                continue
            blob = run("cat-file", "blob", fields[2])
            full = os.path.join(repo_root, path)
            try:
                st = os.lstat(full)
                if stat.S_ISLNK(st.st_mode):
                    # Hashing the link-target string does not bind
                    # the content the compiler reads through it.
                    offenders.append(path + " (tracked input "
                                     "symlink; target unbound)")
                    continue
                elif stat.S_ISREG(st.st_mode):
                    if st.st_nlink != 1:
                        offenders.append(path + " (tracked input "
                                         "hardlink; mutable "
                                         "outside tree)")
                        continue
                    with open(full, "rb") as fh:
                        actual = fh.read()
                else:
                    offenders.append(path + " (tracked input "
                                     "non-regular)")
                    continue
            except OSError:
                offenders.append(path + " (tracked input unreadable)")
                continue
            if _hl.sha256(actual).digest() != \
                    _hl.sha256(blob).digest():
                offenders.append(path + " (worktree bytes != HEAD "
                                 "blob; filter/stat-cache hidden?)")
        # Pin rule (header): HEAD must be the freeze commit
        # pinned_commit or a descendant whose diff from it touches
        # only the wrapper pin line (normalised-equal) and this
        # sequence's stage artefacts. Anything else (code, docs,
        # protocol, unrelated files) is pin drift: execution
        # stops fail-closed; a new freeze + pin-fill is required.
        if pin7 is not None and head != pinned:
            anc = subprocess.run(
                git + ["merge-base", "--is-ancestor", pinned, head],
                cwd=repo_root, env=env_compile(),
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            if anc.returncode != 0:
                offenders.append(
                    "HEAD is not pinned_commit or its descendant")
            else:
                wrapper_rel = os.path.relpath(
                    os.path.abspath(__file__), repo_root).replace(
                        os.sep, "/")
                # --name-status --no-renames: --name-only is
                # status-blind (a rename code->artefact lists only
                # the artefact; committed artefact modify/delete
                # would pass). Artefacts may only be Added (their
                # pin7 name cannot exist at the freeze), the
                # wrapper only Modified; anything else offends.
                entries = run("diff", "--name-status", "-z",
                              "--no-renames", pinned, head).decode(
                                  errors="surrogateescape"
                              ).split("\0")
                for status, path in zip(entries[0::2],
                                        entries[1::2]):
                    if not path:
                        continue
                    if artefact.match(path):
                        if status == "A":
                            continue
                        offenders.append(
                            path + " (stage artefact status "
                            + status + " since pinned_commit; "
                            "only addition may)")
                        continue
                    if path == wrapper_rel and status == "M":
                        try:
                            at_pin = _pin_normalized(run(
                                "cat-file", "blob",
                                f"{pinned}:{path}"))
                            at_head = _pin_normalized(run(
                                "cat-file", "blob",
                                f"{head}:{path}"))
                        except subprocess.CalledProcessError:
                            at_pin = at_head = None
                        if at_pin is not None and at_pin == at_head:
                            continue
                        offenders.append(
                            path + " (changed since pin beyond "
                            "the pin line)")
                    else:
                        offenders.append(
                            path + " (changed since pinned_commit; "
                            "only pin line + stage artefacts may)")
        return head, "\n".join(offenders)
    def versions_fn():
        compiler = subprocess.run(["g++", "--version"], cwd=repo_root,
                                  env=env_compile(),
                                  stdout=subprocess.PIPE,
                                  check=True).stdout.decode(
                                      ).splitlines()[0]
        return compiler, "Python " + sys.version.split()[0]
    _wrapper_sha = sha256_file(os.path.abspath(__file__))
    return {"constants": CONSTANTS, "repo_root": repo_root,
            "stage_dir": stage_dir, "validator_fn": validate_all,
            "measure_fn": measure_fn,
            "mem_reader": read_memavailable_bytes,
            "head_fn": head_fn, "versions_fn": versions_fn,
            "wrapper_sha256": _wrapper_sha,
            "prior_fn": _prior_factory(stage_dir, CONSTANTS,
                                       _wrapper_sha,
                                       repo_root=repo_root)}

PRECALIB_TRACKS = 3  # --max-tracks 3 (amendment Execution pins)
_PRECALIB_META_FIELDS = [
    "schema", "stage", "created_utc", "pinned_commit",
    "binary_sha256", "compiler_version", "compile_flags",
    "python_version", "splits_label", "splits_sha256",
    "dumpdir_label", "dump_set_sha256", "dump_count",
    "dump_effort", "wrapper_sha256", "git_status_porcelain",
    "synthetic_logic_test_exit", "precalib_manifest_sha256",
    "attempt_valid"]
_HEX64 = re.compile(r'[0-9a-f]{64}')


def _read_regular_bytes(path, what):
    # O_NONBLOCK so a FIFO artefact/splits refuses via the fstat
    # check below instead of hanging the open (regular files
    # unaffected).
    fd = os.open(os.fsencode(path),
                 os.O_RDONLY | os.O_NOFOLLOW
                 | getattr(os, "O_NONBLOCK", 0))
    try:
        if not stat.S_ISREG(os.fstat(fd).st_mode):
            raise Abort(f"{what}: not a regular file")
        chunks = []
        while True:
            chunk = os.read(fd, 1 << 20)
            if not chunk:
                break
            chunks.append(chunk)
    finally:
        os.close(fd)
    return b"".join(chunks)


def _validation_bases(abs_splits, constants):
    """Validation .flac bases from the pinned splits file itself.

    The file is SHA-256-verified against constants and parsed
    from the same bytes that were hashed; the operator manifest
    or a precalib record's own fields are never the source of
    the population (wave195 binding). Raises Abort/OSError."""
    splits_raw = _read_regular_bytes(abs_splits, "splits")
    if hashlib.sha256(splits_raw).hexdigest() != \
            constants["splits_sha256"]:
        raise Abort("splits SHA-256 != constants")
    parsed = parse_splits(splits_raw)["entries"]
    bases = sorted(
        (k[:-5] for k, v in parsed.items()
         if v["split"] == "validation" and k.endswith(".flac")),
        key=lambda b: b.encode())
    if len(bases) < PRECALIB_TRACKS:
        raise Abort("validation population < 3")
    return bases


def _precalib_first3(validation_bases):
    """Probe --max-tracks 3 job selection: bytewise first 3 dump
    FILENAMES (not bases; they differ on prefix bases)."""
    return sorted(validation_bases,
                  key=lambda b: (b + ".jsonl").encode()
                  )[:PRECALIB_TRACKS]


def _check_precalib_outputs(stdout_rec, rows, analyzer_rec,
                            dump_count, first3_bases):
    """Non-vacuity of a precalib smoke run (wave194 audit): exit 0
    alone proves nothing -- the probe exits 0 with zero jobs and
    the analyzer exits 0 on zero rows. Require the exact
    validation population in the header, exactly PRECALIB_TRACKS
    tracks run and done, scored leaves > 0, and probe/per-leaf/
    analyzer counts and aggregates in exact agreement. Row
    tracks must lie inside the first-3 validation tracks
    re-derived from the pinned splits (first3_bases), and the
    analyzer top_tracks must name exactly the row tracks
    (tracks_total <= 3 < 10, so top_tracks lists every track;
    check_analyzer_text already enforces that length)."""
    hdr, counts = stdout_rec["header"], stdout_rec["counts"]
    if hdr["split"] != "validation" or hdr["stride"] != 1 or \
            hdr["topk"] != 3 or hdr["threads"] != 2 or \
            hdr["gate_labelled"] is not False:
        raise Abort("precalib stdout header split/stride/topk/"
                    "threads/gate_labelled")
    if hdr["split_entries"] != dump_count or \
            hdr["dumps_present"] != dump_count:
        raise Abort("precalib stdout split_entries/dumps_present "
                    "!= validation population")
    if hdr["tracks_to_run"] != PRECALIB_TRACKS or \
            counts["tracks_done"] != PRECALIB_TRACKS:
        raise Abort("precalib tracks_to_run/done != 3 (vacuous?)")
    for f in ("header_version_bad", "primary_mismatch",
              "dump_order_violations"):
        if counts[f] != 0:
            raise Abort(f"precalib counts.{f} != 0")
    if counts["usable_leaves"] != counts["scored_usable"] or \
            counts["scored_usable"] <= 0:
        raise Abort("precalib usable/scored leaves vacuous/drift")
    frame, track = stdout_rec["frame"], stdout_rec["track"]
    if frame["denom_bits"] <= 0:
        raise Abort("precalib frame denom_bits <= 0")
    if not rows or len(rows) != counts["scored_usable"] or \
            analyzer_rec["rows"] != len(rows) or \
            frame["leaves"] != len(rows) or \
            track["leaves"] != len(rows):
        raise Abort("precalib rows/scored/analyzer/leaves drift "
                    "(empty analyzer/per-leaf?)")
    tracks = {r["track"] for r in rows}
    if not (1 <= len(tracks) <= PRECALIB_TRACKS) or \
            analyzer_rec["tracks_total"] != len(tracks):
        raise Abort("precalib row tracks / analyzer tracks_total")
    if not tracks <= set(first3_bases):
        raise Abort("precalib rows outside first-3 validation "
                    "tracks (pinned splits)")
    if {t["track"] for t in analyzer_rec["top_tracks"]} != tracks:
        raise Abort("precalib analyzer top_tracks != row tracks")
    for scope, agg in (("frame", frame), ("track", track)):
        for f in _AGG_CMP:
            if analyzer_rec[scope][f] != agg[f]:
                raise Abort(f"precalib analyzer.{scope}.{f} "
                            f"!= probe")
    agg_reasons = _rows_agg_reasons(rows, frame, track,
                                    analyzer_rec)
    if agg_reasons:
        raise Abort("precalib " + "; ".join(agg_reasons))
    return True


def _check_precalib_stderr(data):
    """Stderr artefact must carry assemble_stderr's three section
    headers, in order, compile first at offset 0. Headers are
    emitted outside the redacted section bodies, so genuine
    artefacts always satisfy this; a truncated/replaced stderr
    file does not (wave195)."""
    pos = 0
    for title in ("compile", "probe", "analyzer"):
        header = f"--- {title} stderr ---\n".encode()
        found = data.find(header, pos)
        if found < 0 or (title == "compile" and found != 0):
            raise Abort(f"precalib stderr: {title} section "
                        "header missing/out of order")
        pos = found + len(header)
    return True


def _check_precalib_meta(meta, constants, wrapper_sha256,
                         attempt_n, repo_root, stage_dir):
    """Bind every precalib meta field to the pin/constants/this
    wrapper and to the exact invocation argv/env. Raises Abort."""
    pinned7 = constants["pinned_commit"][:7]
    keys = list(meta) if type(meta) is dict else []
    want = [_PRECALIB_META_FIELDS + ["probe", "analyzer"],
            _PRECALIB_META_FIELDS + ["compile", "probe",
                                     "analyzer"]]
    if keys not in want:
        raise Abort("precalib meta: key set/order != schema")
    if meta["schema"] != 1 or not is_int(meta["schema"]) or \
            meta["stage"] != "precalib":
        raise Abort("precalib meta schema/stage")
    ts = meta["created_utc"]
    if type(ts) is not str or not re.fullmatch(
            r'\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z', ts):
        raise Abort("precalib meta created_utc")
    try:
        datetime.strptime(ts, "%Y-%m-%dT%H:%M:%SZ").replace(
            tzinfo=timezone.utc)
    except ValueError:
        raise Abort("precalib meta created_utc invalid date")
    if meta["pinned_commit"] != constants["pinned_commit"]:
        raise Abort("precalib meta pinned_commit != constants")
    if type(meta["binary_sha256"]) is not str or \
            not _HEX64.fullmatch(meta["binary_sha256"]):
        raise Abort("precalib meta binary_sha256")
    if meta["compile_flags"] != COMPILE_FLAGS or \
            type(meta["compiler_version"]) is not str or \
            not meta["compiler_version"] or \
            type(meta["python_version"]) is not str or \
            not meta["python_version"]:
        raise Abort("precalib meta compiler/flags/python")
    if meta["splits_label"] != constants["splits_label"] or \
            meta["splits_sha256"] != constants["splits_sha256"] or \
            meta["dumpdir_label"] != \
            "precalib-validation-staged-dumps" or \
            meta["dump_effort"] != constants["dump_effort"] or \
            meta["wrapper_sha256"] != wrapper_sha256 or \
            meta["git_status_porcelain"] != "":
        raise Abort("precalib meta splits/dumpdir/effort/wrapper/"
                    "porcelain binding")
    if type(meta["dump_set_sha256"]) is not str or \
            not _HEX64.fullmatch(meta["dump_set_sha256"]) or \
            type(meta["precalib_manifest_sha256"]) is not str or \
            not _HEX64.fullmatch(meta["precalib_manifest_sha256"]):
        raise Abort("precalib meta dump-set/manifest SHA-256")
    if not is_int(meta["dump_count"]) or \
            meta["dump_count"] < PRECALIB_TRACKS:
        raise Abort("precalib meta dump_count")
    if not is_int(meta["synthetic_logic_test_exit"]) or \
            meta["synthetic_logic_test_exit"] != 0:
        raise Abort("precalib meta synthetic_logic_test_exit")
    # Fail-closed (wave195): an attempt precalib_parent itself
    # declared invalid (exit 3 -- e.g. rows outside first-3,
    # binary/HEAD drift after invocation) records
    # attempt_valid=false and must never satisfy the held-out
    # guard, however self-consistent its artefacts look. Only
    # the JSON boolean true counts (1/"true" do not).
    if meta["attempt_valid"] is not True:
        raise Abort("precalib meta attempt_valid is not true "
                    "(invalid attempt)")
    names = stage_filenames("precalib", attempt_n, pinned7)
    per_leaf_rel = os.path.relpath(
        os.path.join(stage_dir, names["per_leaf"]), repo_root)
    expect = {
        "compile": (compile_argv(pinned7), env_compile()),
        "probe": (["env:OMP_NUM_THREADS=2",
                   f"inherit-form2-{pinned7}", "<splits>",
                   "<dumpdir>", "validation", "1", per_leaf_rel,
                   "--inherit-only", "--topk", "3",
                   "--max-tracks", "3"], env_probe()),
        "analyzer": (analyzer_argv(per_leaf_rel), env_analyzer()),
    }
    for who in ("compile", "probe", "analyzer"):
        if who not in meta:
            continue  # compile only: binary reuse, provenance below
        inv = meta[who]
        if inv is None:
            raise Abort(f"precalib meta.{who} is null")
        _check_invocation(inv, f"precalib meta.{who}")
        argv, env = expect[who]
        if inv["argv"] != argv or inv["env"] != env or \
                inv["exit_code"] != 0:
            raise Abort(f"precalib meta.{who} argv/env/exit")
        want_method = constants["compile_rss_method"] \
            if who == "compile" else "rusage_children"
        if inv["peak_rss_method"] != want_method:
            raise Abort(f"precalib meta.{who} rss method")
    return True


def _valid_precalib_record(stage_dir, constants, wrapper_sha256,
                           repo_root, validation_bases):
    """Latest fully valid precalib record at this pin, or None.

    Meta alone is never trusted (wave194 audit): full pinned
    commit, wrapper/binary/manifest/dump-set SHAs, exact argv/env,
    attempt_valid true (wave195: an exit-3 attempt never counts),
    all five artefacts present as regular non-symlink files,
    stderr section headers present, and stdout/per-leaf/analyzer
    re-parsed and non-vacuous (_check_precalib_outputs).
    validation_bases MUST be re-derived by the caller from the
    pinned splits via _validation_bases: meta dump_count must
    equal its length and row tracks must lie in its first-3, so
    a record cannot redefine its own population. Remaining
    binding gap (disclosed, wave195): dump_set_sha256 /
    precalib_manifest_sha256 are format-checked here, not
    recomputed -- the staged validation dumps/manifest are not
    inputs at held-out guard time; they were recomputed and
    bound when precalib ran. Malformed/absent = None."""
    if not os.path.isdir(stage_dir):
        return None
    pinned7 = constants["pinned_commit"][:7]
    pat = re.compile(r"^inherit-form2-precalib-a([1-9]\d*)-%s"
                     r"\.meta\.json$" % re.escape(pinned7))
    best = None
    for name in os.listdir(stage_dir):
        m = pat.match(name)
        if not m:
            continue
        attempt_n = int(m.group(1))
        names = stage_filenames("precalib", attempt_n, pinned7)
        paths = {k: os.path.join(stage_dir, v)
                 for k, v in names.items()}
        try:
            for pth in paths.values():
                st = os.lstat(pth)
                if not stat.S_ISREG(st.st_mode) or st.st_nlink != 1:
                    raise Abort("precalib artefact symlink/non-"
                                "regular/hardlink")
            meta = strict_loads(
                _read_regular_bytes(paths["meta"],
                                    "precalib meta").decode("utf-8"))
            _check_precalib_meta(meta, constants, wrapper_sha256,
                                 attempt_n, repo_root, stage_dir)
            if meta["dump_count"] != len(validation_bases):
                raise Abort("precalib meta dump_count != "
                            "validation population (pinned splits)")
            _check_precalib_stderr(
                _read_regular_bytes(paths["stderr"],
                                    "precalib stderr"))
            stdout_rec = check_probe_stdout(
                _read_regular_bytes(paths["stdout"],
                                    "precalib stdout"))
            rows = check_per_leaf_text(
                _read_regular_bytes(paths["per_leaf"],
                                    "precalib per-leaf"))
            analyzer_rec = check_analyzer_text(
                _read_regular_bytes(paths["analyzer"],
                                    "precalib analyzer"))
            _check_precalib_outputs(
                stdout_rec, rows, analyzer_rec,
                len(validation_bases),
                _precalib_first3(validation_bases))
        except (Abort, OSError, UnicodeDecodeError):
            continue
        if best is None or attempt_n < best[0]:  # earliest binds
            best = (attempt_n,
                    {"attempt_name": f"precalib-a{attempt_n}",
                     "meta": meta, "stdout": stdout_rec,
                     "rows": rows, "analyzer": analyzer_rec})
    return best[1] if best else None


def _valid_precalib_exists(stage_dir, constants, wrapper_sha256,
                           repo_root, validation_bases):
    return _valid_precalib_record(stage_dir, constants,
                                  wrapper_sha256, repo_root,
                                  validation_bases) is not None


def _check_precalib_manifest(manifest, constants, validation_bases,
                             dump_entries):
    """Staging manifest must describe exactly the validation
    population of the pinned splits, with recomputed dump-set
    SHA-256 and splits SHA-256 bound (wave194 audit). The
    operator manifest alone is never trusted. Raises Abort;
    returns the recomputed dump-set SHA-256."""
    if type(manifest) is not dict:
        raise Abort("precalib manifest: not a JSON object")
    if set(manifest) != {"split", "splits_sha256",
                         "dump_set_sha256", "total_dump_bytes",
                         "entries"}:
        raise Abort("precalib manifest: field set != staging "
                    "schema (missing/extra field)")
    if manifest["split"] != "validation":
        raise Abort("precalib manifest: split != validation")
    if manifest["splits_sha256"] != constants["splits_sha256"]:
        raise Abort("precalib manifest: splits_sha256 != "
                    "constants")
    entries = manifest["entries"]
    if type(entries) is not list or not entries:
        raise Abort("precalib manifest: entries not non-empty list")
    seen = {}
    for e in entries:
        if type(e) is not dict or \
                set(e) != {"filename", "size", "sha256"}:
            raise Abort("precalib manifest entry: field set")
        if type(e["filename"]) is not str or \
                not is_int(e["size"]) or e["size"] < 0 or \
                type(e["sha256"]) is not str or \
                not _HEX64.fullmatch(e["sha256"]):
            raise Abort("precalib manifest entry: types/values")
        if e["filename"] in seen:
            raise Abort("precalib manifest: duplicate filename")
        seen[e["filename"]] = e
    want_names = {b + ".jsonl" for b in validation_bases}
    if set(seen) != want_names:
        raise Abort("precalib manifest entries != validation "
                    "population of pinned splits")
    if not is_int(manifest["total_dump_bytes"]) or \
            manifest["total_dump_bytes"] != \
            sum(e["size"] for e in entries):
        raise Abort("precalib manifest: total_dump_bytes")
    recomputed = dump_set_sha256(entries)
    if manifest["dump_set_sha256"] != recomputed:
        raise Abort("precalib manifest: dump_set_sha256 != "
                    "recomputed from entries")
    on_disk = {e["filename"]: e for e in dump_entries}
    if set(on_disk) != want_names or any(
            on_disk[n]["size"] != seen[n]["size"] or
            on_disk[n]["sha256"] != seen[n]["sha256"]
            for n in want_names):
        raise Abort("precalib staged dumps != manifest entries")
    if dump_set_sha256(dump_entries) != recomputed:
        raise Abort("precalib staged dump-set SHA-256 mismatch")
    return recomputed


def precalib_parent(abs_splits, abs_dumpdir, abs_manifest, deps):
    return _with_stage_lock(deps, _precalib_inner, abs_splits,
                            abs_dumpdir, abs_manifest)

def _precalib_inner(abs_splits, abs_dumpdir, abs_manifest, deps):
    """Non-held-out calibration (amendment Execution pins): synthetic
    logic test + one probe run, validation split, --max-tracks 3,
    topk 3, on dumps staged byte-identically. The staged
    population is re-derived from the pinned splits (never the
    operator manifest alone), dump-set/splits SHAs recomputed,
    a pre-existing binary reused only with bound precalib
    provenance, and success requires non-vacuous outputs
    (tracks_done == 3, scored rows > 0, analyzer agreement) --
    probe/analyzer exit 0 alone is never success (wave194).
    Smoke only: outputs are committed as precalib artefacts,
    never gate tuning. Same pin / clean-tree / F4 compile
    (1.25 GiB) + probe (256 MiB) floors / env whitelists /
    never-overwrite rules as
    held-out stages. Exit 0|3|4 (2 usage in main)."""
    log = deps.get("log", lambda m: print(m, flush=True))
    constants = deps["constants"]
    try:
        check_constants_complete(constants)
        for a in (abs_splits, abs_dumpdir, abs_manifest):
            if not os.path.isabs(a):
                raise Abort("precalib paths must be absolute")
        pinned7 = constants["pinned_commit"][:7]
        stage_dir = deps["stage_dir"]
        existing = os.listdir(stage_dir) if os.path.isdir(stage_dir) \
            else []
        attempt_n = derive_attempt(existing, "precalib", pinned7)
        names = stage_filenames("precalib", attempt_n, pinned7)
        paths = {k: os.path.join(stage_dir, v)
                 for k, v in names.items()}
        for pth in paths.values():
            if os.path.lexists(pth):
                raise Abort(f"pre-existing stage file {pth}")
        head, porcelain = deps["head_fn"]()  # pin rule: see header
        if porcelain != "":
            raise Abort("tree not clean / pin drift "
                        f"(tracked/untracked/shadow): {porcelain}")
        # Splits identity + validation population from the pinned
        # file itself, parsed from the same bytes that are hashed.
        validation_bases = _validation_bases(abs_splits, constants)
        # Manifest: strict JSON object, exact schema, bound to
        # the validation population and to the staged bytes.
        # Any malformation aborts here, pre-invocation (exit 4).
        manifest_raw = _read_regular_bytes(abs_manifest,
                                           "precalib manifest")
        manifest_sha256 = hashlib.sha256(manifest_raw).hexdigest()
        try:
            manifest_text = manifest_raw.decode("utf-8")
        except UnicodeDecodeError:
            raise Abort("precalib manifest: not UTF-8")
        manifest = strict_loads(manifest_text)
        dump_entries = enumerate_dumpdir(abs_dumpdir,
                                         validation_bases)
        dump_set = _check_precalib_manifest(
            manifest, constants, validation_bases, dump_entries)
        # Probe job order: bytewise filenames, first 3.
        first3_bases = _precalib_first3(validation_bases)
        compiler_version, python_version = deps["versions_fn"]()
        binary_rel = f"inherit-form2-{pinned7}"
        binary = os.path.join(deps["repo_root"], binary_rel)
        need_compile = not os.path.lexists(binary)
        binary_sha = None
        if not need_compile:
            if os.path.islink(binary) or not os.path.isfile(binary) \
                    or not os.access(binary, os.X_OK):
                raise Abort("binary is symlink/non-regular/"
                            "non-executable; abort")
            # Reuse only with provenance: a fully valid prior
            # precalib record at this pin binding this exact
            # binary SHA. Otherwise abort; never reuse silently
            # and never overwrite/delete (operator removes it or
            # a fresh compile happens in its absence).
            prior = _valid_precalib_record(
                stage_dir, constants, deps["wrapper_sha256"],
                deps["repo_root"], validation_bases)
            if prior is None:
                raise Abort("binary exists with no valid precalib "
                            "provenance; abort (never reuse "
                            "silently)")
            binary_sha = sha256_file(binary)
            if binary_sha != prior["meta"]["binary_sha256"]:
                raise Abort("binary SHA != valid precalib "
                            "provenance; abort")
        if need_compile:
            check_floor(deps["mem_reader"](),
                        COMPILE_FLOOR_BYTES, "compile")
        _mem = deps["mem_reader"]()
        log_floor(log, _mem, PROBE_FLOOR_BYTES,
                  "precalib probe")
        check_floor(_mem, PROBE_FLOOR_BYTES,
                    "precalib probe")
    except Abort as e:
        log(f"pre-invocation abort: {e}")
        return 4
    except (OSError, ValueError, KeyError, TypeError,
            AttributeError, subprocess.CalledProcessError) as e:
        # Incl. head_fn/versions_fn check=True failures: exit 4
        # pre-invocation, never a traceback (wave195).
        log(f"pre-invocation abort: manifest/io {e!r}")
        return 4
    replacements = [(abs_splits, constants["splits_label"]),
                    (abs_dumpdir, "precalib-validation-staged-dumps"),
                    (deps["repo_root"], "."), (binary, binary_rel)]
    invocations, stderr_parts = {}, {}
    per_leaf_rel = os.path.relpath(paths["per_leaf"],
                                   deps["repo_root"])
    synth_exit = None
    def record(spec, result, meta_argv):
        return {"argv": meta_argv, "env": spec["env"],
                "exit_code": result["exit_code"],
                "wall_s": result["wall_s_micro"] / 10**6,
                "peak_rss_kib": result["peak_rss_kib"],
                "peak_rss_method": result["peak_rss_method"]}
    def finish(code):
        data = assemble_stderr(
            stderr_parts.get("compile") if "compile" in invocations
            else None,
            None if "compile" in invocations else "precalib-reuse",
            stderr_parts.get("probe", b""),
            stderr_parts.get("analyzer", b""), replacements)
        _write_excl(paths["stderr"], data)
        meta = {"schema": 1, "stage": "precalib",
                "created_utc": datetime.now(timezone.utc).strftime(
                    "%Y-%m-%dT%H:%M:%SZ"),
                "pinned_commit": constants["pinned_commit"],
                "binary_sha256": binary_sha,
                "compiler_version": compiler_version,
                "compile_flags": COMPILE_FLAGS,
                "python_version": python_version,
                "splits_label": constants["splits_label"],
                "splits_sha256": constants["splits_sha256"],
                "dumpdir_label": "precalib-validation-staged-dumps",
                "dump_set_sha256": dump_set,
                "dump_count": len(validation_bases),
                "dump_effort": constants["dump_effort"],
                "wrapper_sha256": deps["wrapper_sha256"],
                "git_status_porcelain": porcelain,
                "synthetic_logic_test_exit": synth_exit,
                "precalib_manifest_sha256": manifest_sha256,
                # Recorded verdict of THIS attempt: only a
                # finish(0) attempt may satisfy the held-out
                # guard (wave195 fail-open fix).
                "attempt_valid": code == 0}
        if "compile" in invocations:
            meta["compile"] = invocations["compile"]
        meta["probe"] = invocations.get("probe")
        meta["analyzer"] = invocations.get("analyzer")
        _write_excl(paths["meta"],
                    (json.dumps(meta, indent=1) + "\n").encode())
        return code
    try:
        # synthetic logic test first (no dumps read by it)
        spec = {"argv": ["python3",
                         "tools/inherit_synthetic_logic_test.py"],
                "env": env_analyzer(), "cwd": deps["repo_root"],
                "stdout_path": None, "rss_method": "rusage_children"}
        result = deps["measure_fn"](spec)
        synth_exit = result["exit_code"]
        if synth_exit != 0:
            _write_excl(paths["stdout"], b"")
            return finish(3)
        if need_compile:
            check_floor(deps["mem_reader"](),
                        COMPILE_FLOOR_BYTES, "compile")
            spec = {"argv": compile_argv(pinned7),
                    "env": env_compile(), "cwd": deps["repo_root"],
                    "stdout_path": None,
                    "rss_method": constants["compile_rss_method"]}
            result = deps["measure_fn"](spec)
            stderr_parts["compile"] = result.get("stderr_bytes", b"")
            invocations["compile"] = record(
                spec, result, compile_argv(pinned7))
            if result["exit_code"] != 0 or \
                    not os.path.isfile(binary):
                binary_sha = None
                _write_excl(paths["stdout"], b"")
                return finish(3)
            binary_sha = sha256_file(binary)
        _mem = deps["mem_reader"]()
        log_floor(log, _mem, PROBE_FLOOR_BYTES,
                  "precalib probe")
        check_floor(_mem, PROBE_FLOOR_BYTES,
                    "precalib probe")
        argv = [binary, abs_splits, abs_dumpdir, "validation", "1",
                per_leaf_rel, "--inherit-only", "--topk", "3",
                "--max-tracks", "3"]
        spec = {"argv": argv, "env": env_probe(),
                "cwd": deps["repo_root"],
                "stdout_path": paths["stdout"],
                "rss_method": "rusage_children"}
        result = deps["measure_fn"](spec)
        stderr_parts["probe"] = result.get("stderr_bytes", b"")
        invocations["probe"] = record(
            spec, result,
            ["env:OMP_NUM_THREADS=2", binary_rel, "<splits>",
             "<dumpdir>", "validation", "1", per_leaf_rel,
             "--inherit-only", "--topk", "3", "--max-tracks", "3"])
        if result["exit_code"] != 0:
            return finish(3)
        # Non-vacuity gate before the analyzer: probe exit 0 with
        # zero/wrong jobs is an invalid attempt, never success.
        try:
            stdout_rec = check_probe_stdout(
                _read_regular_bytes(paths["stdout"],
                                    "precalib stdout"))
            hdr, counts = stdout_rec["header"], \
                stdout_rec["counts"]
            if hdr["split"] != "validation" or \
                    hdr["split_entries"] != len(validation_bases) \
                    or hdr["dumps_present"] != \
                    len(validation_bases) or \
                    hdr["tracks_to_run"] != PRECALIB_TRACKS or \
                    counts["tracks_done"] != PRECALIB_TRACKS or \
                    counts["scored_usable"] <= 0:
                raise Abort("precalib probe stdout vacuous/"
                            "population mismatch")
        except (Abort, OSError) as e:
            log(f"precalib invalid attempt: {e}")
            return finish(3)
        spec = {"argv": analyzer_argv(per_leaf_rel),
                "env": env_analyzer(), "cwd": deps["repo_root"],
                "stdout_path": paths["analyzer"],
                "rss_method": "rusage_children"}
        result = deps["measure_fn"](spec)
        stderr_parts["analyzer"] = result.get("stderr_bytes", b"")
        invocations["analyzer"] = record(
            spec, result, analyzer_argv(per_leaf_rel))
        if result["exit_code"] != 0:
            return finish(3)
        # Full non-vacuity + agreement re-check; analyzer exit 0
        # on empty rows, drift, or binary/HEAD movement = invalid.
        try:
            rows = check_per_leaf_text(
                _read_regular_bytes(paths["per_leaf"],
                                    "precalib per-leaf"))
            analyzer_rec = check_analyzer_text(
                _read_regular_bytes(paths["analyzer"],
                                    "precalib analyzer"))
            _check_precalib_outputs(stdout_rec, rows, analyzer_rec,
                                    len(validation_bases),
                                    first3_bases)
            if sha256_file(binary) != binary_sha:
                raise Abort("precalib binary drift after invocation")
            post_head, post_porcelain = deps["head_fn"]()
            if post_head != head:
                raise Abort("precalib HEAD drift after invocation")
            if post_porcelain != "":
                raise Abort("precalib tree drift after invocation: "
                            + post_porcelain)
        except (Abort, OSError,
                subprocess.CalledProcessError) as e:
            log(f"precalib invalid attempt: {e}")
            return finish(3)
        return finish(0)
    except Abort as e:
        log(f"abort after attempt consumed: {e}")
        return 3
    except (OSError, subprocess.CalledProcessError) as e:
        # Artefact write/io failure after attempt consumed: meta
        # may be absent, so _valid_precalib_record stays False.
        log(f"io failure after attempt consumed: {e!r}")
        return 3

def dry_run(repo_root=None, stage_dir=None):
    """No files, no invocation: report constants/pin/RAM/tree
    refusal state. Exit 0 only if a stage could start; else 4."""
    reasons = []
    try:
        check_constants_complete(CONSTANTS)
    except Abort as e:
        reasons.append(str(e))
    if repo_root is not None and not reasons:
        try:
            head, porcelain = _real_deps(
                repo_root, stage_dir)["head_fn"]()
            if porcelain != "":
                reasons.append("tree not clean / pin drift "
                               f"(tracked/untracked/shadow): "
                               f"{porcelain}")
        except (Abort, OSError,
                subprocess.CalledProcessError) as e:
            reasons.append(f"tree check failed: {e!r}")
    try:
        mem = read_memavailable_bytes()
    except (Abort, OSError) as e:
        mem = 0
        reasons.append(f"MemAvailable unreadable: {e!r}")
    if mem < COMPILE_FLOOR_BYTES:
        reasons.append(f"MemAvailable {mem} < 1.25 GiB compile "
                       f"floor (F4)")
    print(json.dumps({"dry_run": True,
                      "pinned_commit": CONSTANTS["pinned_commit"],
                      "mem_available_bytes": mem,
                      "compile_floor_bytes": COMPILE_FLOOR_BYTES,
                      "refusals": reasons}, indent=1))
    return 4 if reasons else 0

def main(argv):
    if argv == ["--measure"]:
        spec = json.loads(sys.stdin.read())
        print(json.dumps(measure_child(spec)), flush=True)
        return 0
    repo_root = os.path.dirname(os.path.dirname(
        os.path.abspath(__file__)))
    stage_dir = os.path.join(repo_root, "docs", "corpus")
    if argv == ["--dry-run"]:
        return dry_run(repo_root, stage_dir)
    if len(argv) == 4 and argv[0] == "precalib":
        return precalib_parent(argv[1], argv[2], argv[3],
                               _real_deps(repo_root, stage_dir))
    if len(argv) != 3 or argv[0] not in STAGES:
        print("usage: inherit_form2_wrapper.py "
              "<calib3|gate-topk3|gate-topk8> <abs-splits> "
              "<abs-dumpdir> | precalib <abs-splits> "
              "<abs-validation-dumpdir> <abs-manifest> | --dry-run",
              file=sys.stderr)
        return 2
    return parent(argv[0], argv[1], argv[2],
                  _real_deps(repo_root, stage_dir))

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

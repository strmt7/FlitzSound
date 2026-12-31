#!/usr/bin/env python3
"""Independent row-v2 / bundle-row dry-run checker for corpus-449.

docs/AI_CORPUS449_FREEZE.md section 8 owes I1 (row-v2 extractor
with aligned p_bundle join, abort on mismatch) and I2 (65-feature
trainer; feat[64] load assertion; soft-min finite-difference
gradient check, section 1). Neither C++ body exists yet and
tools/ai449_rows.hpp is inert/uncompiled, so the first I1/I2
smoke would otherwise be checked only by the same C++ code that
produced the rows. This stdlib-only checker is that independent
second implementation of the pinned formats/math:

  RowV2 (80 bytes LE): feat[65] int8 @0, pad0[3]=0 @65,
    p_enh u16 @68, p_bundle u16 @70 (both Q15 1..32767),
    bit u8 @72 (0|1), pad1[3]=0 @73, leaf_id i32 @76 (>0);
    feat[i] >= -127 and feat[64] == logit_feat(p_bundle),
    recomputed from kLogitQ12 parsed out of
    core/include/flitzsound/enhanced_tables.hpp (never copied).
  BundleRow (8 bytes LE): p_bundle u16 @0, bit u8 @2, pad=0 @3,
    leaf_id u32 @4 (>0). With --bundle-rows the join must be
    exact: same count, and p_bundle/bit/leaf_id equal per index.

It also runs the section 1 soft-min gradient identity
(d loss/dL = (sigmoid((CE_bundle-CE_mlp)/tau)+0.1)*(sigmoid(L)-y),
tau=0.05) as a central finite difference (eps 1e-6, rel tol 1e-5,
the section 9.7 parameters) over the checked rows at delta=0, or
over a fixed small set in --self-test. This dry-run refuses only
when both abs error > 1e-7 and rel error > 1e-5: at extreme
p_enh the analytic gradient is ~1e-5 and central-difference
rounding alone approaches 1e-5 relative, so a rel-only rule
would false-refuse valid rows. The I2 gate check itself remains
section 9.7 verbatim in the trainer; this is not that check.
That is a math smoke, not
training: no weights, no corpus audio, no gate artifact, and it
decides neither B2 (audio root/mapping) nor the I2 build flags.
An empty row file is a refusal, never a pass. Leaf ordering is
not pinned for row files and is deliberately not enforced here.

Usage:
  ai449_row_check.py ROWS.bin [--bundle-rows BUNDLE.bin]
                     [--logit-header PATH]
  ai449_row_check.py --self-test
Exit codes: 0 = verified, 1 = refusal, 2 = usage error.
"""
import hashlib
import math
import os
import stat
import re
import struct
import sys
import tempfile

ROW = struct.Struct("<65b3xHHB3xi")
BUNDLE = struct.Struct("<HBBI")
TAU = 0.05
assert ROW.size == 80 and BUNDLE.size == 8


class CheckError(Exception):
    pass


_MAX_BYTES = None  # frozen row files are 3.8-5.2 GB (freeze s6)


def _read_regular(path, cap=_MAX_BYTES):
    """Regular non-symlink file only (FIFO would hang open())."""
    flags = os.O_RDONLY | getattr(os, "O_NONBLOCK", 0) \
        | getattr(os, "O_NOFOLLOW", 0)
    try:
        fd = os.open(path, flags)
    except OSError as exc:
        raise CheckError("cannot read %s: %s" % (path, exc))
    try:
        st = os.fstat(fd)
        if not stat.S_ISREG(st.st_mode):
            raise CheckError("%s: not a regular file" % path)
        if cap is not None and st.st_size > cap:
            raise CheckError("%s: over %d bytes" % (path, cap))
        chunks, total = [], 0
        while True:
            chunk = os.read(fd, 1 << 20)
            if not chunk:
                break
            total += len(chunk)
            if cap is not None and total > cap:
                raise CheckError("%s: over %d bytes" % (path, cap))
            chunks.append(chunk)
        after = os.fstat(fd)
        # ctime_ns included (as in the manifest/audio checkers):
        # mtime can be restored with utime after an in-place
        # same-size rewrite, ctime cannot (unprivileged).
        if (after.st_ino, after.st_size, after.st_mtime_ns,
                after.st_ctime_ns) != \
                (st.st_ino, st.st_size, st.st_mtime_ns,
                 st.st_ctime_ns):
            raise CheckError("%s: changed while reading" % path)
        return b"".join(chunks)
    except OSError as exc:
        raise CheckError("cannot read %s: %s" % (path, exc))
    finally:
        os.close(fd)


def _strip_literals_and_comments(text, path):
    """Blank comments and string/char/raw literals (C++ lexing,
    enough for a generated tables header); refuse unterminated
    ones. Newlines are preserved so directive lines stay lines."""
    out = []
    i, n = 0, len(text)
    while i < n:
        two = text[i:i + 2]
        if two == "//":
            j = text.find("\n", i)
            i = n if j < 0 else j
            out.append(" ")
        elif two == "/*":
            j = text.find("*/", i + 2)
            if j < 0:
                raise CheckError("%s: unterminated comment" % path)
            out.append(" " + "\n" * text.count("\n", i, j))
            i = j + 2
        elif text[i] == '"' or (
                text[i] == "'" and not (
                    i > 0 and text[i - 1].isdigit()
                    and i + 1 < n and text[i + 1].isdigit())):
            quote = text[i]
            j = i + 1
            while j < n and text[j] != quote:
                if text[j] == "\\":
                    j += 1
                elif text[j] == "\n":
                    break
                j += 1
            if j >= n or text[j] != quote:
                raise CheckError("%s: unterminated literal" % path)
            out.append(" ")
            i = j + 1
        elif re.match(r'(?:u8|u|U|L)?R"', text[i:i + 4]) \
                and (i == 0 or not (text[i - 1].isalnum()
                                    or text[i - 1] == "_")):
            quote_at = text.index('"', i, i + 4)
            j = text.find("(", quote_at + 1)
            if j < 0 or j - quote_at > 18:
                raise CheckError("%s: malformed raw literal" % path)
            end = ")" + text[quote_at + 1:j] + '"'
            k = text.find(end, j)
            if k < 0:
                raise CheckError("%s: unterminated raw literal"
                                 % path)
            out.append(" " + "\n" * text.count("\n", i, k))
            i = k + len(end)
        else:
            out.append(text[i])
            i += 1
    return "".join(out)


def load_logit_table(path, return_hash=False):
    raw = _read_regular(path, cap=64 * 1024 * 1024)
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise CheckError("%s: logit header is not UTF-8: %s"
                         % (path, exc))
    # A table inside a comment, string/char/raw literal, or a
    # preprocessor-disabled block is a decoy the compiler
    # ignores; validating against it diverges from the compiled
    # table. Wave202 stripped comments only: a table in #if 0,
    # in a string literal, or hidden behind a "/*" string (real
    # table stripped, decoy kept) all validated (wave203).
    # Translation phase 2: line splices are removed before
    # comment/literal lexing, so "/\<LF>/ decl" is a comment
    # to the compiler (wave203 spliced-comment decoy).
    text = text.replace("\\\r\n", "").replace("\\\n", "")
    text = _strip_literals_and_comments(text, path)
    if "\\" in text:
        # No backslash survives outside literals/comments in a
        # generated tables header; one here is a universal-
        # character-name escape (kLogit\u005112 is the same
        # identifier to the compiler, invisible to the count
        # below) or other trickery. Refuse.
        raise CheckError("%s: backslash outside literal/comment "
                         "refused (UCN decoy risk)" % path)
    # Digraph "%:" is "#" to the compiler, so "%: define ..." /
    # "%: include ..." would bypass the directive check below
    # (wave363). A generated tables header contains no "%".
    if "%:" in text:
        raise CheckError("%s: digraph directive refused (decoy "
                         "table risk)" % path)
    # Only the generated header's own directives may appear:
    # conditionals can disable the table, #define can rename
    # kLogitQ12 or its values, and an unfollowed #include can
    # do both from another file (wave363: #include "evil.hpp"
    # defining kLogitQ12 as another name validated). Allowlist
    # exactly what gen_enhanced_tables.py emits.
    for line in text.splitlines():
        stripped = line.strip()
        if stripped.startswith("#") and not re.fullmatch(
                r"#\s*(?:pragma\s+once|include\s*<cstdint>)",
                stripped):
            raise CheckError(
                "%s: preprocessor directive %r refused (decoy "
                "table risk)"
                % (path, (stripped.split() or ["#"])[0]))
    if text.count("kLogitQ12") != 1:
        raise CheckError("%s: %d kLogitQ12 mentions, want 1"
                         % (path, text.count("kLogitQ12")))
    found = re.findall(
        r"inline\s+constexpr\s+int32_t\s+kLogitQ12\[32768\]"
        r"\s*=\s*\{(.*?)\};", text, re.S)
    if len(found) != 1:
        raise CheckError("%s: %d kLogitQ12[32768] tables, want 1"
                         % (path, len(found)))
    m = type("M", (), {"group": lambda self, i: found[0]})()
    toks = m.group(1).replace(",", " ").split()
    # Canonical decimal tokens only (wave335 + wave363):
    # Python int() is not C++ integer-literal lexing -- "01000"
    # is 1000 here but octal 512 to the compiler, "08" is not
    # a valid literal at all, and "1_000", a leading "+", and
    # non-ASCII decimal digits parse here but are ill-formed
    # C++. The generated header emits plain decimal only;
    # accepting any other spelling validates feat[64] against
    # a table the compiled trainer/decoder does not have.
    if any(not re.fullmatch(r"-?(?:0|[1-9][0-9]*)", tok)
           for tok in toks):
        raise CheckError("%s: kLogitQ12 has a non-canonical "
                         "integer entry" % path)
    try:
        table = [int(tok) for tok in toks]
    except ValueError:
        raise CheckError("%s: kLogitQ12 has a non-integer entry" % path)
    if len(table) != 32768:
        raise CheckError("%s: kLogitQ12 has %d entries, want 32768"
                         % (path, len(table)))
    # Shape of the real table: a supplied all-zero/decoy table
    # would make the feat[64] check vacuous.
    if table[0] != 0 or table[16384] != 0 \
            or not table[1] < 0 < table[32767] \
            or not 30000 <= table[32767] <= 60000 \
            or any(not -2**31 <= v < 2**31 for v in table) \
            or any(table[i] > table[i + 1] for i in range(1, 32767)) \
            or any(table[32768 - i] != -table[i]
                   for i in range(1, 32768)):
        raise CheckError("%s: kLogitQ12 fails shape checks "
                         "(zero/monotone/antisymmetric)" % path)
    if return_hash:
        return table, hashlib.sha256(raw).hexdigest()
    return table


def _round_div_away(num, den):
    return (num + den // 2) // den if num >= 0 else -((-num + den // 2) // den)


def bundle_logit_feat(table, p_bundle):
    p = max(1, min(32767, p_bundle))
    return max(-127, min(127, _round_div_away(table[p], 256)))


def parse_rows(raw, table):
    if not raw:
        raise CheckError("row file is empty")
    if len(raw) % ROW.size:
        raise CheckError("row file size %d is not a multiple of 80"
                         % len(raw))
    rows = []
    for i in range(len(raw) // ROW.size):
        fields = ROW.unpack_from(raw, i * ROW.size)
        feat, p_enh, p_bundle, bit, leaf_id = (
            fields[:65], fields[65], fields[66], fields[67], fields[68])
        # struct 'x' pad bytes are skipped on unpack; check raw pads.
        base = i * ROW.size
        if raw[base + 65:base + 68] != b"\0\0\0" or \
                raw[base + 73:base + 76] != b"\0\0\0":
            raise CheckError("row %d: pad bytes nonzero" % i)
        if not 1 <= p_enh <= 32767:
            raise CheckError("row %d: p_enh %d out of Q15 range" % (i, p_enh))
        if not 1 <= p_bundle <= 32767:
            raise CheckError("row %d: p_bundle %d out of Q15 range"
                             % (i, p_bundle))
        if bit > 1:
            raise CheckError("row %d: bit %d not 0|1" % (i, bit))
        if min(feat) < -127:
            raise CheckError("row %d: feat below -127 clamp" % i)
        if leaf_id <= 0:
            raise CheckError("row %d: leaf_id %d not > 0" % (i, leaf_id))
        want = bundle_logit_feat(table, p_bundle)
        if feat[64] != want:
            raise CheckError("row %d: feat[64]=%d != logit_feat(p_bundle)=%d"
                             % (i, feat[64], want))
        rows.append((p_enh, p_bundle, bit, leaf_id))
    return rows


def parse_bundle_rows(raw):
    if not raw:
        raise CheckError("bundle-row file is empty")
    if len(raw) % BUNDLE.size:
        raise CheckError("bundle-row file size %d is not a multiple of 8"
                         % len(raw))
    out = []
    for i in range(len(raw) // BUNDLE.size):
        p_bundle, bit, pad, leaf_id = BUNDLE.unpack_from(raw, i * BUNDLE.size)
        if pad:
            raise CheckError("bundle row %d: pad nonzero" % i)
        if not 1 <= p_bundle <= 32767:
            raise CheckError("bundle row %d: p_bundle %d out of Q15 range"
                             % (i, p_bundle))
        if bit > 1:
            raise CheckError("bundle row %d: bit %d not 0|1" % (i, bit))
        if leaf_id == 0:
            raise CheckError("bundle row %d: leaf_id zero" % i)
        out.append((p_bundle, bit, leaf_id))
    return out


def check_join(rows, bundle):
    if len(rows) != len(bundle):
        raise CheckError("join count mismatch: %d rows vs %d bundle rows"
                         % (len(rows), len(bundle)))
    for i, ((_, p_bundle, bit, leaf_id), brow) in enumerate(zip(rows, bundle)):
        if (p_bundle, bit, leaf_id) != brow:
            raise CheckError(
                "join mismatch at %d: row (p_bundle=%d,bit=%d,leaf_id=%d) "
                "!= bundle %r" % (i, p_bundle, bit, leaf_id, brow))


def _softplus(x):
    return x + math.log1p(math.exp(-x)) if x > 0 else math.log1p(math.exp(x))


def _sigmoid(x):
    return 1.0 / (1.0 + math.exp(-x)) if x >= 0 else \
        math.exp(x) / (1.0 + math.exp(x))


def _ce_bundle(p_bundle, y):
    p = p_bundle / 32768.0
    return -(y * math.log(p) + (1 - y) * math.log(1.0 - p))


def _loss(logit_l, ce_bundle, y):
    ce_mlp = _softplus(logit_l) - y * logit_l
    m = min(ce_mlp, ce_bundle)
    softmin = m - TAU * math.log(math.exp(-(ce_mlp - m) / TAU)
                                  + math.exp(-(ce_bundle - m) / TAU))
    return softmin + 0.1 * ce_mlp


def gradient_check(rows):
    """Central finite difference vs analytic d loss/dL at delta=0."""
    worst_rel = 0.0
    worst_abs = 0.0
    for p_enh, p_bundle, bit, _leaf in rows:
        logit_l = math.log(p_enh / 32768.0) - math.log(1.0 - p_enh / 32768.0)
        ce_b = _ce_bundle(p_bundle, bit)
        eps = 1e-6
        numeric = (_loss(logit_l + eps, ce_b, bit)
                   - _loss(logit_l - eps, ce_b, bit)) / (2.0 * eps)
        ce_mlp = _softplus(logit_l) - bit * logit_l
        analytic = (_sigmoid((ce_b - ce_mlp) / TAU) + 0.1) * \
            (_sigmoid(logit_l) - bit)
        err = abs(numeric - analytic)
        worst_abs = max(worst_abs, err)
        worst_rel = max(worst_rel, err / max(abs(analytic), 1e-12))
        if err > 1e-7 and err > 1e-5 * abs(analytic):
            raise CheckError(
                "soft-min gradient check abs error %.3g, rel %.3g"
                % (err, err / max(abs(analytic), 1e-12)))
    return worst_rel, worst_abs


def default_header():
    here = os.path.dirname(os.path.abspath(__file__))
    return os.path.join(here, "..", "core", "include", "flitzsound",
                        "enhanced_tables.hpp")


def _read(path):
    return _read_regular(path)


def run(rows_path, bundle_path, header_path):
    table, header_sha = load_logit_table(header_path,
                                         return_hash=True)
    raw_rows = _read(rows_path)
    rows = parse_rows(raw_rows, table)
    joined = "none"
    bundle_sha = "none"
    if bundle_path is not None:
        raw_bundle = _read(bundle_path)
        check_join(rows, parse_bundle_rows(raw_bundle))
        joined = "exact"
        bundle_sha = hashlib.sha256(raw_bundle).hexdigest()
    worst_rel, worst_abs = gradient_check(rows)
    leaves = len({r[3] for r in rows})
    ones = sum(r[2] for r in rows)
    print("ai449_row_check: OK rows=%d leaves=%d ones=%d join=%s "
          "rows_sha256=%s bundle_sha256=%s header_sha256=%s "
          "softmin_grad_rel=%.3g abs=%.3g (dry-run only, no gate artifact)"
          % (len(rows), leaves, ones, joined,
             hashlib.sha256(raw_rows).hexdigest(), bundle_sha,
             header_sha,
             worst_rel, worst_abs))
    return 0


def _make_row(table, p_enh, p_bundle, bit, leaf_id, feat64=None):
    feat = [0] * 65
    feat[64] = bundle_logit_feat(table, p_bundle) if feat64 is None else feat64
    return ROW.pack(*(feat + [p_enh, p_bundle, bit, leaf_id]))


def self_test(header_path):
    table = load_logit_table(header_path)
    good = b"".join([
        _make_row(table, 16384, 16384, 1, 1),
        _make_row(table, 100, 32600, 0, 1),
        _make_row(table, 32600, 100, 1, 2),
        _make_row(table, 1, 32767, 0, 7),
        _make_row(table, 32767, 1, 1, 7),
    ])
    bundle = b"".join(BUNDLE.pack(p, b, 0, leaf) for p, b, leaf in
                       [(16384, 1, 1), (32600, 0, 1), (100, 1, 2),
                        (32767, 0, 7), (1, 1, 7)])
    accepts = 0
    refusals = 0

    def expect_ok(raw, brow=None):
        nonlocal accepts
        rows = parse_rows(raw, table)
        if brow is not None:
            check_join(rows, parse_bundle_rows(brow))
        gradient_check(rows)
        accepts += 1

    def expect_refused(raw, brow=None):
        nonlocal refusals
        try:
            rows = parse_rows(raw, table)
            if brow is not None:
                check_join(rows, parse_bundle_rows(brow))
            gradient_check(rows)
        except CheckError:
            refusals += 1
            return
        raise CheckError("self-test: bad input was accepted")

    expect_ok(good)
    expect_ok(good, bundle)
    expect_refused(b"")                                   # empty
    expect_refused(good + b"\0")                          # truncated
    bad = bytearray(good); bad[65] = 1
    expect_refused(bytes(bad))                            # pad0 nonzero
    bad = bytearray(good); bad[73] = 1
    expect_refused(bytes(bad))                            # pad1 nonzero
    expect_refused(_make_row(table, 0, 16384, 1, 1))      # p_enh range
    expect_refused(_make_row(table, 16384, 0, 1, 1))      # p_bundle range
    expect_refused(_make_row(table, 16384, 16384, 2, 1))  # bit
    expect_refused(_make_row(table, 16384, 16384, 1, 0))  # leaf_id
    expect_refused(_make_row(table, 16384, 16384, 1, 1,
                             feat64=bundle_logit_feat(table, 16384) + 1))
    bad_feat = bytearray(good); bad_feat[0] = 0x80        # feat -128
    expect_refused(bytes(bad_feat))
    expect_refused(good, bundle[:-8])                     # join count
    expect_refused(good, BUNDLE.pack(16384, 0, 0, 1) + bundle[8:])  # join bit
    expect_refused(good, BUNDLE.pack(16384, 1, 1, 1) + bundle[8:])  # pad
    # End-to-end through real files, incl. header table parse.
    with tempfile.TemporaryDirectory() as tmp:
        rp = os.path.join(tmp, "rows.bin")
        bp = os.path.join(tmp, "bundle.bin")
        with open(rp, "wb") as fh:
            fh.write(good)
        with open(bp, "wb") as fh:
            fh.write(bundle)
        if run(rp, bp, header_path) != 0:
            raise CheckError("self-test: end-to-end run failed")
        # Comment decoy / all-zero table must not validate.
        # Wave203: shaped-table decoys in #if 0, string and raw
        # literals, and a "/*" string hiding the real table
        # while a decoy declaration follows, must not validate.
        shaped = ",".join(map(str, table))
        decl = "inline constexpr int32_t kLogitQ12[32768]={%s};"
        # Wave335 + wave363: non-canonical entry spellings
        # (octal, underscore, leading +, non-ASCII digits)
        # parse as the same decimal under Python int() but
        # are a different value / ill-formed for the compiler.
        toks = shaped.split(",")
        oi = next(i for i, tok in enumerate(toks)
                  if int(tok) >= 1000
                  and all(c <= "7" for c in tok))
        octal = toks[:]
        octal[oi] = "0" + octal[oi]
        underscored = toks[:]
        underscored[oi] = underscored[oi][:1] + "_" \
            + underscored[oi][1:]
        plus = toks[:]
        plus[oi] = "+" + plus[oi]
        unicode_digits = toks[:]
        unicode_digits[oi] = "".join(
            chr(0x660 + int(c)) for c in unicode_digits[oi])
        for name, text in (
                ("decoy", "/* kLogitQ12[32768]={%s}; */"
                 % ",".join(["0"] * 32768)),
                ("zero", decl % ",".join(["0"] * 32768)),
                ("if0", "#if 0\n" + decl % shaped + "\n#endif\n"),
                ("ifdef", "#ifdef NEVER_XYZ\n" + decl % shaped
                 + "\n#endif\n"),
                ("string", 'const char* s="' + decl % shaped
                 + '";\n'),
                ("rawstring", 'const char* s=u8R"(' + decl % shaped
                 + ')";\n'),
                ("hide", 'const char* s="/*";\n' + decl % shaped
                 + '\nconst char* e="*/";\n' + decl % shaped
                 + "\n"),
                ("define", "#define kLogitQ12 other\n"
                 + decl % shaped + "\n"),
                ("splice", "/\\\n/ " + decl % shaped + "\n"),
                ("ucn", "inline constexpr int32_t "
                 "kLogit\\u005112[32768]={"
                 + ",".join(["0"] * 32768) + "};\n"
                 + decl % shaped + "\n"),
                # Wave363: unfollowed includes can rename the
                # table from another file; "%:" is "#" to the
                # compiler and bypassed the directive check.
                ("include", '#include "evil.hpp"\n'
                 + decl % shaped + "\n"),
                ("sysinclude", "#include <evil.hpp>\n"
                 + decl % shaped + "\n"),
                ("digraph", "%: define int32_t int16_t\n"
                 + decl % shaped + "\n"),
                ("octal", decl % ",".join(octal) + "\n"),
                ("underscore", decl % ",".join(underscored)
                 + "\n"),
                ("plus", decl % ",".join(plus) + "\n"),
                ("unicode-digits",
                 decl % ",".join(unicode_digits) + "\n")):
            hp = os.path.join(tmp, name + ".hpp")
            with open(hp, "w", encoding="utf-8") as fh:
                fh.write(text)
            try:
                load_logit_table(hp)
            except CheckError:
                refusals += 1
            else:
                raise CheckError("self-test: %s header accepted" % name)
    # Pin the case count: a lost/truncated case must not pass
    # as a smaller green self-test (wave363).
    if (accepts, refusals) != (2, 30):
        raise CheckError("self-test: %d accepts, %d refusals, "
                         "want 2/30 (case lost?)"
                         % (accepts, refusals))
    print("ai449_row_check self-test: OK (%d accepts, %d refusals, "
          "synthetic fixture only)" % (accepts, refusals))
    return 0


def main(argv):
    header = default_header()
    header_given = False
    bundle = None
    positional = []
    i = 1
    while i < len(argv):
        arg = argv[i]
        if arg == "--self-test" and len(argv) == 2:
            try:
                return self_test(header)
            except CheckError as exc:
                print("ai449_row_check: REFUSED: %s" % exc, file=sys.stderr)
                return 1
        if arg in ("--bundle-rows", "--logit-header"):
            if i + 1 >= len(argv):
                print("usage: %s ROWS.bin [--bundle-rows B] "
                      "[--logit-header H] | --self-test" % argv[0],
                      file=sys.stderr)
                return 2
            if argv[i + 1].startswith("-"):
                print("ai449_row_check: %s needs a path" % arg,
                      file=sys.stderr)
                return 2
            if arg == "--bundle-rows":
                if bundle is not None:
                    print("ai449_row_check: duplicate --bundle-rows",
                          file=sys.stderr)
                    return 2
                bundle = argv[i + 1]
            else:
                if header_given:
                    print("ai449_row_check: duplicate --logit-header",
                          file=sys.stderr)
                    return 2
                header_given = True
                header = argv[i + 1]
            i += 2
        elif arg.startswith("-"):
            print("ai449_row_check: unknown flag %s" % arg, file=sys.stderr)
            return 2
        else:
            positional.append(arg)
            i += 1
    if len(positional) != 1:
        print("usage: %s ROWS.bin [--bundle-rows B] [--logit-header H] "
              "| --self-test" % argv[0], file=sys.stderr)
        return 2
    try:
        return run(positional[0], bundle, header)
    except CheckError as exc:
        print("ai449_row_check: REFUSED: %s" % exc, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

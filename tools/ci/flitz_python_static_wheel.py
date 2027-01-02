"""Exact prior hosted public PEP740 wheel acquisition and verification + bounded local child custody.
No package install, no credential use; supplier release signature and RECORD reverified for each producer.
"""

from __future__ import annotations

import base64
import csv
import hashlib
import io
import json
import os
import re
import resource
import signal
import ssl
import stat
import struct
import subprocess
import tarfile
import time
import urllib.parse
import urllib.request
import zipfile
import zlib
from datetime import UTC, datetime
from pathlib import Path

NAME = "coverage-7.18.1-py3-none-any.whl"
WHEEL_SHA = "486a562b751ef2c6126841d18bfdea0b74ad499ddebf2ed9b0ed229102f85610"
WHEEL_URL = (
    "https://files.pythonhosted.org/packages/e4/2d/27ee839feb643c61e1c836a1f259e7e8189368a27dfdd10729c4c1d8296e/" + NAME
)
PROV_URL = "https://pypi.org/integrity/coverage/7.18.1/" + NAME + "/provenance"
PROV_SHA = "41f335e60dedd7393f93475ecd35e1f7e43686d70b5aed2dd1d04fd7c109f07b"
BUNDLE_SHA = "f42d4c053a30b70c02c9310eae28fba9b2445cb215746cfbf403e7821e5c9cbd"
SOURCE = "5e23de7c3db27eaead6e140f96b8f6e6d4a3c6c7"
CERT = "https://github.com/coveragepy/coveragepy/.github/workflows/publish.yml@refs/heads/main"
ISSUER = "https://token.actions.githubusercontent.com"
PREDICATE = "https://docs.pypi.org/attestations/publish/v1"


class Hold(RuntimeError):
    pass


def need(ok: bool, label: str) -> None:
    if not ok:
        raise Hold(label)


def sha(raw: bytes) -> str:
    return hashlib.sha256(raw).hexdigest()


def strict_json(raw: bytes):
    def pairs(xs):
        d = {}
        for k, v in xs:
            need(k not in d, "duplicate-json")
            d[k] = v
        return d

    need(0 < len(raw) <= 1024 * 1024, "json-size")
    return json.loads(raw.decode("utf-8"), object_pairs_hook=pairs)


def exact_file(path: Path, size: int, digest: str) -> bytes:
    before = path.lstat()
    need(stat.S_ISREG(before.st_mode) and before.st_nlink == 1 and before.st_size == size, "file-shape")
    mark = (
        before.st_dev,
        before.st_ino,
        before.st_mode,
        before.st_nlink,
        before.st_size,
        before.st_mtime_ns,
        before.st_ctime_ns,
    )
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)

    def held_mark():
        st = os.fstat(fd)
        return (st.st_dev, st.st_ino, st.st_mode, st.st_nlink, st.st_size, st.st_mtime_ns, st.st_ctime_ns)

    def held_read():
        chunks = []
        remaining = size
        while remaining:
            part = os.read(fd, min(65536, remaining))
            need(bool(part), "file-short")
            chunks.append(part)
            remaining -= len(part)
        need(os.read(fd, 1) == b"" and held_mark() == mark, "file-mark")
        return b"".join(chunks)

    try:
        need(held_mark() == mark, "file-mark")
        raw = held_read()
        os.lseek(fd, 0, os.SEEK_SET)
        need(held_read() == raw, "file-repeat")
    finally:
        os.close(fd)
    after = path.lstat()
    need(
        mark
        == (
            after.st_dev,
            after.st_ino,
            after.st_mode,
            after.st_nlink,
            after.st_size,
            after.st_mtime_ns,
            after.st_ctime_ns,
        )
        and sha(raw) == digest,
        "file-pin",
    )
    return raw


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        raise Hold("download-redirect")


def acquire(url: str, out: Path, extent: int, digest: str, *, context=None) -> bytes:
    request = urllib.request.Request(
        url, headers={"Accept-Encoding": "identity", "User-Agent": "Flitz-coverage-qualification"}
    )
    deadline = time.monotonic() + 40
    if context is None:
        opener = urllib.request.build_opener(urllib.request.ProxyHandler({}), NoRedirect())
    else:
        need(
            type(context) is ssl.SSLContext and context.check_hostname and context.verify_mode == ssl.CERT_REQUIRED,
            "download-private-tls",
        )
        opener = urllib.request.build_opener(
            urllib.request.ProxyHandler({}), NoRedirect(), urllib.request.HTTPSHandler(context=context)
        )
    with opener.open(request, timeout=10) as response:
        need(
            response.geturl() == url
            and response.status == 200
            and response.headers.get("Content-Encoding", "identity") == "identity",
            "download-origin",
        )
        parts = []
        remaining = extent
        while remaining:
            need(time.monotonic() < deadline, "download-deadline")
            part = response.read(min(remaining, 65536))
            need(bool(part), "download-short")
            parts.append(part)
            remaining -= len(part)
        need(time.monotonic() < deadline and response.read(1) == b"" and time.monotonic() < deadline, "download-eof")
        raw = b"".join(parts)
        need(len(raw) == extent and sha(raw) == digest, "download-pin")
    exclusive(out, raw)
    return exact_file(out, extent, digest)


def bundle_from_pep740(raw: bytes) -> bytes:
    p = strict_json(raw)
    need(type(p) is dict and p.get("version") == 1 and len(p.get("attestation_bundles", [])) == 1, "provenance")
    b = p["attestation_bundles"][0]
    need(
        b["publisher"]
        == {"environment": "pypi", "kind": "GitHub", "repository": "coveragepy/coveragepy", "workflow": "publish.yml"}
        and len(b["attestations"]) == 1,
        "publisher",
    )
    a = b["attestations"][0]
    need(a["version"] == 1 and len(a["verification_material"]["transparency_entries"]) == 1, "attestation")
    env = a["envelope"]
    material = a["verification_material"]
    statement = strict_json(base64.b64decode(env["statement"], validate=True))
    need(
        statement["predicateType"] == PREDICATE
        and statement["subject"] == [{"name": NAME, "digest": {"sha256": WHEEL_SHA}}],
        "statement",
    )
    converted = {
        "mediaType": "application/vnd.dev.sigstore.bundle.v0.3+json",
        "verificationMaterial": {
            "certificate": {"rawBytes": material["certificate"]},
            "tlogEntries": material["transparency_entries"],
        },
        "dsseEnvelope": {
            "payload": env["statement"],
            "payloadType": "application/vnd.in-toto+json",
            "signatures": [{"keyid": "", "sig": env["signature"]}],
        },
    }
    out = (json.dumps(converted, separators=(",", ":")) + "\n").encode("utf-8")
    need(len(out) == 9553 and sha(out) == BUNDLE_SHA, "converted-bundle")
    return out


def inert_wheel(raw: bytes) -> None:
    with zipfile.ZipFile(io.BytesIO(raw)) as archive:
        info = archive.infolist()
        need(len(info) == 61 and len({i.filename for i in info}) == 61, "wheel-roster")
        contents = {}
        total = 0
        for i in info:
            name = i.filename
            need(
                name == "a1_coverage.pth" or name.startswith(("coverage/", "coverage-7.18.1.dist-info/")), "member-root"
            )
            need(
                all(part and part not in (".", "..") for part in name.split("/"))
                and name.isascii()
                and not any(c in name for c in ("\\", ":"))
                and not stat.S_ISLNK(i.external_attr >> 16),
                "member-path",
            )
            need(
                not i.flag_bits & 1
                and i.compress_type in (0, 8)
                and 0 <= i.file_size <= 512 * 1024
                and i.file_size <= max(4096, 100 * max(i.compress_size, 1)),
                "member-shape",
            )
            total += i.file_size
            need(total <= 2 * 1024 * 1024, "wheel-expand")
            contents[name] = archive.read(i)
            need(len(contents[name]) == i.file_size, "member-size")
        need(total == 732500 and not any(n.endswith((".dll", ".exe", ".so", ".pyd")) for n in contents), "wheel-pure")
        record = "coverage-7.18.1.dist-info/RECORD"
        rows = list(csv.reader(io.StringIO(contents[record].decode("utf-8"), newline="")))
        need(len(rows) == len(contents) and len({r[0] for r in rows}) == len(rows), "record-roster")
        for name, digest, length in rows:
            need(name in contents, "record-member")
            if name == record:
                need(digest == length == "", "record-self")
            else:
                b = contents[name]
                need(
                    length == str(len(b))
                    and digest
                    == "sha256=" + base64.urlsafe_b64encode(hashlib.sha256(b).digest()).rstrip(b"=").decode(),
                    "record-pin",
                )
        meta = contents["coverage-7.18.1.dist-info/METADATA"].decode()
        wheel = contents["coverage-7.18.1.dist-info/WHEEL"].decode()
        need(
            "Version: 7.18.1\n" in meta
            and not any(x.startswith("Requires-Dist:") for x in meta.splitlines())
            and "Tag: py3-none-any\n" in wheel
            and "Root-Is-Purelib: true\n" in wheel,
            "wheel-metadata",
        )
        need(
            sha(contents["a1_coverage.pth"]) == "ef2ed06d19867ec669c09a804060666a9cd5e383af0a9d11aa2de79b77d448e8",
            "pth-pin",
        )


def stock_observation(path: Path) -> tuple:
    before = path.lstat()
    need(
        stat.S_ISREG(before.st_mode)
        and before.st_uid == 0
        and not before.st_mode & 0o022
        and not os.access(path, os.W_OK)
        and 0 < before.st_size <= 64 * 1024 * 1024,
        "stock-shape",
    )

    def mark(st):
        return (st.st_dev, st.st_ino, st.st_mode, st.st_uid, st.st_nlink, st.st_size, st.st_mtime_ns, st.st_ctime_ns)

    expected = mark(before)
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    try:
        need(mark(os.fstat(fd)) == expected, "stock-mark")

        def digest():
            remaining = before.st_size
            h = hashlib.sha256()
            while remaining:
                part = os.read(fd, min(remaining, 65536))
                need(bool(part), "stock-short")
                h.update(part)
                remaining -= len(part)
            need(os.read(fd, 1) == b"" and mark(os.fstat(fd)) == expected, "stock-mark")
            return h.hexdigest()

        first = digest()
        os.lseek(fd, 0, os.SEEK_SET)
        need(digest() == first, "stock-repeat")
    finally:
        os.close(fd)
    need(mark(path.lstat()) == expected, "stock-name")
    return expected, first


def identity(s):
    return (s.st_dev, s.st_ino, s.st_mode, s.st_nlink, s.st_uid, s.st_gid, s.st_size, s.st_ctime_ns, s.st_mtime_ns)


def exclusive(path, raw):
    need(type(raw) is bytes and 0 <= len(raw) <= 16 * 1024 * 1024, "exclusive-extent")
    f = os.open(path, os.O_RDWR | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW | os.O_CLOEXEC, 0o400)
    try:
        old = identity(os.fstat(f))
        need(old == identity(path.lstat()) and old[6] == 0, "exclusive-owner")
        view = memoryview(raw)
        while view:
            n = os.write(f, view)
            need(n > 0, "exclusive-short")
            view = view[n:]
        os.fsync(f)
        m = identity(os.fstat(f))
        need(m == identity(path.lstat()) and m[:6] == old[:6] and m[6] == len(raw), "exclusive-mark")
        need(
            os.pread(f, len(raw) + 1, 0) == raw == os.pread(f, len(raw) + 1, 0) and os.pread(f, 1, len(raw)) == b"",
            "exclusive-repeat",
        )
    finally:
        os.close(f)
    need(identity(path.lstat()) == m, "exclusive-close")


def restricted_child():
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    resource.setrlimit(resource.RLIMIT_CPU, (120, 120))
    resource.setrlimit(resource.RLIMIT_FSIZE, (16 * 1024 * 1024, 16 * 1024 * 1024))
    resource.setrlimit(resource.RLIMIT_AS, (2 * 1024**3, 2 * 1024**3))


class ChildTerminalHold(Hold):
    def __init__(self, label, rc):
        need(
            type(label) is str
            and re.fullmatch(r"[a-z0-9-]+", label)
            and type(rc) is int
            and 0 < rc <= 255
            and rc != 79,
            "known-terminal-shape",
        )
        super().__init__("known-child-terminal-refusal")
        self.label = label
        self.rc = rc


QUALIFY_PHASE = "NOT_STARTED"


def child_environment(work):
    return {
        "PATH": "/usr/bin:/bin",
        "HOME": str(work),
        "GH_CONFIG_DIR": str(work / "gh-config"),
        "TMPDIR": str(work),
        "LANG": "C.UTF-8",
        "LC_ALL": "C.UTF-8",
        "GH_PROMPT_DISABLED": "1",
        "GH_NO_UPDATE_NOTIFIER": "1",
        "GH_TELEMETRY": "false",
        "DO_NOT_TRACK": "true",
        "GIT_CONFIG_NOSYSTEM": "1",
        "GIT_CONFIG_GLOBAL": "/dev/null",
        "GIT_OPTIONAL_LOCKS": "0",
        "GIT_NO_REPLACE_OBJECTS": "1",
        "GIT_NO_LAZY_FETCH": "1",
        "GIT_TERMINAL_PROMPT": "0",
    }


def validate_environment(env, work):
    need(
        type(env) is dict
        and env == child_environment(work)
        and env.get("GH_TELEMETRY") == "false"
        and env.get("DO_NOT_TRACK") == "true"
        and not any(
            k in env
            for k in (
                "GITHUB_TOKEN",
                "GH_TOKEN",
                "CODECOV_TOKEN",
                "HTTP_PROXY",
                "HTTPS_PROXY",
                "ALL_PROXY",
                "PYTHONPATH",
            )
        ),
        "child-environment",
    )


def environment_controls(work):
    env = child_environment(work)
    validate_environment(env, work)
    for edit in (
        lambda x: x.pop("GH_TELEMETRY"),
        lambda x: x.update(GH_TELEMETRY="true"),
        lambda x: x.pop("DO_NOT_TRACK"),
        lambda x: x.update(GH_TOKEN="invented-not-a-token"),
        lambda x: x.update(PATH="/invented"),
    ):
        bad = dict(env)
        edit(bad)
        try:
            validate_environment(bad, work)
        except Hold:
            continue
        raise Hold("environment-false-accept")
    return 6


def run_known(label, argv, work, timeout):
    need(
        type(label) is str
        and re.fullmatch(r"[a-z0-9-]+", label)
        and type(argv) is list
        and argv
        and type(timeout) is int
        and 1 <= timeout <= 180,
        "child-shape",
    )
    env = child_environment(work)
    validate_environment(env, work)
    fds = {}
    paths = {}
    marks = {}
    proc = None
    closed = False
    try:
        for name in ("stdout", "stderr"):
            p = work / (label + "-" + name)
            f = os.open(p, os.O_RDWR | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW | os.O_CLOEXEC, 0o600)
            fds[name] = f
            paths[name] = p
            m = identity(os.fstat(f))
            need(m == identity(p.lstat()) and m[6] == 0, "child-capture-owner")
            marks[name] = m
        proc = subprocess.Popen(
            argv,
            cwd=work,
            env=env,
            stdin=subprocess.DEVNULL,
            stdout=fds["stdout"],
            stderr=fds["stderr"],
            start_new_session=True,
            preexec_fn=restricted_child,
        )
        rc = proc.wait(timeout=timeout)
        need(type(rc) is int and 0 <= rc <= 255 and rc != 79, "child-terminal-unadmitted")
        try:
            os.killpg(proc.pid, 0)
        except ProcessLookupError:
            closed = True
        else:
            raise Hold("child-group-open")
        if rc != 0:
            raise ChildTerminalHold(label, rc)
        final = {}
        for name, f in fds.items():
            m = identity(os.fstat(f))
            need(
                m == identity(paths[name].lstat()) and m[:6] == marks[name][:6] and 0 <= m[6] <= 16 * 1024 * 1024,
                "child-capture-postmark",
            )
            final[name] = m
        result = {}
        for name, f in fds.items():
            m = final[name]
            need(identity(os.fstat(f)) == m == identity(paths[name].lstat()), "child-capture-prebody")
            raw = os.pread(f, m[6] + 1, 0)
            need(
                len(raw) == m[6]
                and os.pread(f, m[6] + 1, 0) == raw
                and os.pread(f, 1, m[6]) == b""
                and identity(os.fstat(f)) == m == identity(paths[name].lstat()),
                "child-capture-repeat",
            )
            result[name] = raw
        for name, f in reversed(list(fds.items())):
            del fds[name]
            os.close(f)
            need(identity(paths[name].lstat()) == final[name], "child-capture-close")
        return result["stdout"], result["stderr"]
    except BaseException:
        if proc is not None and not closed:
            # Only the positively live original direct Popen; never signal an unverified process group.
            try:
                if proc.poll() is None:
                    proc.kill()
                    proc.wait(timeout=5)
            except (OSError, subprocess.SubprocessError):
                pass
        raise
    finally:
        for f in reversed(list(fds.values())):
            os.close(f)


def qualify(work, *, private_ca_pin=None, private_profile_sha=None):
    global QUALIFY_PHASE
    private = private_ca_pin is not None
    context = None
    tls = None
    private_record = None
    tuf_record = None
    if private:
        QUALIFY_PHASE = "PRIVATE_GH_CA_RESOLVER"
        need(
            type(private_profile_sha) is str and re.fullmatch(r"[0-9a-f]{64}", private_profile_sha),
            "private-image-profile-sha",
        )
        controls = service_stub_controls()
        need(controls == STUB_CONTROL_COUNT, "private-stub-controls")
        need(private_tuf_controls() == 38, "private-tuf-controls")
        tls = RootTLS(work, private_ca_pin)
        context = tls.start(controls)
        QUALIFY_PHASE = "PRIVATE_GH_INERT"
        gh, stock, private_record = acquire_private_gh(work, context)
        tls.rejoin()
        QUALIFY_PHASE = "PRIVATE_GH_VERSION"
        version, err = invoke_private_gh(work, gh, tls, "gh-version", ["--version"], 15)
        need(
            not err
            and re.fullmatch(
                rb"gh version 2\.108\.0(?: \([0-9]{4}-[0-9]{2}-[0-9]{2}\))?\n"
                rb"https://github\.com/cli/cli/releases/tag/v2\.108\.0\n",
                version,
            )
            is not None,
            "private-gh-version",
        )
        QUALIFY_PHASE = "PRIVATE_GH_TUF"
        tuf_record = prepare_trusted_root(work, gh, tls)
    else:
        need(private_profile_sha is None, "stock-gh-profile-absent")
        QUALIFY_PHASE = "GH_STOCK"
        gh = Path("/usr/bin/gh")
        stock = stock_observation(gh)
        need(
            stock[0][5] == 41722016 and stock[1] == GH_BINARY_SHA,
            "qualified-gh-exact",
        )
        QUALIFY_PHASE = "GH_VERSION"
        version, err = run_known("gh-version", [str(gh), "--version"], work, 15)
        need(not err and version.splitlines()[0].startswith(b"gh version 2.108.0 "), "gh-version")
    wheel = work / NAME
    QUALIFY_PHASE = "WHEEL_FETCH"
    if private:
        tls.rejoin()
    raw = acquire(WHEEL_URL, wheel, 222806, WHEEL_SHA, context=context)
    if private:
        tls.rejoin()
    QUALIFY_PHASE = "PROVENANCE_FETCH"
    provenance = acquire(PROV_URL, work / "provenance.json", 9602, PROV_SHA, context=context)
    if private:
        tls.rejoin()
    QUALIFY_PHASE = "INERT_RECORD_BUNDLE"
    bundle = work / "bundle.json"
    exclusive(bundle, bundle_from_pep740(provenance))
    inert_wheel(raw)
    cmd = [
        str(gh),
        "attestation",
        "verify",
        str(wheel),
        "--bundle",
        str(bundle),
        "--repo",
        "coveragepy/coveragepy",
        "--predicate-type",
        PREDICATE,
        "--cert-identity",
        CERT,
        "--cert-oidc-issuer",
        ISSUER,
        "--signer-digest",
        SOURCE,
        "--source-ref",
        "refs/heads/main",
        "--source-digest",
        SOURCE,
        "--deny-self-hosted-runners",
        "--format",
        "json",
    ]
    QUALIFY_PHASE = "ATTESTATION_CHILD"
    if private:
        out, private_err = invoke_private_gh(
            work, gh, tls, "attestation", expected_private_args(work, "attestation"), 90
        )
        need(not private_err, "private-attestation-stderr")
    else:
        out, _ = run_known("attestation", cmd, work, 90)
    QUALIFY_PHASE = "ATTESTATION_RESULT"
    verified = strict_json(out)
    need(
        type(verified) is list and len(verified) == 1 and set(verified[0]) == {"attestation", "verificationResult"},
        "verified-schema",
    )
    v = verified[0]["verificationResult"]
    need(
        type(v["signature"]["certificate"]) is dict
        and type(v["verifiedTimestamps"]) is list
        and bool(v["verifiedTimestamps"])
        and v["statement"]["predicateType"] == PREDICATE
        and v["statement"]["subject"] == [{"name": NAME, "digest": {"sha256": WHEEL_SHA}}],
        "verified-subject",
    )
    cert = v["signature"]["certificate"]
    expected_cert = {
        "subjectAlternativeName": CERT,
        "issuer": ISSUER,
        "sourceRepositoryURI": "https://github.com/coveragepy/coveragepy",
        "sourceRepositoryDigest": SOURCE,
        "sourceRepositoryRef": "refs/heads/main",
        "sourceRepositoryIdentifier": "138421996",
        "sourceRepositoryOwnerIdentifier": "216156418",
        "buildSignerURI": CERT,
        "buildSignerDigest": SOURCE,
        "runnerEnvironment": "github-hosted",
        "buildConfigURI": CERT,
        "buildConfigDigest": SOURCE,
        "sourceRepositoryOwnerURI": "https://github.com/coveragepy",
        "buildTrigger": "repository_dispatch",
        "runInvocationURI": "https://github.com/coveragepy/coveragepy/actions/runs/52046553819/attempts/1",
        "sourceRepositoryVisibilityAtSigning": "public",
    }
    need(all(cert.get(key) == value for key, value in expected_cert.items()), "verified-certificate-identity")
    expected_time = datetime.fromtimestamp(1798339767, UTC)
    matched_tlog = False
    for stamp in v["verifiedTimestamps"]:
        need(
            type(stamp) is dict
            and type(stamp.get("type")) is str
            and type(stamp.get("uri")) is str
            and stamp["uri"].startswith("https://")
            and type(stamp.get("timestamp")) is str,
            "verified-time-shape",
        )
        moment = datetime.fromisoformat(stamp["timestamp"].replace("Z", "+00:00"))
        need(moment.tzinfo is not None, "verified-time-zone")
        if stamp["type"] == "Tlog" and moment.astimezone(UTC) == expected_time:
            matched_tlog = True
    need(matched_tlog, "verified-tlog-time")
    QUALIFY_PHASE = "STOCK_REJOIN"
    if private:
        need(private_gh_observation(work, gh) == stock, "private-gh-postjoin")
        tls.rejoin()
        tls.retire()
    else:
        need(stock_observation(gh) == stock, "gh-postjoin")
    exact_file(wheel, 222806, WHEEL_SHA)
    result = {
        "wheel_sha256": WHEEL_SHA,
        "bundle_sha256": BUNDLE_SHA,
        "provenance_sha256": PROV_SHA,
        "publisher_commit": SOURCE,
        "verified_attestation": True,
        "gh_sha256": GH_BINARY_SHA if private else stock[1],
    }
    if private:
        result.update(
            gh_origin="PRIVATE_PINNED_OFFICIAL_DEB",
            private_gh=private_record,
            private_runtime_verified=True,
            private_profile_sha256=private_profile_sha,
            private_ca_pin=list(private_ca_pin),
            private_service_stub=tls.service_receipt,
            trusted_root=tuf_record,
        )
    return wheel, result


GH_DEB_NAME = "gh_2.108.0_linux_amd64.deb"


GH_DEB_URL = "https://github.com/cli/cli/releases/download/v2.108.0/" + GH_DEB_NAME


GH_DEB_EXTENT = 15_327_042


GH_DEB_SHA = "76a64c047e63e296c7dc193ec56918dd852b6da8f1dbeeab5e60eb1faed01b7f"


GH_BINARY_SHA = "2b97bfda7384af0f6015b4dbe90e5179e85d875e0f074d83b29a38c62ac11bba"


GH_DATA_CAP = 96 * 1024 * 1024


GH_BINARY_CAP = 64 * 1024 * 1024


class GhReleaseRedirect(urllib.request.HTTPRedirectHandler):
    count = 0

    def redirect_request(self, req, fp, code, msg, headers, newurl):
        self.count += 1
        target = urllib.parse.urlsplit(newurl)
        need(
            self.count <= 3
            and target.scheme == "https"
            and target.hostname == "release-assets.githubusercontent.com"
            and target.port in (None, 443)
            and target.username is None
            and target.password is None,
            "gh-deb-redirect",
        )
        return super().redirect_request(req, fp, code, msg, headers, newurl)


def acquire_gh_deb(out: Path, context: ssl.SSLContext) -> bytes:
    need(
        type(context) is ssl.SSLContext and context.check_hostname and context.verify_mode == ssl.CERT_REQUIRED,
        "gh-deb-tls-context",
    )
    request = urllib.request.Request(
        GH_DEB_URL, headers={"Accept-Encoding": "identity", "User-Agent": "Flitz-coverage-qualification"}
    )
    deadline = time.monotonic() + 120
    opener = urllib.request.build_opener(
        urllib.request.ProxyHandler({}), GhReleaseRedirect(), urllib.request.HTTPSHandler(context=context)
    )
    with opener.open(request, timeout=15) as response:
        final = urllib.parse.urlsplit(response.geturl())
        need(
            response.status == 200
            and final.scheme == "https"
            and final.hostname in ("github.com", "release-assets.githubusercontent.com")
            and final.username is None
            and final.password is None
            and final.port in (None, 443)
            and response.headers.get("Content-Encoding", "identity") == "identity",
            "gh-deb-origin",
        )
        length = response.headers.get("Content-Length")
        need(length is None or length == str(GH_DEB_EXTENT), "gh-deb-length")
        parts = []
        remaining = GH_DEB_EXTENT
        while remaining:
            need(time.monotonic() < deadline, "gh-deb-deadline")
            part = response.read(min(remaining, 65536))
            need(bool(part), "gh-deb-short")
            parts.append(part)
            remaining -= len(part)
        need(time.monotonic() < deadline and response.read(1) == b"" and time.monotonic() < deadline, "gh-deb-eof")
    raw = b"".join(parts)
    need(len(raw) == GH_DEB_EXTENT and sha(raw) == GH_DEB_SHA, "gh-deb-pin")
    exclusive(out, raw)
    return exact_file(out, GH_DEB_EXTENT, GH_DEB_SHA)


def ar_members(raw: bytes) -> dict[str, bytes]:
    need(type(raw) is bytes and 8 < len(raw) <= 32 * 1024 * 1024 and raw[:8] == b"!<arch>\n", "gh-ar-magic")
    at = 8
    expected = ("debian-binary", "control.tar.gz", "data.tar.gz")
    result = {}
    for name in expected:
        need(at + 60 <= len(raw), "gh-ar-header")
        header = raw[at : at + 60]
        field = header[:16].rstrip(b" ")
        need(field in (name.encode("ascii"), name.encode("ascii") + b"/") and header[58:60] == b"`\n", "gh-ar-name")
        for field in (header[16:28], header[28:34], header[34:40]):
            need(re.fullmatch(rb"[0-9]+ *", field) is not None, "gh-ar-numeric")
        need(
            re.fullmatch(rb"[0-7]+ *", header[40:48]) is not None
            and re.fullmatch(rb"[0-9]+ *", header[48:58]) is not None,
            "gh-ar-extent",
        )
        size = int(header[48:58])
        at += 60
        need(0 < size <= len(raw) - at, "gh-ar-member-extent")
        body = raw[at : at + size]
        at += size
        if size % 2:
            need(raw[at : at + 1] == b"\n", "gh-ar-padding")
            at += 1
        result[name] = body
    need(
        at == len(raw)
        and result["debian-binary"] == b"2.0\n"
        and result["control.tar.gz"].startswith(b"\x1f\x8b")
        and result["data.tar.gz"].startswith(b"\x1f\x8b"),
        "gh-ar-roster",
    )
    return result


def bounded_gzip(raw: bytes, cap: int) -> bytes:
    need(type(cap) is int and 1 <= cap <= GH_DATA_CAP, "gh-gzip-cap")
    dec = zlib.decompressobj(31)
    result = dec.decompress(raw, cap + 1)
    need(len(result) <= cap and dec.eof and not dec.unused_data and not dec.unconsumed_tail, "gh-gzip-extent")
    return result


def deb_binary_member(raw: bytes) -> tuple[bytes, tuple]:
    members = ar_members(raw)
    # The control archive remains opaque. Neither dpkg nor a maintainer script is invoked.
    data = bounded_gzip(members["data.tar.gz"], GH_DATA_CAP)
    need(len(data) % 512 == 0 and len(data) >= 1024, "gh-tar-extent")
    rows = []
    names = set()
    extracted = None
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:") as archive:
        for member in archive:
            name = member.name
            root_directory = name in (".", "./") and member.isdir() and member.size == 0
            if root_directory:
                name = "."
            elif name.startswith("./"):
                name = name[2:]
            safe_path = (
                name.isascii()
                and len(name) <= 512
                and all(v not in ("", ".", "..") for v in name.split("/"))
                and "\\" not in name
                and (name == "usr" or name.startswith("usr/"))
            )
            need(
                (root_directory or safe_path)
                and name not in names
                and len(rows) < 4096
                and not member.pax_headers
                and member.offset % 512 == member.offset_data % 512 == 0
                and 0 <= member.size <= GH_BINARY_CAP
                and member.offset_data + member.size <= len(data)
                and (member.isdir() or member.isfile()),
                "gh-tar-role",
            )
            names.add(name)
            rows.append((name, member.isdir(), member.size, member.mode))
            if name == "usr/bin/gh":
                need(
                    extracted is None and member.isfile() and member.mode & 0o111 and not member.mode & 0o6000,
                    "gh-tar-binary",
                )
                stream = archive.extractfile(member)
                need(stream is not None, "gh-tar-member")
                with stream:
                    extracted = stream.read(member.size + 1)
                    need(len(extracted) == member.size and stream.read(1) == b"", "gh-tar-member-eof")
        end = archive.offset
        need(end % 512 == 0 and end + 1024 <= len(data) and not any(data[end:]), "gh-tar-zero-eof")
    need(extracted is not None, "gh-tar-binary-absent")
    return extracted, tuple(rows)


def static_elf(raw: bytes) -> tuple:
    need(64 <= len(raw) <= GH_BINARY_CAP and raw[:7] == b"\x7fELF\x02\x01\x01", "gh-elf-ident")
    fields = struct.unpack_from("<HHIQQQIHHHHHH", raw, 16)
    kind, machine, version, entry, phoff, _, flags, ehsize, phentsize, phnum, _, _, _ = fields
    need(
        kind in (2, 3)
        and machine == 62
        and version == 1
        and flags == 0
        and ehsize == 64
        and phentsize == 56
        and 1 <= phnum <= 128
        and 64 <= phoff <= len(raw) - phnum * phentsize,
        "gh-elf-header",
    )
    executable = False
    loads = 0
    for i in range(phnum):
        typ, flg, offset, vaddr, _, filesz, memsz, align = struct.unpack_from("<IIQQQQQQ", raw, phoff + i * phentsize)
        need(typ not in (2, 3) and offset <= len(raw) and filesz <= len(raw) - offset, "gh-elf-no-dynamic-loader")
        if typ == 1:
            need(
                filesz <= memsz and vaddr + memsz <= 1 << 64 and (align in (0, 1) or align & (align - 1) == 0),
                "gh-elf-load",
            )
            loads += 1
            executable |= bool(flg & 1 and vaddr <= entry < vaddr + filesz)
    need(loads >= 1 and executable, "gh-elf-entry")
    return kind, machine, phnum, loads


GH_BINARY_EXTENT = 41_722_016


PRIVATE_NAME = "gh-private-2.108.0"


def private_directory(work: Path, root: Path) -> tuple:
    need(
        isinstance(work, Path)
        and isinstance(root, Path)
        and work.is_absolute()
        and root == work / PRIVATE_NAME
        and root.resolve(strict=True) == root
        and work.resolve(strict=True) == work,
        "gh-private-directory-path",
    )
    marks = []
    for path in (work, root):
        st = path.lstat()
        need(
            stat.S_ISDIR(st.st_mode)
            and not stat.S_ISLNK(st.st_mode)
            and st.st_uid == os.geteuid()
            and stat.S_IMODE(st.st_mode) == 0o700,
            "gh-private-directory-owner",
        )
        marks.append(identity(st)[:6])
    return tuple(marks)


def private_candidate(binary: bytes) -> tuple:
    need(
        type(binary) is bytes and len(binary) == GH_BINARY_EXTENT and sha(binary) == GH_BINARY_SHA,
        "gh-private-exact-binary-identity",
    )
    geometry = static_elf(binary)
    need(geometry == (2, 62, 6, 3), "gh-private-exact-elf-geometry")
    return geometry


def private_gh_observation(work: Path, path: Path) -> tuple:
    need(path == work / PRIVATE_NAME / "gh", "gh-private-role")
    parents = private_directory(work, path.parent)
    mark = identity(path.lstat())
    need(
        path.resolve(strict=True) == path
        and stat.S_ISREG(mark[2])
        and mark[3] == 1
        and mark[4] == os.geteuid()
        and stat.S_IMODE(mark[2]) == 0o500
        and mark[6] == GH_BINARY_EXTENT,
        "gh-private-file-shape",
    )
    exact_file(path, GH_BINARY_EXTENT, GH_BINARY_SHA)
    need(
        identity(path.lstat()) == mark and private_directory(work, path.parent) == parents,
        "gh-private-file-closure",
    )
    return mark, parents, GH_BINARY_SHA


def exclusive_private_gh(work: Path, root: Path, binary: bytes) -> tuple:
    geometry = private_candidate(binary)
    parents = private_directory(work, root)
    path = root / "gh"
    fd = os.open(path, os.O_RDWR | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW | os.O_CLOEXEC, 0o400)
    try:
        start = identity(os.fstat(fd))
        need(
            start == identity(path.lstat())
            and stat.S_ISREG(start[2])
            and start[3] == 1
            and start[4] == os.geteuid()
            and start[6] == 0,
            "gh-private-create-owner",
        )
        view = memoryview(binary)
        while view:
            count = os.write(fd, view)
            need(count > 0, "gh-private-write")
            view = view[count:]
        os.fsync(fd)
        finish = identity(os.fstat(fd))
        need(
            finish == identity(path.lstat())
            and finish[:6] == start[:6]
            and finish[6] == GH_BINARY_EXTENT
            and private_directory(work, root) == parents,
            "gh-private-write-join",
        )
        for _ in range(2):
            h = hashlib.sha256()
            at = 0
            while at < GH_BINARY_EXTENT:
                block = os.pread(fd, min(65536, GH_BINARY_EXTENT - at), at)
                need(bool(block), "gh-private-write-short")
                h.update(block)
                at += len(block)
            need(
                h.hexdigest() == GH_BINARY_SHA
                and os.pread(fd, 1, GH_BINARY_EXTENT) == b""
                and identity(os.fstat(fd)) == finish == identity(path.lstat()),
                "gh-private-write-readback",
            )
        os.fchmod(fd, 0o500)
        ready = identity(os.fstat(fd))
        need(
            stat.S_IMODE(ready[2]) == 0o500
            and ready[:2] == finish[:2]
            and ready[3:7] == finish[3:7]
            and ready == identity(path.lstat()),
            "gh-private-ready",
        )
    finally:
        os.close(fd)
    observed = private_gh_observation(work, path)
    need(observed[0] == ready and observed[1] == parents, "gh-private-write-close")
    return geometry, observed


def acquire_private_gh(work: Path, context: ssl.SSLContext) -> tuple:
    need(
        isinstance(work, Path)
        and work.is_absolute()
        and work.name == "wheel"
        and work.parent.name.startswith("flitz-python-static-produce-")
        and work.resolve(strict=True) == work,
        "gh-private-work",
    )
    need(
        type(context) is ssl.SSLContext and context.check_hostname and context.verify_mode == ssl.CERT_REQUIRED,
        "gh-private-tls-context",
    )
    anchor = []
    for path in (work.parent, work):
        mark = identity(path.lstat())
        need(
            stat.S_ISDIR(mark[2])
            and not stat.S_ISLNK(mark[2])
            and mark[4] == os.geteuid()
            and stat.S_IMODE(mark[2]) == 0o700,
            "gh-private-owned-work",
        )
        anchor.append(mark[:3] + mark[4:6])
    root = work / PRIVATE_NAME
    root.mkdir(mode=0o700)
    need(
        [(m := identity(path.lstat()))[:3] + m[4:6] for path in (work.parent, work)] == anchor,
        "gh-private-work-create-closure",
    )
    parents = private_directory(work, root)
    package = root / (GH_DEB_NAME + ".inert")
    raw = acquire_gh_deb(package, context)
    need(private_directory(work, root) == parents, "gh-private-package-closure")
    binary, rows = deb_binary_member(raw)
    geometry, observed = exclusive_private_gh(work, root, binary)
    # No package extraction to arbitrary paths, no dpkg/installer/post-install or binary launch here.
    need(
        private_directory(work, root) == parents and private_gh_observation(work, root / "gh") == observed,
        "gh-private-final-closure",
    )
    return (
        root / "gh",
        observed,
        {
            "source": "PRIVATE_PINNED_OFFICIAL_DEB",
            "deb": [GH_DEB_EXTENT, GH_DEB_SHA],
            "binary": [GH_BINARY_EXTENT, GH_BINARY_SHA],
            "elf": list(geometry),
            "tar_roles": len(rows),
            "installed": False,
            "executed": False,
        },
    )


CA_PATH = Path("/etc/ssl/certs/ca-certificates.crt")


RESOLVER_ALIAS = Path("/etc/resolv.conf")


RESOLVER_TARGETS = (
    Path("/run/systemd/resolve/stub-resolv.conf"),
    Path("/run/systemd/resolve/resolv.conf"),
)


RESOLVER_FILES = (Path("/etc/hosts"), Path("/etc/nsswitch.conf"))


def resolver_target(link: str) -> Path:
    need(type(link) is str, "private-tls-resolver-link-type")
    for target in RESOLVER_TARGETS:
        if link in (str(target), "../" + str(target).lstrip("/")):
            return target
    raise Hold("private-tls-resolver-link")


def work_identity(mark: tuple) -> tuple:
    need(type(mark) is tuple and len(mark) == 9, "private-tls-work-mark")
    return mark[:3] + mark[4:6]


def check_work_birth(before, after, parent_before, parent_after, before_names, after_names):
    need(
        work_identity(before) == work_identity(after)
        and after[3] == before[3] + 1
        and parent_before == parent_after
        and before_names == set()
        and after_names == {"private-gh-tls"},
        "private-tls-work-birth-closure",
    )


ROOT_CAP = 128 * 1024


ROOT_MEDIA = {
    "application/vnd.dev.sigstore.trustedroot+json;version=0.1",
    "application/vnd.dev.sigstore.trustedroot.v0.1+json",
    "application/vnd.dev.sigstore.trustedroot.v0.2+json",
}


def trusted_root_inventory(raw):
    def need(ok):
        if not ok:
            raise Hold("private-trusted-root-shape")

    need(type(raw) is bytes and 0 < len(raw) <= ROOT_CAP and raw.endswith(b"\n"))
    need(b"\r" not in raw and b"\0" not in raw and raw.count(b"\n") == 2)
    lines = raw[:-1].split(b"\n")
    need(len(lines) == 2 and lines[0] != lines[1])

    def unique(items):
        result = {}
        for k, v in items:
            need(k not in result)
            result[k] = v
        return result

    def integer(token):
        need(len(token) <= 128)
        return int(token)

    def reject(_token):
        raise Hold("private-trusted-root-number")

    scopes = []
    arrays = ("tlogs", "certificateAuthorities", "ctlogs", "timestampAuthorities")
    for line in lines:
        need(0 < len(line) <= 65536)
        data = json.loads(
            line.decode("ascii"),
            object_pairs_hook=unique,
            parse_int=integer,
            parse_float=reject,
            parse_constant=reject,
        )
        need(type(data) is dict and set(data) <= {"mediaType", *arrays} and data.get("mediaType") in ROOT_MEDIA)
        counts = []
        for key in arrays:
            items = data.get(key, [])
            need(type(items) is list and len(items) <= 128 and all(type(item) is dict and item for item in items))
            counts.append(len(items))
        need(counts[1] > 0 and counts[0] + counts[3] > 0)
        scopes.append(counts)
    need(scopes[0][0] > 0)
    return scopes


STUB_RESOLVE_DIRECTORY = Path("/run/systemd/resolve")
STUB_RESOLVE_FILE = Path("/run/systemd/resolve/stub-resolv.conf")
STUB_RESOLVE_OWNER = (989, 989)
STUB_METADATA_ROLES = (
    "ca", "hosts", "nsswitch", "alias", "account-passwd", "account-group", "service-owner",
    "service-directory", "stub-file", "target-closure",
)
STUB_HELD_ROLES = (
    Path("/"), Path("/etc"), Path("/etc/ssl"), Path("/etc/ssl/certs"), CA_PATH,
    *RESOLVER_FILES, Path("/etc/passwd"), Path("/etc/group"), Path("/run"), Path("/run/systemd"),
    STUB_RESOLVE_DIRECTORY, STUB_RESOLVE_FILE,
)
STUB_CONTROL_COUNT = 26


def exact_service_account(passwd: bytes, group: bytes):
    # Local bounded account files only, never NSS or a generic service-owner rule.
    def rows(raw, width):
        need(type(raw) is bytes and 0 < len(raw) <= 65536, "stub-account-extent")
        need(raw.endswith(b"\n") and b"\r" not in raw and b"\0" not in raw, "stub-account-wire")
        fields = [line.split(b":") for line in raw[:-1].split(b"\n")]
        need(0 < len(fields) <= 2048 and all(len(r) == width and r[0] for r in fields), "stub-account-shape")
        return fields

    def number(field):
        need(re.fullmatch(rb"(?:0|[1-9][0-9]{0,9})", field) is not None, "stub-account-number")
        value = int(field)
        need(0 <= value < 2**32 - 1, "stub-account-range")
        return value

    users, groups = rows(passwd, 7), rows(group, 4)
    name = b"systemd-resolve"
    user = [r for r in users if r[0] == name]
    named_group = [r for r in groups if r[0] == name]
    need(len(user) == len(named_group) == 1, "stub-account-unique-name")
    uid, gid = number(user[0][2]), number(user[0][3])
    need(number(named_group[0][2]) == gid and (uid, gid) == STUB_RESOLVE_OWNER, "stub-account-owner")
    need(sum(number(r[2]) == uid for r in users) == 1, "stub-account-unique-uid")
    need(sum(number(r[2]) == gid for r in groups) == 1, "stub-account-unique-gid")
    return uid, gid


def exact_service_stub_shape(path, mark, directory, owner):
    # This is the entire non-root exception: exactly one known directory and one stub leaf.
    need(type(directory) is bool and type(owner) is tuple and len(owner) == 2
         and all(type(n) is int for n in owner) and owner == STUB_RESOLVE_OWNER, "stub-owner-authority")
    need(type(mark) is tuple and len(mark) == 9 and all(type(n) is int for n in mark), "stub-mark-shape")
    need((mark[4], mark[5]) == owner, "stub-owner-mark")
    if directory:
        need(path == STUB_RESOLVE_DIRECTORY and stat.S_ISDIR(mark[2])
             and stat.S_IMODE(mark[2]) == 0o755 and mark[3] == 2, "stub-directory-shape")
    else:
        need(path == STUB_RESOLVE_FILE and stat.S_ISREG(mark[2])
             and stat.S_IMODE(mark[2]) == 0o644 and mark[3] == 1
             and 0 < mark[6] <= 65536, "stub-file-shape")


def exact_service_stub_alias(mark, link):
    need(type(mark) is tuple and len(mark) == 9 and all(type(n) is int for n in mark),
         "stub-alias-mark")
    need(stat.S_ISLNK(mark[2]) and mark[3] == 1 and mark[4] == mark[5] == 0,
         "stub-alias-shape")
    need(type(link) is str and link in (str(STUB_RESOLVE_FILE), "../" + str(STUB_RESOLVE_FILE).lstrip("/")),
         "stub-alias-target")
    return STUB_RESOLVE_FILE


def service_stub_receipt(extent, controls, closed_roles):
    need(type(extent) is int and 0 < extent <= 65536 and type(controls) is int
         and controls == STUB_CONTROL_COUNT and type(closed_roles) is int
         and closed_roles == len(STUB_HELD_ROLES) == 13, "stub-receipt-shape")
    return {"uid": 989, "gid": 989, "directory_mode": 0o755, "directory_links": 2,
            "stub_mode": 0o644, "stub_links": 1, "stub_extent": extent,
            "alias_target": "STUB_ONLY", "account_roles": 2,
            "metadata_before_ca_resolver_body": True, "controls": controls,
            "held_roles": len(STUB_HELD_ROLES), "closed_roles": closed_roles}


def verify_service_stub_receipt(row):
    need(type(row) is dict and {"stub_extent", "controls", "closed_roles"} <= set(row), "stub-receipt-fields")
    expected = service_stub_receipt(row["stub_extent"], row["controls"], row["closed_roles"])
    need(set(row) == set(expected) and all(type(row[k]) is type(v) and row[k] == v
                                          for k, v in expected.items()), "stub-receipt-exact")


def service_stub_controls():
    # Entirely invented metadata and account text; no OS path, body, crypto, network or child contact.
    passwd = b"root:x:0:0:root:/root:/bin/false\nsystemd-resolve:x:989:989::/:/bin/false\n"
    group = b"root:x:0:\nsystemd-resolve:x:989:\n"
    d = (1, 2, stat.S_IFDIR | 0o755, 2, 989, 989, 4096, 3, 4)
    f = (1, 3, stat.S_IFREG | 0o644, 1, 989, 989, 31, 5, 6)
    a = (1, 4, stat.S_IFLNK | 0o777, 1, 0, 0, 39, 7, 8)
    owner = exact_service_account(passwd, group)
    need(owner == STUB_RESOLVE_OWNER, "stub-control-owner")
    exact_service_stub_shape(STUB_RESOLVE_DIRECTORY, d, True, owner)
    exact_service_stub_shape(STUB_RESOLVE_FILE, f, False, owner)
    need(exact_service_stub_alias(a, str(STUB_RESOLVE_FILE)) == STUB_RESOLVE_FILE, "stub-control-absolute")
    need(exact_service_stub_alias(a, "../run/systemd/resolve/stub-resolv.conf") == STUB_RESOLVE_FILE,
         "stub-control-relative")
    row = service_stub_receipt(f[6], STUB_CONTROL_COUNT, len(STUB_HELD_ROLES))
    verify_service_stub_receipt(row)
    count = 6

    def changed(mark, index, value):
        return mark[:index] + (value,) + mark[index + 1:]

    for bad in (
        lambda: exact_service_account(passwd + passwd.splitlines(keepends=True)[1], group),
        lambda: exact_service_account(passwd + b"other:x:989:989::/:/bin/false\n", group),
        lambda: exact_service_account(passwd, group + b"other:x:989:\n"),
        lambda: exact_service_account(passwd.replace(b":989:989:", b":988:989:"), group),
        lambda: exact_service_account(passwd, group.replace(b":989:", b":0989:")),
        lambda: exact_service_account(passwd[:-1], group),
        lambda: exact_service_stub_shape(Path("/run/systemd"), d, True, owner),
        lambda: exact_service_stub_shape(STUB_RESOLVE_DIRECTORY, changed(d, 3, 3), True, owner),
        lambda: exact_service_stub_shape(STUB_RESOLVE_DIRECTORY, changed(d, 2, stat.S_IFDIR | 0o775), True, owner),
        lambda: exact_service_stub_shape(STUB_RESOLVE_DIRECTORY, changed(d, 4, 0), True, owner),
        lambda: exact_service_stub_shape(STUB_RESOLVE_FILE, changed(f, 2, stat.S_IFLNK | 0o777), False, owner),
        lambda: exact_service_stub_shape(STUB_RESOLVE_FILE, changed(f, 3, 2), False, owner),
        lambda: exact_service_stub_shape(STUB_RESOLVE_FILE, changed(f, 5, 0), False, owner),
        lambda: exact_service_stub_shape(STUB_RESOLVE_FILE, changed(f, 6, 65537), False, owner),
        lambda: exact_service_stub_shape(RESOLVER_TARGETS[1], f, False, owner),
        lambda: exact_service_stub_alias(a, "../run/systemd/resolve/resolv.conf"),
        lambda: exact_service_stub_alias(changed(a, 4, 989), str(STUB_RESOLVE_FILE)),
        lambda: verify_service_stub_receipt(dict(row, metadata_before_ca_resolver_body=1)),
        lambda: verify_service_stub_receipt(dict(row, unexpected=True)),
        lambda: verify_service_stub_receipt(dict(row, closed_roles=12)),
    ):
        try:
            bad()
        except Hold:
            count += 1
        else:
            raise Hold("stub-control-false-accept")
    need(count == STUB_CONTROL_COUNT, "stub-control-count")
    return count


class PrivateStubMetadataHold(Hold):
    # This type is raised only after known pre-body metadata refusal and exact owned FD retirement.
    def __init__(self, role, closed_roles):
        need(type(role) is str and role in STUB_METADATA_ROLES and type(closed_roles) is int
             and 0 <= closed_roles <= len(STUB_HELD_ROLES), "stub-hold-role")
        super().__init__("known-service-stub-metadata-refusal")
        self.role = role
        self.closed_roles = closed_roles


class RootTLS:
    def __init__(self, work: Path, ca_expected: tuple):
        # Expected CA pin must come from an independently accepted exact same-image profile,
        # not arbitrary caller metadata. The future outer owner binds that authority.
        need(
            type(ca_expected) is tuple
            and len(ca_expected) == 2
            and type(ca_expected[0]) is int
            and 0 < ca_expected[0] <= 2 * 1024**2
            and type(ca_expected[1]) is str
            and re.fullmatch(r"[0-9a-f]{64}", ca_expected[1]) is not None,
            "private-tls-authority-shape",
        )
        need(
            isinstance(work, Path)
            and work.is_absolute()
            and work.name == "wheel"
            and work.parent.name.startswith("flitz-python-static-produce-")
            and work.resolve(strict=True) == work,
            "private-tls-work",
        )
        self.work = work
        self.expected = ca_expected
        self.held = {}
        self.alias = None
        self.stage = None
        self.ca_mark = None
        self.empty_mark = None
        self.stage_mark = None
        self.work_mark = None
        self.parent_mark = None
        self.phase = "NEW"
        self.trust_pin = None
        self.trust_mark = None
        self.metadata_role = "ca"
        self.metadata_unknown = False
        self.service_owner = None
        self.service_receipt = None
        self.service_extent = None
        self.service_controls = None
        self.retirement_started = False
        self.retired_roles = 0
        self.tuf_scratch = None

    def _metadata_need(self, ok, label):
        if not ok:
            self.metadata_unknown = True
        need(ok, label)

    def _metadata_rejoin(self):
        # Insertion order is root-first: every parent is admitted before its named child.
        # A prior named mark and held descriptor are checked before canonical resolution.
        try:
            for path, (fd, mark, _) in self.held.items():
                self._metadata_need(identity(path.lstat()) == mark == identity(os.fstat(fd)),
                                    "private-tls-prior-mark")
                self._metadata_need(path.resolve(strict=True) == path, "private-tls-prior-canonical")
                self._metadata_need(identity(path.lstat()) == mark == identity(os.fstat(fd)),
                                    "private-tls-prior-postmark")
            if self.alias is not None:
                mark, link, target = self.alias
                self._metadata_need(target in self.held and target == STUB_RESOLVE_FILE,
                                    "private-tls-alias-held-target")
                self._metadata_need(identity(RESOLVER_ALIAS.lstat()) == mark
                                    and os.readlink(RESOLVER_ALIAS) == link, "private-tls-alias-prior")
                self._metadata_need(RESOLVER_ALIAS.resolve(strict=True) == target, "private-tls-alias-canonical")
                fd, target_mark, _ = self.held[target]
                self._metadata_need(identity(RESOLVER_ALIAS.lstat()) == mark
                                    and os.readlink(RESOLVER_ALIAS) == link
                                    and identity(target.lstat()) == target_mark == identity(os.fstat(fd)),
                                    "private-tls-alias-postmark")
        except BaseException:
            self.metadata_unknown = True
            raise

    def _node(self, path: Path, directory: bool, cap: int = 0):
        self._metadata_rejoin()
        need(isinstance(path, Path) and path.is_absolute(), "private-tls-root-name")
        if path in self.held:
            fd, first, _ = self.held[path]
            return fd, first
        try:
            mark = identity(path.lstat())
        except FileNotFoundError:
            raise Hold("private-tls-named-role-missing") from None
        if path in (STUB_RESOLVE_DIRECTORY, STUB_RESOLVE_FILE):
            exact_service_stub_shape(path, mark, directory, self.service_owner)
        else:
            need(mark[4] == mark[5] == 0 and not mark[2] & 0o7022, "private-tls-root-owner")
            if directory:
                need(stat.S_ISDIR(mark[2]), "private-tls-root-directory")
            else:
                need(stat.S_ISREG(mark[2]) and mark[3] == 1 and 0 < mark[6] <= cap, "private-tls-root-file")
        need(os.access in os.supports_follow_symlinks and os.access in os.supports_effective_ids,
             "private-tls-nonwrite-supported")
        need(not os.access(path, os.W_OK, effective_ids=True, follow_symlinks=False), "private-tls-nonwrite")
        self._metadata_need(identity(path.lstat()) == mark, "private-tls-preopen-mark")
        flags = os.O_DIRECTORY if directory else os.O_NONBLOCK
        try:
            fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_CLOEXEC | flags)
        except BaseException:
            self.metadata_unknown = True
            raise
        self.held[path] = (fd, mark, None)
        self._metadata_rejoin()
        return fd, mark

    def _parents(self, path: Path):
        for parent in reversed(path.parents):
            self._node(parent, True)

    def _body(self, fd: int, mark: tuple) -> bytes:
        need(identity(os.fstat(fd)) == mark, "private-tls-body-start")
        raw = os.pread(fd, mark[6] + 1, 0)
        need(
            len(raw) == mark[6]
            and os.pread(fd, mark[6] + 1, 0) == raw
            and os.pread(fd, 1, mark[6]) == b""
            and identity(os.fstat(fd)) == mark,
            "private-tls-body-repeat",
        )
        return raw

    def _read_held(self, path: Path, expected: tuple | None = None) -> bytes:
        self._metadata_rejoin()
        need(path in self.held, "private-tls-held-required")
        fd, mark, prior_digest = self.held[path]
        need(prior_digest is None, "private-tls-first-read")
        if expected is not None:
            need(mark[6] == expected[0], "private-tls-expected-extent")
        try:
            raw = self._body(fd, mark)
        except BaseException:
            self.metadata_unknown = True
            raise
        digest = sha(raw)
        need(expected is None or (mark[6], digest) == expected, "private-tls-expected-pin")
        self._metadata_rejoin()
        self.held[path] = (fd, mark, digest)
        return raw

    def _file(self, path: Path, cap: int, expected: tuple | None = None) -> bytes:
        # The only pre-complete-metadata body contact is the two fixed root-owned account files.
        need(path in (Path("/etc/passwd"), Path("/etc/group")) and cap == 65536 and expected is None,
             "private-tls-account-role")
        self._parents(path)
        self._node(path, False, cap)
        return self._read_held(path, expected)

    def _resolver(self):
        # Admit all resolver metadata, including the exact service-owned stub, before any resolver body.
        for role, path in zip(("hosts", "nsswitch"), RESOLVER_FILES, strict=True):
            self.metadata_role = role
            self._parents(path)
            self._node(path, False, 65536)
        self.metadata_role = "alias"
        self._parents(RESOLVER_ALIAS)
        self._metadata_rejoin()
        try:
            mark = identity(RESOLVER_ALIAS.lstat())
        except FileNotFoundError:
            raise Hold("private-tls-alias-missing") from None
        need(stat.S_ISLNK(mark[2]) and mark[4] == mark[5] == 0 and mark[3] == 1, "private-tls-alias-shape")
        link = os.readlink(RESOLVER_ALIAS)
        target = exact_service_stub_alias(mark, link)
        self._metadata_need(identity(RESOLVER_ALIAS.lstat()) == mark
                            and os.readlink(RESOLVER_ALIAS) == link, "private-tls-alias-preaccount")
        account_raw = []
        for role, path in (("account-passwd", Path("/etc/passwd")), ("account-group", Path("/etc/group"))):
            self.metadata_role = role
            account_raw.append(self._file(path, 65536))
        self.metadata_role = "service-owner"
        try:
            self.service_owner = exact_service_account(*account_raw)
        finally:
            account_raw.clear()
        self.metadata_role = "service-directory"
        self._metadata_rejoin()
        self._metadata_need(identity(RESOLVER_ALIAS.lstat()) == mark
                            and os.readlink(RESOLVER_ALIAS) == link, "private-tls-alias-predir")
        self._parents(STUB_RESOLVE_DIRECTORY)
        self._node(STUB_RESOLVE_DIRECTORY, True)
        self.metadata_role = "stub-file"
        self._metadata_rejoin()
        self._metadata_need(identity(RESOLVER_ALIAS.lstat()) == mark
                            and os.readlink(RESOLVER_ALIAS) == link, "private-tls-alias-prefile")
        self._parents(target)
        self._node(target, False, 65536)
        self.metadata_role = "target-closure"
        self._metadata_rejoin()
        self._metadata_need(identity(RESOLVER_ALIAS.lstat()) == mark
                            and os.readlink(RESOLVER_ALIAS) == link, "private-tls-alias-pretarget")
        self.alias = (mark, link, target)
        self._metadata_rejoin()

    def _retire_original(self, known):
        # A failed original mark/close/post-close join is sticky: no retry, no remaining FD contact.
        try:
            self._metadata_need(known and not self.metadata_unknown and not self.retirement_started,
                                "private-tls-retire-not-admitted")
            self.retirement_started = True
            self._metadata_rejoin()
            count = 0
            while self.held:
                self._metadata_rejoin()
                path = next(reversed(self.held))
                fd, mark, _ = self.held[path]
                self._metadata_need(identity(path.lstat()) == mark == identity(os.fstat(fd)),
                                    "private-tls-retire-original-role")
                closing_alias = self.alias if self.alias is not None and self.alias[2] == path else None
                if closing_alias is not None:
                    alias_mark, link, target = closing_alias
                    self._metadata_need(target == path == STUB_RESOLVE_FILE
                                        and identity(RESOLVER_ALIAS.lstat()) == alias_mark
                                        and os.readlink(RESOLVER_ALIAS) == link
                                        and identity(path.lstat()) == mark == identity(os.fstat(fd)),
                                        "private-tls-retire-alias-before")
                self.held.pop(path)
                if closing_alias is not None:
                    self.alias = None
                os.close(fd)
                # The remaining original ancestors are still held; do not resolve a retired target.
                self._metadata_rejoin()
                self._metadata_need(identity(path.lstat()) == mark, "private-tls-retire-original-name-after")
                if closing_alias is not None:
                    alias_mark, link, target = closing_alias
                    self._metadata_need(target == path
                                        and identity(RESOLVER_ALIAS.lstat()) == alias_mark
                                        and os.readlink(RESOLVER_ALIAS) == link
                                        and identity(path.lstat()) == mark, "private-tls-retire-alias-after")
                count += 1
                self.retired_roles += 1
            self._metadata_need(self.alias is None and self.retired_roles == count,
                                "private-tls-retire-complete")
            return count
        except BaseException:
            self.metadata_unknown = True
            raise

    def _retire_metadata_refusal(self, known):
        return self._retire_original(known)

    def _rejoin(self):
        self._metadata_rejoin()
        for path, (fd, mark, digest) in self.held.items():
            if digest is not None:
                self._metadata_rejoin()
                need(sha(self._body(fd, mark)) == digest, "private-tls-root-repeat")
                self._metadata_rejoin()
        if self.stage is not None:
            need(
                work_identity(identity(self.work.lstat())) == self.work_mark
                and identity(self.work.parent.lstat()) == self.parent_mark
                and identity(self.stage.lstat())[:6] == self.stage_mark
                and identity((self.stage / "ca.pem").lstat()) == self.ca_mark
                and identity((self.stage / "empty-certs").lstat()) == self.empty_mark
                and not any((self.stage / "empty-certs").iterdir()),
                "private-tls-stage-rejoin",
            )
            exact_file(self.stage / "ca.pem", *self.expected)
        if self.tuf_scratch is not None:
            need(type(self.tuf_scratch) is PrivateTufScratch, "private-tuf-scratch-type")
            if self.tuf_scratch.state != "RETIRED":
                self.tuf_scratch.rejoin()
        if self.trust_pin is not None:
            path = self.work / "trusted_root.jsonl"
            need(identity(path.lstat()) == self.trust_mark, "private-tuf-rejoin-mark")
            exact_file(path, *self.trust_pin)

    def rejoin(self):
        need(self.phase == "READY", "private-tls-rejoin-state")
        self._rejoin()

    def start(self, controls: int) -> ssl.SSLContext:
        need(self.phase == "NEW" and not self.held and self.stage is None, "private-tls-single-use")
        self.phase = "UNKNOWN"
        work_mark = identity(self.work.lstat())
        parent_mark = identity(self.work.parent.lstat())
        for mark in (work_mark, parent_mark):
            need(
                stat.S_ISDIR(mark[2])
                and not stat.S_ISLNK(mark[2])
                and mark[4] == os.geteuid()
                and stat.S_IMODE(mark[2]) == 0o700,
                "private-tls-work-owner",
            )
        work_names = {p.name for p in self.work.iterdir()}
        need(not work_names, "private-tls-work-empty")
        # No CA/resolver body is read until all exact live metadata is admitted.
        try:
            self.metadata_role = "ca"
            self._parents(CA_PATH)
            _, ca_mark = self._node(CA_PATH, False, 2 * 1024**2)
            need(ca_mark[6] == self.expected[0], "private-tls-expected-extent")
            self._resolver()
            self._metadata_rejoin()
            need(self.service_owner == STUB_RESOLVE_OWNER and self.alias is not None
                 and tuple(self.held) == STUB_HELD_ROLES and len(STUB_HELD_ROLES) == 13
                 and controls == STUB_CONTROL_COUNT, "private-tls-complete-stub-metadata")
            self.service_extent = self.held[STUB_RESOLVE_FILE][1][6]
            self.service_controls = controls
        except Hold:
            role = self.metadata_role
            closed = self._retire_metadata_refusal(not self.metadata_unknown)
            raise PrivateStubMetadataHold(role, closed) from None
        except BaseException:
            self._retire_metadata_refusal(False)
            raise
        print("FLITZ_PRIVATE_STUB_METADATA PASS account_roles=2 uid=989 gid=989 dir_mode=0755 dir_links=2 "
              "stub_mode=0644 stub_links=1 stub_bytes=" + str(self.service_extent)
              + " held_roles=13 ca_resolver_body=NO network=NO", flush=True)
        ca = self._read_held(CA_PATH, self.expected)
        for path in (*RESOLVER_FILES, STUB_RESOLVE_FILE):
            self._read_held(path)
        self._rejoin()
        need(
            identity(self.work.lstat()) == work_mark
            and identity(self.work.parent.lstat()) == parent_mark
            and {p.name for p in self.work.iterdir()} == work_names,
            "private-tls-work-prebirth",
        )
        stage = self.work / "private-gh-tls"
        stage.mkdir(mode=0o700)
        check_work_birth(
            work_mark,
            identity(self.work.lstat()),
            parent_mark,
            identity(self.work.parent.lstat()),
            work_names,
            {p.name for p in self.work.iterdir()},
        )
        self.work_mark = work_identity(work_mark)
        self.parent_mark = parent_mark
        st = identity(stage.lstat())
        need(
            stat.S_ISDIR(st[2]) and st[4] == os.geteuid() and stat.S_IMODE(st[2]) == 0o700,
            "private-tls-stage-owner",
        )
        exclusive(stage / "ca.pem", ca)
        (stage / "empty-certs").mkdir(mode=0o500)
        self.stage = stage
        self.stage_mark = identity(stage.lstat())[:6]
        self.ca_mark = identity((stage / "ca.pem").lstat())
        self.empty_mark = identity((stage / "empty-certs").lstat())
        need(
            stat.S_ISREG(self.ca_mark[2])
            and self.ca_mark[3] == 1
            and self.ca_mark[4] == os.geteuid()
            and stat.S_IMODE(self.ca_mark[2]) == 0o400
            and stat.S_ISDIR(self.empty_mark[2])
            and self.empty_mark[4] == os.geteuid()
            and stat.S_IMODE(self.empty_mark[2]) == 0o500,
            "private-tls-stage-shape",
        )
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
        context.load_verify_locations(cadata=ca.decode("ascii", "strict"))
        need(
            context.check_hostname
            and context.verify_mode == ssl.CERT_REQUIRED
            and context.cert_store_stats()["x509"] > 0,
            "private-tls-context",
        )
        self._rejoin()
        self.phase = "READY"
        return context

    def environment(self):
        need(self.phase == "READY" and self.stage is not None, "private-tls-env-state")
        self.rejoin()
        return child_environment(self.work) | {
            "GH_HOST": "github.com",
            "GH_NO_EXTENSION_UPDATE_NOTIFIER": "1",
            "TERM": "dumb",
            "NO_COLOR": "1",
            "SSL_CERT_FILE": str(self.stage / "ca.pem"),
            "SSL_CERT_DIR": str(self.stage / "empty-certs"),
            "GODEBUG": "netdns=go",
        }

    def retire(self):
        # Original bodies are rejoined before metadata-only retirement; no child or body after it.
        need(self.phase == "READY", "private-tls-retire-state")
        self.phase = "UNKNOWN"
        self._rejoin()
        need(tuple(self.held) == STUB_HELD_ROLES and self.service_extent is not None
             and self.service_controls == STUB_CONTROL_COUNT, "private-tls-retire-expected-roster")
        if self.tuf_scratch is not None:
            self.tuf_scratch.retire()
            need(self.tuf_scratch.state == "RETIRED", "private-tuf-retired")
        closed = self._retire_original(True)
        self.service_receipt = service_stub_receipt(self.service_extent, self.service_controls, closed)
        self.phase = "RETIRED"


TUF_MIRRORS = ("tuf-repo-cdn.sigstore.dev", "tuf-repo.github.com")
TUF_METADATA = frozenset(("root.json", "timestamp.json", "snapshot.json", "targets.json"))
TUF_MAX_LEAF = 16 * 1024 * 1024
TUF_MAX_TOTAL = 64 * 1024 * 1024
TUF_ROLE_CAP = 24
TUF_CHAIN_CAP = 32
TUF_DIR_FLAGS = os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW | os.O_NONBLOCK | os.O_CLOEXEC


def tuf_cache_roles():
    # Fixed gh2.108.0 / go-gh2.17.1 / sigstore-go1.4.2 / go-tuf2.6.0
    # source-derived cache geometry. No cache payload is trusted or read here.
    dirs = {(), ("gh",), ("gh", ".sigstore"), ("gh", ".sigstore", "root")}
    files, optional = set(), set()
    for mirror in TUF_MIRRORS:
        base = ("gh", ".sigstore", "root", mirror)
        dirs.update((base, base + ("targets",)))
        files.update(base + (name,) for name in TUF_METADATA)
        files.add(base + ("targets", "trusted_root.json"))
        optional.add(base[:-1] + (mirror + ".json",))
    return frozenset(dirs), frozenset(files), frozenset(optional)


def tuf_leaf_mode(role):
    _, files, optional = tuf_cache_roles()
    need(type(role) is tuple and role in files | optional, "private-tuf-leaf-role")
    # go-tuf persists metadata with explicit chmod(0644); target/timestamp
    # creation modes are filtered by the fixed child-only umask 077.
    return 0o644 if len(role) == 5 and role[-1] in TUF_METADATA else 0o600


def tuf_known_rc(rc):
    return type(rc) is int and 0 <= rc <= 255 and rc != 79


def tuf_cache_geometry(rows, rc, uid, gid):
    dirs, files, optional = tuf_cache_roles()
    need(tuf_known_rc(rc) and type(rows) is dict and 1 <= len(rows) <= TUF_ROLE_CAP
         and set(rows) <= dirs | files | optional and () in rows, "private-tuf-geometry")
    if rc == 0:
        need(dirs | files <= set(rows), "private-tuf-success-roster")
    seen, extent = set(), 0
    for role, mark in rows.items():
        need(type(role) is tuple and type(mark) is tuple and len(mark) == 9
             and all(type(n) is int for n in mark) and mark[0] >= 0 and mark[1] > 0
             and mark[4:6] == (uid, gid) and mark[:2] not in seen
             and (not role or role[:-1] in rows), "private-tuf-role-mark")
        seen.add(mark[:2])
        if role in dirs:
            child_dirs = sum(p != role and p[:-1] == role and p in dirs for p in rows)
            need(stat.S_ISDIR(mark[2]) and stat.S_IMODE(mark[2]) == 0o700
                 and mark[3] == 2 + child_dirs, "private-tuf-directory-mark")
        else:
            need(stat.S_ISREG(mark[2]) and stat.S_IMODE(mark[2]) == tuf_leaf_mode(role)
                 and mark[3] == 1 and 0 < mark[6] <= TUF_MAX_LEAF
                 and mark[6] <= TUF_MAX_TOTAL - extent, "private-tuf-file-mark")
            extent += mark[6]
    return len(rows), extent


class PrivateTufOutputHold(Hold):
    # Only reached after known rc0, closed direct group/captures, binary,
    # scratch and TLS original-role retirement; no output body disclosure.
    def __init__(self, reason):
        need(type(reason) is str and reason in ("STDERR", "GRAMMAR"), "private-tuf-output-hold")
        super().__init__("known-private-tuf-output-refusal")
        self.reason = reason


def private_tuf_phase(label, part):
    global QUALIFY_PHASE
    need(label in ("gh-version", "trusted-root", "attestation")
         and part in ("BIRTH", "ENV", "CAPTURE_BIRTH", "PRELAUNCH", "POPEN", "WAIT",
                      "GROUP", "GROUP_CLOSED", "SCRATCH_FINAL", "CAPTURE_FINAL", "INVOKE_POST",
                      "OUTPUT", "OUTPUT_RETIRE", "OUTPUT_PUBLISH"), "private-tuf-phase-roster")
    if label == "trusted-root":
        QUALIFY_PHASE = "PRIVATE_GH_TUF_" + part


class PrivateTufScratch:
    """Single exact private TUF child; metadata-only cache custody.

    Work/outer and every lexical ancestor are held root-first. Shared ancestor
    identities are stable, outer full, work stable across this owner's known
    writes. Exact original named+held cache and tmp marks before/after each
    role; no cache-body opening, no hostile atomic or descendant-global proof.
    Any ambiguous mark or close is terminal; no generic cleanup/retry.
    """
    def __init__(self, tls):
        need(type(tls) is RootTLS and tls.phase == "READY" and tls.tuf_scratch is None,
             "private-tuf-single-use")
        self.work = tls.work
        self.outer_mark = tls.parent_mark
        self.work_mark = tls.work_mark
        self.chain = []
        self.roots = {}
        self.final = None
        self.rc = None
        self.state = "UNKNOWN"
        need(self.work.is_absolute() and self.work.parts[0] == "/"
             and 2 <= len(self.work.parts) <= TUF_CHAIN_CAP and len(os.fsencode(self.work)) <= 4096
             and all(name not in ("", ".", "..") and "/" not in name and "\0" not in name
                     and 1 <= len(os.fsencode(name)) <= 255
                     for name in self.work.parts[1:]), "private-tuf-chain-shape")
        self._admit_chain(None)
        for name in self.work.parts[1:]:
            self._admit_chain(name)
        self._join_chain()
        need(len(self.chain) == len(self.work.parts) and self.chain[-2][2] == self.outer_mark
             and work_identity(self.chain[-1][2]) == self.work_mark, "private-tuf-chain-count")
        for name in ("gh-cache", "gh-tmp"):
            self._birth(name)
        self.state = "FRESH"
        self.rejoin()

    def _chain_named(self, name, parents):
        return identity(os.lstat("/")) if name is None else identity(
            os.stat(name, dir_fd=parents[-1][1], follow_symlinks=False))

    def _chain_held(self, fd):
        return identity(os.fstat(fd))

    def _chain_expected(self, index, mark, original):
        need(stat.S_ISDIR(mark[2]) and work_identity(mark) == work_identity(original),
             "private-tuf-chain-original")
        if index == len(self.work.parts) - 2:
            need(mark == self.outer_mark and stat.S_IMODE(mark[2]) == 0o700
                 and mark[4:6] == (os.geteuid(), os.getegid()), "private-tuf-outer-original")
        if index == len(self.work.parts) - 1:
            need(work_identity(mark) == self.work_mark and stat.S_IMODE(mark[2]) == 0o700
                 and mark[4:6] == (os.geteuid(), os.getegid()), "private-tuf-work-original")

    def _join_chain(self):
        for i, (name, fd, original) in enumerate(self.chain):
            # Previous shallower names/FDs have already been checked.
            named = self._chain_named(name, self.chain[:i])
            held = self._chain_held(fd)
            need(named == held, "private-tuf-chain-name-held")
            self._chain_expected(i, held, original)

    def _admit_chain(self, name):
        self._join_chain()
        named = self._chain_named(name, self.chain)
        need(stat.S_ISDIR(named[2]), "private-tuf-chain-directory")
        index = len(self.chain)
        self._chain_expected(index, named, named)
        need(named[:2] not in {m[:2] for _, _, m in self.chain}, "private-tuf-chain-distinct")
        self._join_chain()
        fd = os.open("/", TUF_DIR_FLAGS) if name is None else os.open(
            name, TUF_DIR_FLAGS, dir_fd=self.chain[-1][1])
        need(fd not in {f for _, f, _ in self.chain} and self._chain_held(fd) == named,
             "private-tuf-chain-held")
        self.chain.append((name, fd, named))
        self._join_chain()

    def _work_fd(self):
        need(len(self.chain) == len(self.work.parts), "private-tuf-work-held")
        self._join_chain()
        return self.chain[-1][1]

    def _anchor(self, name, changed=False):
        need(name in self.roots and type(changed) is bool, "private-tuf-anchor-role")
        workfd = self._work_fd()
        fd, original = self.roots[name]
        named = identity(os.stat(name, dir_fd=workfd, follow_symlinks=False))
        need(named == identity(os.fstat(fd)) and work_identity(named) == work_identity(original)
             and named[4:6] == (os.geteuid(), os.getegid()) and stat.S_ISDIR(named[2])
             and stat.S_IMODE(named[2]) == 0o700 and (changed or named == original),
             "private-tuf-anchor-original")
        self._join_chain()
        return named

    def _empty(self, name, mark):
        need(self._anchor(name, True) == mark and mark[3] == 2, "private-tuf-empty-mark")
        fd, _ = self.roots[name]
        with os.scandir(fd) as entries:
            need(next(entries, None) is None, "private-tuf-nonempty")
        need(self._anchor(name, True) == mark, "private-tuf-empty-post")

    def _birth(self, name):
        need(name in ("gh-cache", "gh-tmp") and name not in self.roots, "private-tuf-birth-role")
        workfd = self._work_fd()
        before = identity(os.fstat(workfd))
        try:
            os.stat(name, dir_fd=workfd, follow_symlinks=False)
        except FileNotFoundError:
            pass
        else:
            raise Hold("private-tuf-birth-existing")
        self._join_chain()
        need(identity(os.fstat(workfd)) == before, "private-tuf-birth-parent-before")
        os.mkdir(name, 0o700, dir_fd=workfd)
        self._join_chain()
        after = identity(os.fstat(workfd))
        need(work_identity(after) == work_identity(before) and after[3] == before[3] + 1,
             "private-tuf-birth-parent-after")
        original = identity(os.stat(name, dir_fd=workfd, follow_symlinks=False))
        need(stat.S_ISDIR(original[2]) and stat.S_IMODE(original[2]) == 0o700
             and original[3] == 2 and original[4:6] == (os.geteuid(), os.getegid())
             and original[:2] not in {m[:2] for _, _, m in self.chain} |
                                     {m[:2] for _, m in self.roots.values()},
             "private-tuf-birth-original")
        self._join_chain()
        need(identity(os.fstat(workfd)) == after, "private-tuf-birth-parent-rejoin")
        fd = os.open(name, TUF_DIR_FLAGS, dir_fd=workfd)
        need(fd not in {f for _, f, _ in self.chain} | {f for f, _ in self.roots.values()},
             "private-tuf-birth-fd")
        self.roots[name] = (fd, original)
        need(self._anchor(name) == original, "private-tuf-birth-held")
        self._empty(name, original)

    def _snapshot(self, rc, changed):
        dirs, files, optional = tuf_cache_roles()
        allowed = dirs | files | optional
        rows = {}
        cache = self._anchor("gh-cache", changed)
        tmp = self._anchor("gh-tmp", changed)
        self._empty("gh-tmp", tmp)
        uid, gid = os.geteuid(), os.getegid()

        def walk(fd, role, mark, parent_check):
            def check():
                parent_check()
                need(identity(os.fstat(fd)) == mark, "private-tuf-dir-held")
            check()
            need(role not in rows and len(rows) < TUF_ROLE_CAP, "private-tuf-roster-cap")
            rows[role] = mark
            permitted = {p[-1] for p in allowed if p and p[:-1] == role}
            names = set()
            with os.scandir(fd) as entries:
                for entry in entries:
                    name = entry.name
                    # Bounded by exact admitted names plus first rejected entry,
                    # before any deeper metadata or child open.
                    need(name in permitted and name not in names and len(names) < len(permitted)
                         and len(rows) < TUF_ROLE_CAP, "private-tuf-dir-entry")
                    names.add(name)
                    check()
                    child = role + (name,)
                    original = identity(os.stat(name, dir_fd=fd, follow_symlinks=False))
                    def child_check():
                        check()
                        need(identity(os.stat(name, dir_fd=fd, follow_symlinks=False)) == original,
                             "private-tuf-child-original")
                    child_check()
                    need(original[4:6] == (uid, gid)
                         and original[:2] not in {m[:2] for m in rows.values()}, "private-tuf-child-owner")
                    if child in dirs:
                        need(stat.S_ISDIR(original[2]) and stat.S_IMODE(original[2]) == 0o700,
                             "private-tuf-child-directory")
                        opened = os.open(name, TUF_DIR_FLAGS, dir_fd=fd)
                        need(identity(os.fstat(opened)) == original, "private-tuf-child-held")
                        walk(opened, child, original, child_check)
                        child_check()
                        need(identity(os.fstat(opened)) == original, "private-tuf-child-preclose")
                        os.close(opened)
                        child_check()
                    else:
                        need(child in files | optional and stat.S_ISREG(original[2])
                             and stat.S_IMODE(original[2]) == tuf_leaf_mode(child)
                             and original[3] == 1 and 0 < original[6] <= TUF_MAX_LEAF,
                             "private-tuf-child-file")
                        # Explicit metadata only: no open/read/hash of cache leaves.
                        rows[child] = original
                        child_check()
            check()

        def cache_check():
            need(self._anchor("gh-cache", changed) == cache, "private-tuf-cache-original")
        walk(self.roots["gh-cache"][0], (), cache, cache_check)
        need(self._anchor("gh-tmp", changed) == tmp, "private-tuf-tmp-original")
        self._empty("gh-tmp", tmp)
        tuf_cache_geometry(rows, rc, uid, gid)
        return rows, tmp

    def rejoin(self):
        need(self.state in ("FRESH", "FINAL"), "private-tuf-rejoin-state")
        if self.state == "FRESH":
            first = self._snapshot(1, False)
            need(first[0] == {(): self.roots["gh-cache"][1]}, "private-tuf-fresh-empty")
        else:
            need(self._snapshot(self.rc, True) == self.final, "private-tuf-final-drift")

    def begin(self):
        need(self.state == "FRESH", "private-tuf-begin-state")
        # Caller immediately rejoined FRESH roots before direct spawn.
        self.state = "ACTIVE"

    def finish(self, rc):
        need(self.state == "ACTIVE" and tuf_known_rc(rc), "private-tuf-terminal-state")
        self.state = "UNKNOWN"
        first = self._snapshot(rc, True)
        need(self._snapshot(rc, True) == first, "private-tuf-terminal-repeat")
        self.final, self.rc, self.state = first, rc, "FINAL"
        self.rejoin()

    def _published_mark(self, fd):
        workfd = self._work_fd()
        mark = identity(os.stat("trusted_root.jsonl", dir_fd=workfd, follow_symlinks=False))
        need(mark == identity(os.fstat(fd)) and stat.S_ISREG(mark[2])
             and stat.S_IMODE(mark[2]) == 0o400 and mark[3] == 1
             and mark[4:6] == (os.geteuid(), os.getegid()) and 0 <= mark[6] <= ROOT_CAP,
             "private-tuf-publication-original")
        self._join_chain()
        return mark

    def publish(self, raw):
        need(self.state == "FINAL" and self.rc == 0 and type(raw) is bytes
             and 0 < len(raw) <= ROOT_CAP, "private-tuf-publication-authority")
        self.rejoin()
        workfd = self._work_fd()
        try:
            os.stat("trusted_root.jsonl", dir_fd=workfd, follow_symlinks=False)
        except FileNotFoundError:
            pass
        else:
            raise Hold("private-tuf-publication-existing")
        self._join_chain()
        fd = os.open("trusted_root.jsonl", os.O_RDWR | os.O_CREAT | os.O_EXCL |
                     os.O_NOFOLLOW | os.O_CLOEXEC, 0o400, dir_fd=workfd)
        first = self._published_mark(fd)
        need(first[6] == 0 and self._published_mark(fd) == first, "private-tuf-publication-birth")
        at, steps, mark = 0, 0, first
        while at < len(raw):
            need(steps < 32 and self._published_mark(fd) == mark, "private-tuf-publication-prewrite")
            chunk = raw[at:at + 65536]
            count = os.write(fd, chunk)
            need(type(count) is int and 0 < count <= len(chunk), "private-tuf-publication-write")
            at += count
            steps += 1
            mark = self._published_mark(fd)
            need(mark[:6] == first[:6] and mark[6] == at, "private-tuf-publication-written")
        os.fsync(fd)
        finish = self._published_mark(fd)
        need(finish[:6] == first[:6] and finish[6] == len(raw), "private-tuf-publication-flushed")
        for _ in range(2):
            need(self._published_mark(fd) == finish, "private-tuf-publication-preread")
            need(os.pread(fd, len(raw) + 1, 0) == raw and os.pread(fd, 1, len(raw)) == b""
                 and self._published_mark(fd) == finish, "private-tuf-publication-readback")
        need(self._published_mark(fd) == finish, "private-tuf-publication-preclose")
        os.close(fd)
        workfd = self._work_fd()
        need(identity(os.stat("trusted_root.jsonl", dir_fd=workfd, follow_symlinks=False)) == finish,
             "private-tuf-publication-close")
        self.rejoin()
        return finish

    def receipt(self):
        need(self.state == "FINAL" and self.rc == 0, "private-tuf-receipt-state")
        self.rejoin()
        return tuf_cache_geometry(self.final[0], self.rc, os.geteuid(), os.getegid())

    def retire(self):
        need(self.state == "FINAL" and tuf_known_rc(self.rc), "private-tuf-retire-state")
        self.rejoin()
        self.state = "UNKNOWN"
        # Full final root marks retained from exact terminal snapshot.
        final = {"gh-cache": self.final[0][()], "gh-tmp": self.final[1]}
        closed_names = {}
        def join_closed():
            workfd = self._work_fd()
            for name, mark in closed_names.items():
                self._join_chain()
                need(identity(os.stat(name, dir_fd=workfd, follow_symlinks=False)) == mark,
                     "private-tuf-retired-name")
        for name in reversed(tuple(self.roots)):
            join_closed()
            need(self._anchor(name, True) == final[name], "private-tuf-retire-anchor")
            fd, _ = self.roots.pop(name)
            os.close(fd)
            closed_names[name] = final[name]
            join_closed()
        join_closed()
        # Each retained original ancestor rejoined before closing the deepest.
        while self.chain:
            self._join_chain()
            name, fd, original = self.chain[-1]
            mark = self._chain_held(fd)
            need(self._chain_named(name, self.chain[:-1]) == mark, "private-tuf-retire-chain-mark")
            self._chain_expected(len(self.chain) - 1, mark, original)
            self.chain.pop()
            os.close(fd)
            self._join_chain()
            need(self._chain_named(name, self.chain) == mark, "private-tuf-retire-chain-name")
        self.state = "RETIRED"


def private_tuf_output_reason(out, err):
    need(type(out) is bytes and type(err) is bytes, "private-tuf-output-type")
    if err:
        return "STDERR", None
    try:
        return None, trusted_root_inventory(out)
    except (Hold, UnicodeError, json.JSONDecodeError):
        return "GRAMMAR", None


def retire_private_tuf_output(tls, reason):
    need(type(tls) is RootTLS and tls.phase == "READY"
         and type(tls.tuf_scratch) is PrivateTufScratch and tls.tuf_scratch.state == "FINAL"
         and tls.tuf_scratch.rc == 0 and reason in ("STDERR", "GRAMMAR"),
         "private-tuf-output-retire-authority")
    private_tuf_phase("trusted-root", "OUTPUT_RETIRE")
    tls.retire()
    need(tls.phase == "RETIRED" and tls.tuf_scratch.state == "RETIRED", "private-tuf-output-retire")


def tuf_final_prelaunch(scratch, work, binary_fd, binding, fds, paths, marks):
    # After the complete TLS/scratch rejoin, immediately before scratch.begin
    # and direct Popen: original metadata only, no binary or capture body.
    need(type(scratch) is PrivateTufScratch and scratch.state == "FRESH"
         and scratch.work == work and type(binary_fd) is int and binary_fd >= 3
         and type(binding) is tuple and len(binding) == 3 and binding[2] == GH_BINARY_SHA
         and type(binding[1]) is tuple and len(binding[1]) == 2
         and tuple(fds) == tuple(paths) == tuple(marks) == ("stdout", "stderr"),
         "private-tuf-final-launch-authority")
    workfd = scratch._work_fd()
    work_original, gh_parent_original = binding[1]
    need(identity(os.fstat(workfd))[:6] == work_original, "private-tuf-final-work")
    for side in ("stdout", "stderr"):
        scratch._join_chain()
        leaf = "trusted-root-" + side
        need(paths[side] == work / leaf and identity(os.fstat(fds[side])) == marks[side]
             and identity(os.stat(leaf, dir_fd=workfd, follow_symlinks=False)) == marks[side],
             "private-tuf-final-capture")
    scratch._join_chain()
    parent = identity(os.stat(PRIVATE_NAME, dir_fd=workfd, follow_symlinks=False))
    need(parent[:6] == gh_parent_original and stat.S_ISDIR(parent[2]),
         "private-tuf-final-binary-parent")
    scratch._join_chain()
    need(identity(os.stat(PRIVATE_NAME, dir_fd=workfd, follow_symlinks=False)) == parent
         and identity(os.fstat(binary_fd)) == binding[0], "private-tuf-final-binary-held")
    # Fixed lexical child under the just-rejoined original named parent.
    # Trusted local metadata check, not a hostile same-UID atomic guarantee.
    need(identity(os.stat(PRIVATE_NAME + "/gh", dir_fd=workfd, follow_symlinks=False)) == binding[0],
         "private-tuf-final-binary-name")
    scratch._join_chain()
    need(identity(os.stat(PRIVATE_NAME, dir_fd=workfd, follow_symlinks=False)) == parent
         and identity(os.fstat(binary_fd)) == binding[0]
         and identity(os.fstat(workfd))[:6] == work_original, "private-tuf-final-binary-post")


def private_tuf_controls():
    global QUALIFY_PHASE
    # Invented role marks and fake state/chain calls. No filesystem, cache
    # body, supplier network, child process, or real scratch birth.
    from unittest import mock
    dirs, files, optional = tuf_cache_roles()
    uid, gid = os.geteuid(), os.getegid()
    all_roles = sorted(dirs | files | optional)
    rows = {}
    for i, role in enumerate(all_roles):
        child_dirs = sum(p != role and p[:-1] == role and p in dirs for p in all_roles)
        rows[role] = (1, i + 100, stat.S_IFDIR | 0o700, 2 + child_dirs, uid, gid, 0, 1, 1) if role in dirs else (
            1, i + 100, stat.S_IFREG | tuf_leaf_mode(role), 1, uid, gid, 10, 1, 1)
    minimal = {(): (1, 100, stat.S_IFDIR | 0o700, 2, uid, gid, 0, 1, 1)}
    need(tuf_cache_geometry(rows, 0, uid, gid) == (len(rows), 10 * (len(files) + len(optional))),
         "private-tuf-control-full")
    need(tuf_cache_geometry(minimal, 9, uid, gid) == (1, 0), "private-tuf-control-partial")
    count = 2
    leaf = sorted(files)[0]
    def refused(call):
        try:
            call()
        except Hold:
            return 1
        raise Hold("private-tuf-control-false-accept")
    for bad, rc in ((minimal, 0), (rows, True), (rows, 79), (rows, -1),
                    ({**rows, ("unknown",): rows[leaf]}, 0),
                    ({p: m for p, m in rows.items() if p != leaf}, 0)):
        count += refused(lambda: tuf_cache_geometry(bad, rc, uid, gid))
    for pos, value in ((0, -1), (1, 0), (1, rows[()][1]), (2, stat.S_IFLNK | 0o700), (3, 2),
                       (4, uid + 1), (6, TUF_MAX_LEAF + 1), (6, 0)):
        changed = rows[leaf][:pos] + (value,) + rows[leaf][pos+1:]
        count += refused(lambda: tuf_cache_geometry({**rows, leaf: changed}, 0, uid, gid))
    mirror = ("gh", ".sigstore", "root", TUF_MIRRORS[0])
    for role, wrong in ((mirror + ("root.json",), 0o600),
                        (mirror + ("targets", "trusted_root.json"), 0o644),
                        (mirror[:-1] + (TUF_MIRRORS[0] + ".json",), 0o644)):
        changed = rows[role][:2] + (stat.S_IFREG | wrong,) + rows[role][3:]
        count += refused(lambda: tuf_cache_geometry({**rows, role: changed}, 0, uid, gid))
    large = {p: m[:6] + (TUF_MAX_LEAF,) + m[7:] if p in files else m for p,m in rows.items()}
    count += refused(lambda: tuf_cache_geometry(large, 0, uid, gid))
    scratch = object.__new__(PrivateTufScratch)
    scratch.state = "FRESH"
    scratch.rejoin = mock.Mock(side_effect=AssertionError("unexpected path contact"))
    scratch.begin()
    need(scratch.state == "ACTIVE", "private-tuf-control-begin")
    scratch.rejoin.assert_not_called(); count += 1
    count += refused(scratch.begin)
    scratch._snapshot = mock.Mock(side_effect=AssertionError("unexpected snapshot"))
    count += refused(lambda: scratch.finish(79))
    scratch._snapshot.assert_not_called()
    actual = (rows, minimal[()])
    scratch._snapshot = mock.Mock(return_value=actual)
    scratch.rejoin = mock.Mock()
    scratch.finish(0)
    need(scratch.state == "FINAL" and scratch.final == actual and scratch.rc == 0
         and scratch._snapshot.call_args_list == [mock.call(0, True)] * 2,
         "private-tuf-control-finish")
    scratch.rejoin.assert_called_once_with(); count += 1
    scratch.state = "ACTIVE"
    scratch._snapshot = mock.Mock(side_effect=(actual, (minimal, minimal[()])))
    scratch.rejoin.reset_mock()
    count += refused(lambda: scratch.finish(0))
    need(scratch.state == "UNKNOWN", "private-tuf-control-sticky")
    scratch.rejoin.assert_not_called()
    count += refused(scratch.retire)
    # First original ancestor drift forbids deeper named/FD contact.
    scratch = object.__new__(PrivateTufScratch)
    scratch.work = Path("/invented/outer/wheel")
    scratch.chain = [(None, 10, minimal[()]), ("invented", 11, rows[("gh",)])]
    scratch._chain_named = mock.Mock(return_value=minimal[()])
    scratch._chain_held = mock.Mock(return_value=rows[("gh",)])
    count += refused(scratch._join_chain)
    scratch._chain_named.assert_called_once_with(None, [])
    scratch._chain_held.assert_called_once_with(10)
    # Exact output grammar/stderr are classified only in memory. Retirement
    # authority rejects a nonterminal or failed closure before any new result.
    need(private_tuf_output_reason(b"not-json", b"nonempty") == ("STDERR", None)
         and private_tuf_output_reason(b"not-json\nother\n", b"") == ("GRAMMAR", None),
         "private-tuf-control-output-refusal")
    media = "application/vnd.dev.sigstore.trustedroot+json;version=0.1"
    invented = b"".join((json.dumps({"mediaType": media, "tlogs": [{"invented": n}],
         "certificateAuthorities": [{"invented": n}]}, separators=(",", ":")) + "\n").encode()
         for n in (1, 2))
    need(private_tuf_output_reason(invented, b"") == (None, [[1, 1, 0, 0], [1, 1, 0, 0]]),
         "private-tuf-control-output-positive")
    count += 3
    owner = object.__new__(RootTLS)
    owner.phase = "READY"
    owner.tuf_scratch = object.__new__(PrivateTufScratch)
    owner.tuf_scratch.state, owner.tuf_scratch.rc = "ACTIVE", 0
    owner.retire = mock.Mock(side_effect=AssertionError("unexpected retirement"))
    count += refused(lambda: retire_private_tuf_output(owner, "GRAMMAR"))
    owner.retire.assert_not_called()
    owner.tuf_scratch.state = "FINAL"
    def retire():
        owner.phase = "RETIRED"
        owner.tuf_scratch.state = "RETIRED"
    owner.retire = mock.Mock(side_effect=retire)
    prior_phase = QUALIFY_PHASE
    retire_private_tuf_output(owner, "GRAMMAR")
    need(owner.phase == "RETIRED" and owner.tuf_scratch.state == "RETIRED",
         "private-tuf-control-output-retired")
    owner.retire.assert_called_once_with(); count += 1
    owner.phase, owner.tuf_scratch.state = "READY", "FINAL"
    owner.retire = mock.Mock(side_effect=Hold("invented-unknown-close"))
    count += refused(lambda: retire_private_tuf_output(owner, "STDERR"))
    owner.retire.assert_called_once_with()
    # Pure controls leave the surrounding real qualification phase unchanged.
    QUALIFY_PHASE = prior_phase
    # The real bounded publication routine must inspect its exclusive original
    # empty mark before the first byte. A nonempty mock birth is sticky and
    # does not contact write, fsync, read or close.
    scratch = object.__new__(PrivateTufScratch)
    scratch.state, scratch.rc = "FINAL", 0
    scratch.rejoin = mock.Mock()
    scratch._work_fd = mock.Mock(return_value=11)
    scratch._join_chain = mock.Mock()
    fake = (1, 80, stat.S_IFREG | 0o400, 1, uid, gid, 1, 1, 1)
    scratch._published_mark = mock.Mock(return_value=fake)
    with mock.patch.object(os, "stat", side_effect=FileNotFoundError), \
         mock.patch.object(os, "open", return_value=21), \
         mock.patch.object(os, "write") as put, mock.patch.object(os, "fsync") as sync, \
         mock.patch.object(os, "pread") as get, mock.patch.object(os, "close") as close:
        count += refused(lambda: scratch.publish(b"abc"))
        put.assert_not_called(); sync.assert_not_called(); get.assert_not_called(); close.assert_not_called()
    # The actual final metadata-only launch routine: positive exact original
    # chain/captures/binary, then changed capture/parent/binary-held before
    # any deeper named successor. No supplier body or child contact.
    from types import SimpleNamespace
    scratch = object.__new__(PrivateTufScratch)
    scratch.state, scratch.work = "FRESH", Path("/invented/outer/wheel")
    scratch._work_fd = mock.Mock(return_value=11)
    scratch._join_chain = mock.Mock()
    def meta(ino, mode, size=0, links=1):
        return (1, ino, mode, links, uid, gid, size, 1, 1)
    workmark = meta(11, stat.S_IFDIR | 0o700, links=5)
    parentmark = meta(12, stat.S_IFDIR | 0o700, links=2)
    binarymark = meta(13, stat.S_IFREG | 0o500, GH_BINARY_EXTENT)
    outputs = {"stdout": meta(21, stat.S_IFREG | 0o600),
               "stderr": meta(22, stat.S_IFREG | 0o600)}
    fds = {"stdout": 21, "stderr": 22}
    paths = {side: scratch.work / ("trusted-root-" + side) for side in fds}
    binding = (binarymark, (workmark[:6], parentmark[:6]), GH_BINARY_SHA)
    def as_stat(mark):
        return SimpleNamespace(**dict(zip(("st_dev", "st_ino", "st_mode", "st_nlink", "st_uid",
            "st_gid", "st_size", "st_ctime_ns", "st_mtime_ns"), mark, strict=True)))
    def prelaunch(drift):
        trace = []
        def held(fd):
            trace.append(("held", fd))
            marks = {11: workmark, 13: binarymark, 21: outputs["stdout"], 22: outputs["stderr"]}
            mark = marks[fd]
            if drift == "binary" and fd == 13:
                mark = mark[:1] + (99,) + mark[2:]
            return as_stat(mark)
        def named(leaf, *, dir_fd, follow_symlinks):
            need(dir_fd == 11 and follow_symlinks is False, "private-tuf-control-relative")
            trace.append(("named", leaf))
            mapping = {"trusted-root-stdout": outputs["stdout"], "trusted-root-stderr": outputs["stderr"],
                       PRIVATE_NAME: parentmark, PRIVATE_NAME + "/gh": binarymark}
            mark = mapping[leaf]
            if (drift == "capture" and leaf == "trusted-root-stdout") or (drift == "parent" and leaf == PRIVATE_NAME):
                mark = mark[:1] + (98,) + mark[2:]
            return as_stat(mark)
        with mock.patch.object(os, "stat", side_effect=named), mock.patch.object(os, "fstat", side_effect=held), \
             mock.patch.object(os, "pread") as get, mock.patch.object(subprocess, "Popen") as spawn:
            call = lambda: tuf_final_prelaunch(scratch, scratch.work, 13, binding, fds, paths, outputs)
            if drift is None:
                call()
            else:
                refused(call)
            get.assert_not_called(); spawn.assert_not_called()
        return trace
    exact = prelaunch(None)
    need(exact == [("held", 11), ("held", 21), ("named", "trusted-root-stdout"),
                   ("held", 22), ("named", "trusted-root-stderr"), ("named", PRIVATE_NAME),
                   ("named", PRIVATE_NAME), ("held", 13), ("named", PRIVATE_NAME + "/gh"),
                   ("named", PRIVATE_NAME), ("held", 13), ("held", 11)], "private-tuf-control-final-launch")
    count += 1
    need(prelaunch("capture") == exact[:3], "private-tuf-control-no-capture-successor"); count += 1
    need(prelaunch("parent") == exact[:6], "private-tuf-control-no-parent-successor"); count += 1
    need(prelaunch("binary") == exact[:8], "private-tuf-control-no-binary-successor"); count += 1
    need(count == 38, "private-tuf-control-count")
    return count


def expected_private_args(work: Path, label: str) -> list:
    need(
        type(label) is str and label in ("gh-version", "trusted-root", "attestation"),
        "gh-private-command-label",
    )
    if label == "gh-version":
        return ["--version"]
    if label == "trusted-root":
        return ["attestation", "trusted-root", "--hostname", "github.com"]
    return [
        "attestation",
        "verify",
        str(work / NAME),
        "--bundle",
        str(work / "bundle.json"),
        "--custom-trusted-root",
        str(work / "trusted_root.jsonl"),
        "--repo",
        "coveragepy/coveragepy",
        "--predicate-type",
        PREDICATE,
        "--cert-identity",
        CERT,
        "--cert-oidc-issuer",
        ISSUER,
        "--signer-digest",
        SOURCE,
        "--source-ref",
        "refs/heads/main",
        "--source-digest",
        SOURCE,
        "--deny-self-hosted-runners",
        "--format",
        "json",
    ]


def private_fd_digest(fd: int, mark: tuple) -> str:
    need(identity(os.fstat(fd)) == mark and mark[6] == GH_BINARY_EXTENT, "gh-private-fd-mark")
    h = hashlib.sha256()
    at = 0
    while at < GH_BINARY_EXTENT:
        part = os.pread(fd, min(65536, GH_BINARY_EXTENT - at), at)
        need(bool(part), "gh-private-fd-short")
        h.update(part)
        at += len(part)
    need(
        os.pread(fd, 1, GH_BINARY_EXTENT) == b"" and identity(os.fstat(fd)) == mark,
        "gh-private-fd-end",
    )
    return h.hexdigest()


def _private_timeout_cleanup(proc, pid):
    # Caller is exclusively the genuine preterminal TimeoutExpired branch.
    # No PID fallback, no force escalation, no capture/source successor after this attempt.
    try:
        if (type(pid) is int and pid > 0 and type(proc.pid) is int and proc.pid == pid
                and proc.poll() is None and os.getpgid(pid) == pid):
            os.killpg(pid, signal.SIGTERM)
            proc.wait(timeout=5)
    except (OSError, subprocess.SubprocessError):
        pass


def _run_private_child(label, argv, work, timeout, fd, tls):
    need(
        type(label) is str
        and re.fullmatch(r"[a-z0-9-]+", label)
        and type(argv) is list
        and argv
        and type(timeout) is int
        and 1 <= timeout <= 180,
        "child-shape",
    )
    need(
        type(tls) is RootTLS
        and tls.work == work
        and type(fd) is int
        and fd >= 3
        and argv == [str(work / PRIVATE_NAME / "gh"), *expected_private_args(work, label)],
        "private-child-authority",
    )
    private_tuf_phase(label, "ENV")
    env = tls.environment()
    need(
        env == tls.environment()
        and env["GH_TELEMETRY"] == "false"
        and env["DO_NOT_TRACK"] == "true"
        and not any(
            k in env
            for k in (
                "GITHUB_TOKEN",
                "GH_TOKEN",
                "CODECOV_TOKEN",
                "HTTP_PROXY",
                "HTTPS_PROXY",
                "ALL_PROXY",
                "PYTHONPATH",
                "LD_PRELOAD",
                "LD_LIBRARY_PATH",
                "SSH_AUTH_SOCK",
                "ACTIONS_ID_TOKEN_REQUEST_TOKEN",
                "ACTIONS_ID_TOKEN_REQUEST_URL",
            )
        ),
        "private-child-environment",
    )
    scratch = tls.tuf_scratch if label == "trusted-root" else None
    if label == "trusted-root":
        need(type(scratch) is PrivateTufScratch and scratch.state == "FRESH"
             and "XDG_CACHE_HOME" not in env and env["TMPDIR"] == str(work),
             "private-tuf-child-scratch-authority")
        env = env | {"XDG_CACHE_HOME": str(work / "gh-cache"), "TMPDIR": str(work / "gh-tmp")}
    fds = {}
    paths = {}
    marks = {}
    known_terminal_hold = False
    try:
        private_tuf_phase(label, "CAPTURE_BIRTH")
        # Capture birth is single-use; an uncertain birth or mark never retires another FD.
        for name in ("stdout", "stderr"):
            p = work / (label + "-" + name)
            f = os.open(p, os.O_RDWR | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW | os.O_CLOEXEC, 0o600)
            fds[name] = f
            paths[name] = p
            m = identity(os.fstat(f))
            need(m == identity(p.lstat()) and stat.S_ISREG(m[2]) and m[3] == 1
                 and m[4] == os.geteuid() and stat.S_IMODE(m[2]) == 0o600 and m[6] == 0,
                 "private-child-capture-owner")
            marks[name] = m
        binding = private_gh_observation(work, Path(argv[0]))
        need(
            identity(os.fstat(fd)) == binding[0] and private_fd_digest(fd, binding[0]) == GH_BINARY_SHA,
            "private-child-immediate-binding",
        )
        private_tuf_phase(label, "PRELAUNCH")
        if scratch is not None:
            owned_fds = [fd, *fds.values(), *(f for _, f, _ in scratch.chain),
                         *(f for f, _ in scratch.roots.values())]
            need(len(owned_fds) == len(set(owned_fds))
                 and len(set([binding[0][:2], *(m[:2] for m in marks.values()),
                              *(m[:2] for _, _, m in scratch.chain),
                              *(m[:2] for _, m in scratch.roots.values())])) == len(owned_fds),
                 "private-tuf-distinct-fd-roles")
            for name, capture in fds.items():
                need(identity(os.fstat(capture)) == marks[name] == identity(paths[name].lstat()),
                     "private-tuf-original-capture-prelaunch")
        tls.rejoin()
        if scratch is not None:
            tuf_final_prelaunch(scratch, work, fd, binding, fds, paths, marks)
            scratch.begin()
        private_tuf_phase(label, "POPEN")
        proc = subprocess.Popen(
            argv,
            executable=f"/proc/self/fd/{fd}",
            pass_fds=(fd,),
            cwd=work,
            env=env,
            stdin=subprocess.DEVNULL,
            stdout=fds["stdout"],
            stderr=fds["stderr"],
            start_new_session=True,
            preexec_fn=restricted_child,
            umask=0o077 if label == "trusted-root" else -1,
        )
        pid = proc.pid
        need(type(pid) is int and pid > 0, "private-child-original-pid")
        private_tuf_phase(label, "WAIT")
        try:
            rc = proc.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            # Only this genuine preterminal timeout may test the original live direct/group.
            tls.phase = "UNKNOWN"
            _private_timeout_cleanup(proc, pid)
            raise
        except BaseException:
            tls.phase = "UNKNOWN"
            raise
        # A returned disallowed, negative or untyped terminal is sticky BEFORE any group,
        # poll, signal, capture or source contact. A group ambiguity is equally final.
        need(type(rc) is int and 0 <= rc <= 255 and rc != 79, "private-child-terminal-unadmitted")
        need(type(proc.pid) is int and proc.pid == pid, "private-child-original-pid-drift")
        private_tuf_phase(label, "GROUP")
        try:
            os.killpg(pid, 0)
        except ProcessLookupError:
            pass
        else:
            raise Hold("private-child-group-open")
        private_tuf_phase(label, "GROUP_CLOSED")
        if scratch is not None:
            private_tuf_phase(label, "SCRATCH_FINAL")
            scratch.finish(rc)
        private_tuf_phase(label, "CAPTURE_FINAL")
        tls.rejoin()
        final = {}
        for name, f in fds.items():
            m = identity(os.fstat(f))
            need(
                m == identity(paths[name].lstat()) and m[:6] == marks[name][:6] and 0 <= m[6] <= 16 * 1024 * 1024,
                "private-child-capture-postmark",
            )
            final[name] = m
        result = {}
        if rc == 0:
            for name, f in fds.items():
                m = final[name]
                need(identity(os.fstat(f)) == m == identity(paths[name].lstat()), "private-child-capture-prebody")
                raw = os.pread(f, m[6] + 1, 0)
                need(
                    len(raw) == m[6]
                    and os.pread(f, m[6] + 1, 0) == raw
                    and os.pread(f, 1, m[6]) == b""
                    and identity(os.fstat(f)) == m == identity(paths[name].lstat()),
                    "private-child-capture-repeat",
                )
                result[name] = raw
        for name in reversed(tuple(fds)):
            f = fds[name]
            need(identity(os.fstat(f)) == final[name] == identity(paths[name].lstat()),
                 "private-child-capture-preclose")
            del fds[name]
            os.close(f)
            need(identity(paths[name].lstat()) == final[name], "private-child-capture-close")
        if rc != 0:
            known_terminal_hold = True
            raise ChildTerminalHold(label, rc)
        return result["stdout"], result["stderr"]
    except ChildTerminalHold:
        if not known_terminal_hold:
            tls.phase = "UNKNOWN"
            raise Hold("private-child-unattributed-terminal") from None
        raise
    except BaseException:
        # No poll/kill, capture read, close, or source rejoin after an unknown terminal or
        # custody failure. The enclosing one-shot process exits; never retry remaining FDs.
        tls.phase = "UNKNOWN"
        raise


def held_verify_input(path: Path, expected: tuple) -> tuple:
    mark = identity(path.lstat())
    need(
        stat.S_ISREG(mark[2])
        and mark[3] == 1
        and mark[4] == os.geteuid()
        and stat.S_IMODE(mark[2]) == 0o400
        and mark[6] == expected[0],
        "private-attestation-input-shape",
    )
    fd = os.open(path, os.O_RDONLY | os.O_NONBLOCK | os.O_NOFOLLOW | os.O_CLOEXEC)
    need(identity(os.fstat(fd)) == mark == identity(path.lstat()), "private-attestation-input-held")
    need(path.resolve(strict=True) == path, "private-attestation-input-canonical")
    need(identity(os.fstat(fd)) == mark == identity(path.lstat()), "private-attestation-input-postcanonical")
    verify_input_rejoin(path, fd, mark, expected)
    # On a custody exception, caller marks the whole one-shot invocation UNKNOWN.
    return fd, mark, expected


def verify_input_rejoin(path: Path, fd: int, mark: tuple, expected: tuple):
    need(
        identity(os.fstat(fd)) == mark == identity(path.lstat()) and mark[6] == expected[0],
        "private-attestation-input-mark",
    )
    raw = os.pread(fd, expected[0] + 1, 0)
    need(
        len(raw) == expected[0]
        and sha(raw) == expected[1]
        and os.pread(fd, expected[0] + 1, 0) == raw
        and os.pread(fd, 1, expected[0]) == b""
        and identity(os.fstat(fd)) == mark == identity(path.lstat()),
        "private-attestation-input-pin",
    )


def prepare_trusted_root(work: Path, path: Path, tls: RootTLS) -> dict:
    need(type(tls) is RootTLS and tls.work == work and tls.trust_pin is None
         and tls.tuf_scratch is None, "private-tuf-single-use")
    known_output_retired = False
    try:
        private_tuf_phase("trusted-root", "BIRTH")
        tls.tuf_scratch = PrivateTufScratch(tls)
        out, err = invoke_private_gh(work, path, tls, "trusted-root", expected_private_args(work, "trusted-root"), 85)
        private_tuf_phase("trusted-root", "OUTPUT")
        # Only known rc0 + exact original direct group/captures/binary closure
        # reaches this finite grammar check. No fallback on rejected material.
        reason, scopes = private_tuf_output_reason(out, err)
        if reason is not None:
            retire_private_tuf_output(tls, reason)
            known_output_retired = True
            raise PrivateTufOutputHold(reason)
        private_tuf_phase("trusted-root", "OUTPUT_PUBLISH")
        tls.trust_mark = tls.tuf_scratch.publish(out)
        tls.trust_pin = (len(out), sha(out))
        tls.rejoin()
        roles, extent = tls.tuf_scratch.receipt()
        print("FLITZ_PRIVATE_TUF_SCRATCH PASS rc=0 cache_roles=" + str(roles)
              + " cache_bytes=" + str(extent) + " tmp_empty=YES owner_metadata_only=YES owner_cache_body=NO",
              flush=True)
        return {"sha256": tls.trust_pin[1], "extent": tls.trust_pin[0], "scopes": scopes}
    except PrivateTufOutputHold:
        if not known_output_retired:
            tls.phase = "UNKNOWN"
            raise Hold("private-tuf-output-unattributed") from None
        raise
    except ChildTerminalHold:
        # invoke_private_gh has already positively retired TLS and scratch.
        if tls.phase != "RETIRED" or tls.tuf_scratch.state != "RETIRED":
            tls.phase = "UNKNOWN"
            raise Hold("private-tuf-terminal-unattributed") from None
        raise
    except BaseException:
        tls.phase = "UNKNOWN"
        raise


def invoke_private_gh(work: Path, path: Path, tls: RootTLS, label: str, args: list, timeout: int) -> tuple:
    # Validate command and fixed role BEFORE any named tool contact.
    need(
        type(args) is list
        and args == expected_private_args(work, label)
        and path == work / PRIVATE_NAME / "gh"
        and type(tls) is RootTLS
        and tls.work == work
        and type(timeout) is int
        and timeout == {"gh-version": 15, "trusted-root": 85, "attestation": 90}[label],
        "gh-private-invoke-authority",
    )
    inputs = {}
    known_failure_retired = False
    try:
        tls.rejoin()
        if label == "attestation":
            need(tls.trust_pin is not None and tls.trust_mark is not None, "private-tuf-required")
            for name, pin in (
                (NAME, (222806, WHEEL_SHA)),
                ("bundle.json", (9553, BUNDLE_SHA)),
                ("trusted_root.jsonl", tls.trust_pin),
            ):
                target = work / name
                inputs[target] = held_verify_input(target, pin)
        observed = private_gh_observation(work, path)
        fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_CLOEXEC)
        mark = observed[0]
        need(
            identity(os.fstat(fd)) == mark == identity(path.lstat())
            and private_fd_digest(fd, mark) == GH_BINARY_SHA
            and private_fd_digest(fd, mark) == GH_BINARY_SHA,
            "gh-private-invoke-pin",
        )
        tls.rejoin()
        for target, (input_fd, input_mark, expected) in inputs.items():
            verify_input_rejoin(target, input_fd, input_mark, expected)
        terminal = None
        try:
            result = _run_private_child(label, [str(path), *args], work, timeout, fd, tls)
        except ChildTerminalHold as error:
            terminal = error
            result = None
        # This branch is reachable only after typed natural terminal, original group absent,
        # and all exact child capture roles retired. Unknown never reaches source or FD contact.
        private_tuf_phase(label, "INVOKE_POST")
        need(tls.phase == "READY" and (terminal is not None or
             (type(result) is tuple and len(result) == 2 and all(type(raw) is bytes for raw in result))),
             "gh-private-invoke-known-child")
        need(
            identity(os.fstat(fd)) == mark == identity(path.lstat())
            and private_fd_digest(fd, mark) == GH_BINARY_SHA
            and private_gh_observation(work, path) == observed,
            "gh-private-invoke-postjoin",
        )
        tls.rejoin()
        need(identity(os.fstat(fd)) == mark == identity(path.lstat()), "gh-private-invoke-preclose")
        os.close(fd)
        need(identity(path.lstat()) == mark, "gh-private-invoke-close")
        for target in reversed(tuple(inputs)):
            input_fd, input_mark, expected = inputs[target]
            verify_input_rejoin(target, input_fd, input_mark, expected)
            inputs.pop(target)
            os.close(input_fd)
            need(identity(target.lstat()) == input_mark, "private-attestation-input-close")
        if terminal is not None:
            tls.retire()
            known_failure_retired = True
            raise terminal
        return result
    except ChildTerminalHold:
        if not known_failure_retired:
            tls.phase = "UNKNOWN"
            raise Hold("private-invoke-unattributed-terminal") from None
        raise
    except BaseException:
        # No cleanup/contact after an uncertain child, source, capture or FD closure.
        tls.phase = "UNKNOWN"
        raise

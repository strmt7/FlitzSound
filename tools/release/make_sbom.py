#!/usr/bin/env python3
"""Deterministic SPDX 2.3 JSON release-asset inventory for FlitzSound Tier A.

Lists the supplied complete archive assets and their checksums. It does not
inspect archive members, linked runtime dependencies, or third-party rights.
The repository's AGPL grant and all existing third-party terms remain intact.
"""
from __future__ import annotations

import argparse
import datetime
import hashlib
import json
import re
import sys
from pathlib import Path

from release_paths import (
    ReleasePathError, artifact_inputs, checked_epoch, describe_input,
    exclusive_output, hashes, need, output_path, portable_name, rejoin_input, strong_hash,
)

_VERSION = re.compile(r"(0|[1-9][0-9]{0,4})\.(0|[1-9][0-9]?)\.(0|[1-9][0-9]?)")
_COMMIT = re.compile(r"[0-9a-f]{40}")


def release_identity(version: str, commit: str) -> None:
    match = _VERSION.fullmatch(version)
    need(match is not None, "noncanonical release version")
    major, minor, patch = (int(value) for value in match.groups())
    need(major <= 65535 and (major, minor, patch) != (0, 0, 0),
         "unsupported release version")
    need(_COMMIT.fullmatch(commit) is not None and commit != "0" * 40,
         "noncanonical release commit")


def sha256(path: Path) -> str:
    return strong_hash(describe_input(path, portable_name(path.name)))


def make_document(version: str, commit: str, epoch: int, entries: tuple) -> dict:
    release_identity(version, commit)
    epoch = checked_epoch(epoch)
    created = datetime.datetime.fromtimestamp(
        epoch, tz=datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    files = []
    asset_sha1 = []
    for index, entry in enumerate(entries, 1):
        legacy, strong = hashes(entry)
        asset_sha1.append(legacy)
        files.append({
            "SPDXID": f"SPDXRef-File-{index:06d}",
            "fileName": f"./{entry.name}",
            "checksums": [
                {"algorithm": "SHA1", "checksumValue": legacy},
                {"algorithm": "SHA256", "checksumValue": strong},
            ],
            "licenseConcluded": "NOASSERTION",
            "licenseInfoInFiles": ["NOASSERTION"],
            "copyrightText": "NOASSERTION",
            "comment": "Aggregate release asset; internal files and rights not analyzed.",
        })
    # SPDX 2.3 section 7.9: one lowercase file SHA1 per modeled asset,
    # sorted lexically and concatenated without separators. This is format
    # metadata only; strong per-asset SHA256 remains authoritative.
    verification = hashlib.sha1("".join(sorted(asset_sha1)).encode("ascii"),
                                usedforsecurity=False).hexdigest()
    doc = {
        "spdxVersion": "SPDX-2.3",
        "dataLicense": "CC0-1.0",
        "SPDXID": "SPDXRef-DOCUMENT",
        "name": f"flitzsound-{version}",
        "creationInfo": {"created": created, "creators": ["Tool: flitzsound-make_sbom-2"]},
        "packages": [{
            "SPDXID": "SPDXRef-Package-FlitzSound",
            "name": "FlitzSound release asset set",
            "versionInfo": version,
            "downloadLocation":
                f"https://github.com/strmt7/FlitzSound/releases/tag/v{version}",
            # The package modeled here is the set of archive files, not their contents.
            "filesAnalyzed": True,
            "packageVerificationCode": {"packageVerificationCodeValue": verification},
            "licenseConcluded": "NOASSERTION",
            "licenseInfoFromFiles": ["NOASSERTION"],
            "licenseDeclared": "NOASSERTION",
            "copyrightText": "NOASSERTION",
            "supplier": "NOASSERTION",
            "externalRefs": [{
                "referenceCategory": "PACKAGE-MANAGER",
                "referenceType": "purl",
                "referenceLocator": f"pkg:github/strmt7/flitzsound@v{version}",
            }],
            "comment":
                "Inventory of the supplied complete release archives; "
                "not a dependency, member-content, or rights scan. "
                "The retained AGPL version 3 text is LICENSES/AGPL-3.0.txt; "
                "applicable per-file AGPL-3.0-or-later notices, existing grants and third-party terms are unchanged. "
                "The licensing index is not an archive-level license declaration. "
                f"Expected corresponding source asset (not verified here): flitzsound-{version}-source.tar.gz. "
                "SHA1 is SPDX-required file metadata, not a security trust decision; SHA256 is retained.",
        }],
        "files": files,
        "hasExtractedLicensingInfos": [],
        "relationships": [{
            "spdxElementId": "SPDXRef-DOCUMENT",
            "relationshipType": "DESCRIBES",
            "relatedSpdxElement": "SPDXRef-Package-FlitzSound",
        }] + [{
            "spdxElementId": "SPDXRef-Package-FlitzSound",
            "relationshipType": "CONTAINS",
            "relatedSpdxElement": item["SPDXID"],
        } for item in files],
    }
    # SPDX document-specific identity binds every stable field, including assets
    # and epoch. Identical inputs reproduce it; altered inventories do not.
    namespace_key = hashlib.sha256(json.dumps(
        doc, sort_keys=True, separators=(",", ":"), ensure_ascii=True,
        allow_nan=False).encode("utf-8")).hexdigest()
    doc["documentNamespace"] = (
        f"https://github.com/strmt7/FlitzSound/releases/v{version}/sbom/"
        f"{commit}/{namespace_key}"
    )
    return doc


def write_document(version: str, commit: str, epoch: int, out: Path,
                   artifacts: list[Path]) -> None:
    release_identity(version, commit)
    checked_epoch(epoch)
    entries = artifact_inputs(artifacts)
    destination, chain = output_path(out, inputs=entries)
    doc = make_document(version, commit, epoch, entries)
    wire = (json.dumps(doc, indent=2, ensure_ascii=True, allow_nan=False) + "\n").encode("utf-8")
    budget = 1024**2 + len(entries) * 4096
    need(len(wire) <= budget, "release SBOM extent")
    def write(stream):
        need(stream.write(wire) == len(wire), "short release SBOM")
    def rejoin():
        for entry in entries:
            rejoin_input(entry)
    exclusive_output(destination, chain, write, rejoin, budget)


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--version", required=True)
    ap.add_argument("--commit", required=True)
    ap.add_argument("--epoch", required=True, type=int)
    ap.add_argument("--out", required=True, type=Path,
                    help="fresh filename in an existing ordinary output directory")
    ap.add_argument("artifacts", nargs="+", type=Path)
    args = ap.parse_args(argv)
    try:
        write_document(args.version, args.commit, args.epoch, args.out, args.artifacts)
        print(f"{sha256(args.out)}  {args.out.name}")
    except (OSError, ReleasePathError) as exc:
        print(f"release SBOM HOLD: {type(exc).__name__}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

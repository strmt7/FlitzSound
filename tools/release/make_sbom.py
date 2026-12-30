#!/usr/bin/env python3
"""Minimal deterministic SPDX 2.3 JSON SBOM for FlitzSound Tier A.

Scratch draft (wave385 track5), intended landing path:
tools/release/make_sbom.py. Stdlib only, no network.

Scope honesty: Tier A ships only the dependency-free C++20 core and
CLI (no third-party runtime dependencies), so a hand-generated SBOM
naming the primary package and every shipped file with its SHA-256
is complete *for Tier A*. It is NOT a dependency scanner. Tier B
(player) releases bundle WinAppSDK/.NET and Compose/Media3 and must
use a real scanner (e.g. Syft via anchore/sbom-action, Gradle/NuGet
lockfiles) instead of, or in addition to, this generator.

Determinism: document namespace and creation time derive from the
version, commit and SOURCE_DATE_EPOCH, never from wall-clock time,
so identical inputs give byte-identical SBOMs.
"""
from __future__ import annotations

import argparse
import datetime
import hashlib
import json
import sys
from pathlib import Path


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--version", required=True, help="software version, e.g. 0.1.0")
    ap.add_argument("--commit", required=True, help="full tagged commit SHA")
    ap.add_argument("--epoch", required=True, type=int,
                    help="SOURCE_DATE_EPOCH (tagged commit time)")
    ap.add_argument("--out", required=True, type=Path)
    ap.add_argument("artifacts", nargs="+", type=Path,
                    help="release asset files the SBOM describes")
    args = ap.parse_args(argv)

    created = datetime.datetime.fromtimestamp(
        args.epoch, tz=datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    files = []
    for path in sorted(args.artifacts, key=lambda p: p.name):
        files.append({
            "SPDXID": f"SPDXRef-File-{path.name}",
            "fileName": f"./{path.name}",
            "checksums": [{
                "algorithm": "SHA256",
                "checksumValue": sha256(path),
            }],
            "licenseConcluded": "AGPL-3.0-or-later",
            "copyrightText": "Copyright (C) 2026 Stratos (strmt7)",
        })
    doc = {
        "spdxVersion": "SPDX-2.3",
        "dataLicense": "CC0-1.0",
        "SPDXID": "SPDXRef-DOCUMENT",
        "name": f"flitzsound-{args.version}",
        "documentNamespace":
            f"https://github.com/strmt7/FlitzSound/releases/v{args.version}"
            f"/sbom/{args.commit}",
        "creationInfo": {
            "created": created,
            "creators": ["Tool: flitzsound-make_sbom-1"],
        },
        "packages": [{
            "SPDXID": "SPDXRef-Package-FlitzSound",
            "name": "FlitzSound",
            "versionInfo": args.version,
            "downloadLocation":
                f"https://github.com/strmt7/FlitzSound/releases/tag/v{args.version}",
            "filesAnalyzed": True,
            "licenseConcluded": "AGPL-3.0-or-later",
            "licenseDeclared": "AGPL-3.0-or-later",
            "copyrightText": "Copyright (C) 2026 Stratos (strmt7)",
            "supplier": "Person: Stratos (strmt7)",
            "externalRefs": [{
                "referenceCategory": "PACKAGE-MANAGER",
                "referenceType": "purl",
                "referenceLocator":
                    f"pkg:github/strmt7/FlitzSound@v{args.version}",
            }],
            "comment":
                "Tier A codec/CLI/library. The core is dependency-free "
                "C++20; no third-party runtime components are shipped "
                "in these artifacts. Corresponding source: "
                f"flitzsound-{args.version}-source.tar.gz on the same "
                "release (AGPL-3.0-or-later).",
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
            "relatedSpdxElement": f["SPDXID"],
        } for f in files],
    }
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(doc, indent=2, sort_keys=False) + "\n",
                        encoding="utf-8")
    print(f"{sha256(args.out)}  {args.out.name}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

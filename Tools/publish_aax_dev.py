#!/usr/bin/env python3
"""Check and describe an unsigned AAX development pre-release.

The pre-release carries the two CI-built AAX-UNSIGNED-DEVELOPMENT packages of
an already published version. Nothing here signs, approves or changes that
version's release: the packages must say they are unsigned, not approved and
not accepted by a normal host, and they must come from the exact source of the
published tag.

  verify --dir DIR --version V --source-sha SHA   -> prints the two zip paths
  notes  --version V --source-sha SHA            -> prints the release notes
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
import zipfile
from pathlib import Path

PLATFORMS = ("windows", "macos")
VERSION_RE = re.compile(r"^\d+\.\d+\.\d+-beta\.\d+$")
SHA_RE = re.compile(r"^[0-9a-f]{40}$")
RECEIPT = "SpectralForge-Chimera-AAX-development.json"
REPO_URL = "https://github.com/raven-deadwire/SpectralForge-Chimera-Amp-Matrix"


class CheckError(Exception):
    pass


def tag_for(version: str) -> str:
    return f"v{version}-aax-dev"


def check_inputs(version: str, source_sha: str) -> None:
    if not VERSION_RE.match(version):
        raise CheckError(f"unexpected version: {version!r}")
    if not SHA_RE.match(source_sha):
        raise CheckError("source SHA must be 40 lowercase hex characters")


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def verify_package(zip_path: Path, platform: str, version: str, source_sha: str) -> None:
    sidecar = zip_path.with_name(zip_path.name + ".sha256")
    if not sidecar.is_file():
        raise CheckError(f"missing {sidecar.name}")
    try:
        fields = sidecar.read_text(encoding="utf-8").split()
    except UnicodeDecodeError as exc:
        raise CheckError(f"malformed {sidecar.name}") from exc
    if len(fields) != 2 or fields[1].lstrip("*") != zip_path.name:
        raise CheckError(f"malformed {sidecar.name}")
    if fields[0].lower() != sha256(zip_path):
        raise CheckError(f"checksum mismatch for {zip_path.name}")
    try:
        with zipfile.ZipFile(zip_path) as archive:
            content = archive.read(RECEIPT)
    except KeyError as exc:
        raise CheckError(f"{zip_path.name} has no {RECEIPT}") from exc
    except zipfile.BadZipFile as exc:
        raise CheckError(f"{zip_path.name} is not a readable zip") from exc
    try:
        receipt = json.loads(content.decode("utf-8"))
    except ValueError as exc:  # includes UnicodeDecodeError and JSONDecodeError
        raise CheckError(f"{zip_path.name} has a malformed {RECEIPT}") from exc
    if not isinstance(receipt, dict):
        raise CheckError(f"{zip_path.name} has a malformed {RECEIPT}")
    expected = {
        "schema": "spectralforge.chimera.aax-development.v1",
        "platform": platform,
        "version": version,
        "source_sha": source_sha,
        "pace_signed": False,
        "normal_host_accepted": False,
        "release_approved": False,
    }
    for key, value in expected.items():
        if receipt.get(key) != value:
            raise CheckError(f"{zip_path.name}: {key} is {receipt.get(key)!r}, expected {value!r}")


def verify(directory: Path, version: str, source_sha: str) -> list[Path]:
    check_inputs(version, source_sha)
    found = []
    for platform in PLATFORMS:
        name = f"SpectralForge-Chimera-{version}-{source_sha[:10]}-{platform}-AAX-UNSIGNED-DEVELOPMENT.zip"
        matches = sorted(directory.rglob(name))
        if len(matches) != 1:
            raise CheckError(f"expected exactly one {name}, found {len(matches)}")
        verify_package(matches[0], platform, version, source_sha)
        found.append(matches[0])
    return found


def notes(version: str, source_sha: str) -> str:
    check_inputs(version, source_sha)
    short = source_sha[:10]
    main = f"{REPO_URL}/releases/tag/v{version}"
    return f"""# SpectralForge Chimera {version} — AAX test build (unsigned, Pro Tools Developer only)

> **This is not a normal release and it does not load in ordinary (retail) Pro Tools.**
> The AAX plug-in here is **not PACE-signed**. Retail Pro Tools rejects unsigned
> AAX plug-ins; it loads only in **Pro Tools Developer**, which cannot save
> sessions. For everyday use install the VST3 / AU / Standalone from
> [v{version}]({main}).

Same source as v{version}: commit `{source_sha}`, built by the *AAX Native
Development* CI workflow. The beta expiry is the same as v{version}.

## Files

| File | Platform |
|---|---|
| `SpectralForge-Chimera-{version}-{short}-windows-AAX-UNSIGNED-DEVELOPMENT.zip` | Windows x64 |
| `SpectralForge-Chimera-{version}-{short}-macos-AAX-UNSIGNED-DEVELOPMENT.zip` | macOS Universal (arm64 + x86_64), macOS 12+ |

Each zip has a `.sha256` file next to it.

## Install (Pro Tools Developer only)

Close every host first. Python 3.9 or newer is required. Unzip, then run from
an administrator terminal in the unzipped folder (`sudo python3` on macOS):

```
python aax_native.py install --package . --acknowledge-developer-only
```

Remove with `python aax_native.py uninstall --platform windows --acknowledge-developer-only`
(`--platform macos` on a Mac). The installer only uses the fixed system AAX
folder and never replaces a bundle without its own development receipt.
Presets, personal IRs, projects, VST3 and AU are left alone. See `README.txt`.

## Checked and not checked

- CI: AAX contract, host-bypass, beta-lifecycle and gate tests passed, and
  install, same-build update and uninstall passed on both platforms.
- **Not done:** PACE signing or verification, Windows Authenticode, macOS
  Developer ID or notarization (the macOS bundle has only an ad-hoc seal),
  and **no Pro Tools of any kind has loaded this build**.
- This is not a release approval. A signed AAX for retail Pro Tools stays
  blocked until PACE signing is done on the owner's iLok machine.

---

**한국어 요약:** PACE 서명이 없는 AAX 테스트 빌드라서 **일반(상용) Pro Tools에서는
열리지 않고 Pro Tools Developer에서만** 열립니다(세션 저장 불가). 일반 사용은
[v{version}]({main})의 VST3/AU/Standalone을 쓰세요. 소스와 베타 만료일은
v{version}과 같습니다. 아직 어떤 Pro Tools에서도 로드 시험을 하지 않았습니다.
"""


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="command", required=True)
    v = sub.add_parser("verify")
    v.add_argument("--dir", required=True, type=Path)
    n = sub.add_parser("notes")
    for p in (v, n):
        p.add_argument("--version", required=True)
        p.add_argument("--source-sha", required=True)
    args = parser.parse_args(argv)
    try:
        if args.command == "verify":
            for path in verify(args.dir, args.version, args.source_sha):
                print(path)
        else:
            sys.stdout.write(notes(args.version, args.source_sha))
    except CheckError as exc:
        print(f"publish_aax_dev: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

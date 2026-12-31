#!/usr/bin/env python3
"""Stage an exact-commit Windows Setup, then transfer its verified bytes privately.

Uses the public release payload and Inno installation contract without creating
or replacing a beta release/tag. No private capture pack or research audio ships.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess

import package_release as release
import chimera_version
import check_ir_distribution

ROOT = Path(__file__).resolve().parents[1]
TRANSFER_PART_BYTES = 20 * 1024 * 1024
# The Studio artwork takes the portable ZIP to 344 MB, past the old 320 MiB
# ceiling. Keep each transfer small and the total bounded at 400 MiB.
TRANSFER_MAX_PARTS = 20


def write_transfer_parts(artifact: Path, output: Path, expected_sha256: str) -> list[dict]:
    """Split verified bytes within the exact capacity uploaded by the workflow.

    Both Setup and portable ZIP use this contract. Reject before writing when a
    file exceeds twenty 20 MiB parts; never leave a publishable truncated set.
    """
    expected_bytes = artifact.stat().st_size
    if expected_bytes <= 0 or expected_bytes > TRANSFER_MAX_PARTS * TRANSFER_PART_BYTES:
        raise RuntimeError(f"Candidate must fit 1..{TRANSFER_MAX_PARTS} transfer artifacts "
                           f"of at most {TRANSFER_PART_BYTES} bytes each "
                           f"(candidate has {expected_bytes} bytes)")
    output.mkdir(parents=True, exist_ok=False)
    records = []
    total_bytes = 0
    digest = hashlib.sha256()
    try:
        with artifact.open("rb") as stream:
            for index in range(1, TRANSFER_MAX_PARTS + 1):
                data = stream.read(TRANSFER_PART_BYTES)
                if not data:
                    break
                folder = output / f"part-{index}"
                folder.mkdir()
                path = folder / f"{artifact.name}.part{index}"
                path.write_bytes(data)
                records.append({"name": path.name, "bytes": path.stat().st_size,
                                "sha256": release.sha256(path)})
                digest.update(data)
                total_bytes += len(data)
            if stream.read(1):
                raise RuntimeError("Candidate grew beyond the configured transfer capacity")
        if total_bytes != expected_bytes or digest.hexdigest() != expected_sha256:
            raise RuntimeError("Candidate bytes changed after checksum verification")
    except Exception:
        # This directory was created by this call, so stale partial output
        # cannot be mistaken for a complete later candidate attempt.
        shutil.rmtree(output)
        raise
    return records


def revision() -> str:
    return subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()


def studio_instructions(destination: Path, version: dict) -> None:
    """Keep old public installation and expiry information out of the Studio preview."""
    summary = (f"SpectralForge Chimera {version['version']} | Windows x64 preview {version['build_id']}\n"
               f"Source commit: {version['source_sha']}\n\n"
               "Internal unsigned test build. Back up the existing plugin and sessions before use.\n"
               "Check SETTINGS for this build ID. See BETA_LIFECYCLE.txt for the exact expiry.\n"
               "Earlier public releases have their own deadlines. Check SETTINGS for this build.\n\n")
    guide = (ROOT / "docs/STUDIO_CANDIDATE_KO.md").read_text(encoding="utf-8")
    for name, body in (("INSTALLATION.md", guide),
                       ("WINDOWS_INSTALL.txt", guide),
                       ("OPEN_BETA_RELEASE_NOTES.md", "Studio preview | See INSTALLATION.md for the "
                        "changes to mixer controls and file IR levels.\n\n"
                        + (destination / "BETA_LIFECYCLE.txt").read_text(encoding="utf-8")),
                       ("UPDATES.md", "To roll back, close all hosts, uninstall this preview, "
                        "reinstall your previous build and reopen a backup of the project.\n\n"
                        + (destination / "BETA_LIFECYCLE.txt").read_text(encoding="utf-8"))):
        (destination / name).write_text(summary + body, encoding="utf-8", newline="\n")


def stage(*, studio: bool = False) -> None:
    check_ir_distribution.validate_source(ROOT)
    sha = revision()
    version = chimera_version.identity(ROOT, sha)
    chimera_version.validate_build(ROOT / "build", version)
    destination = ROOT / "installer-candidate/payload"
    destination.mkdir(parents=True, exist_ok=False)
    build = ROOT / "build"
    artifacts = build / "ChimeraAmpMatrix_artefacts/Release"
    for name in ("Standalone", "VST3"):
        release.copy(artifacts / name, destination / name)
    release.documents(destination, build, version=version)
    # release.documents supplies the same reviewed public documentation used by
    # the release packages; developer reference reports remain in CI/research.
    release.copy(ROOT / "Tools/validate_nam.py", destination / "ReferenceTools/validate_nam.py")
    release.copy(ROOT / "Tools/Trace-Chimera-Session.ps1", destination / "ReferenceTools/Trace-Chimera-Session.ps1")
    release.copy(build / "ChimeraRender_artefacts/Release/ChimeraRender.exe",
                 destination / "ReferenceTools/ChimeraRender.exe")
    obs = release.obs_filter(destination, build, sha, required=False)
    (destination / "README.txt").write_text(
        f"SpectralForge Chimera — Windows update preview {sha[:10]}\n"
        f"Source commit: {sha}\n\n"
        "Close Chimera and all DAWs, extract this package, then run Setup.\n"
        "Setup offers separate application and VST3 folders, and remembers the VST3 folder for repair.\n"
        "The standard VST3 folder is recommended; a custom folder must be scanned by your DAW.\n"
        "Use IR LIBRARY / OPEN IR or ADD FOLDER for your own WAV/AIFF files.\n"
        "User IRs and presets are kept across application updates and uninstall.\n"
        "This is an unsigned, separately verified preview; existing public beta assets are unchanged.\n"
        "SETTINGS shows this commit. Verification.txt identifies the original automated test evidence; it does not grant DAW/listening approval.\n",
        encoding="utf-8")
    (destination / "WINDOWS_INSTALL.txt").write_text(
        f"SpectralForge Chimera — Windows 업데이트 {sha[:10]} 설치 안내\n\n"
        "1. Studio One 등 DAW와 Chimera를 종료합니다.\n"
        "2. 받은 압축을 전체 해제하고 Setup.exe를 실행합니다.\n"
        "3. 앱 설치 경로와 설치할 구성 요소를 선택합니다.\n"
        "4. VST3 설치 경로를 선택합니다. 기본값은 C:\\Program Files\\Common Files\\VST3입니다.\n"
        "   사용자 지정 경로는 DAW의 플러그인 검색 경로에도 추가하세요.\n"
        "5. 설치 후 DAW에서 VST3를 재검색합니다. SETTINGS의 build 값을 확인하세요.\n"
        "6. 직접 보유한 WAV/AIFF는 IR LIBRARY의 OPEN IR / ADD FOLDER로 선택합니다.\n"
        "   이 배포본에는 개인 IR 팩이나 개발용 레퍼런스 오디오가 포함되지 않습니다.\n"
        "7. OBS Studio 필터를 같이 설치할지 묻는 항목이 있으면, OBS를 종료한 뒤 선택합니다.\n"
        "   OBS 오디오 소스의 필터 목록에 SpectralForge Chimera가 추가됩니다(OBS 31.1.2에서 시험).\n\n"
        "같은 Setup을 다시 실행하면 설치 경로를 기억하고 구성 파일을 복구합니다.\n"
        "기존 사용자 IR을 덮어쓰지 않으며 앱 제거 후에도 개인 IR과 프리셋은 보존합니다.\n"
        "VST3 폴더를 변경하면 이전 설치 경로의 제품 바이너리만 정리합니다.\n"
        "코드서명 전 테스트 설치 파일입니다. SHA256과 동봉된 검사 결과를 확인하세요.\n",
        encoding="utf-8")
    if studio:
        if obs:
            raise RuntimeError("Unexpected OBS bundle in Studio preview")
        studio_instructions(destination, version)
    release.verify_stage(destination, ["Standalone/SpectralForge Chimera.exe", "MANUAL.html",
        "Verification.txt", "VST3/SpectralForge Chimera.vst3/Contents/x86_64-win/SpectralForge Chimera.vst3"], version=version)
    path = destination / "payload-manifest.json"
    manifest = json.loads(path.read_text(encoding="utf-8"))
    manifest.update(run_id=os.environ.get("GITHUB_RUN_ID"), obs_filter_bundled=obs,
                    published_release=False, publisher_signed=False, personal_ir_audio_bundled=False)
    path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    print(json.dumps({"stage": str(destination), "source_sha": sha, "build_id": sha[:10]}))


def transfer() -> None:
    sha = revision()
    artifact = ROOT / "installer-candidate" / f"SpectralForge-Chimera-update-{sha[:10]}-win64-Setup.exe"
    checksum = artifact.with_name(artifact.name + ".sha256.txt")
    digest = release.sha256(artifact)
    if checksum.read_text(encoding="utf-8-sig").split()[0] != digest:
        raise RuntimeError("Installer checksum differs after verification")
    evidence = ROOT / "build/candidate-installer-verification"
    receipt = json.loads((evidence / "InstallerVerification.json").read_text(encoding="utf-8-sig"))
    chimera_version.validate_manifest(receipt, chimera_version.identity(ROOT, sha))
    if not receipt["success"] or receipt["source_sha"] != sha or receipt["installer_sha256"] != digest:
        raise RuntimeError("Installer verification does not match this exact source/binary")
    output = ROOT / "installer-transfer"
    records = write_transfer_parts(artifact, output, digest)
    metadata = output / "metadata"
    metadata.mkdir(parents=True)
    manifest = {"source_sha": sha, "run_id": os.environ.get("GITHUB_RUN_ID"), "filename": artifact.name,
                "bytes": sum(part["bytes"] for part in records), "sha256": digest, "parts": records, "publisher_signed": False,
                "published_release": False, "installer_verification": receipt}
    (metadata / "installer-parts-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    for path in (checksum, evidence / "InstallerVerification.txt", evidence / "InstallerVerification.json",
                 ROOT / "installer-candidate/payload/payload-manifest.json",
                 ROOT / "installer-candidate/payload/WINDOWS_INSTALL.txt",
                 ROOT / "build/candidate-installer-security/WindowsSecurity.txt"):
        shutil.copy2(path, metadata / path.name)
    print(json.dumps({"installer": artifact.name, "source_sha": sha, "sha256": digest, "parts": len(records)}))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("operation", choices=("stage", "transfer"))
    args = parser.parse_args()
    if args.operation == "stage":
        stage(studio=os.environ.get("CHIMERA_STUDIO_PREVIEW") == "1")
    else:
        transfer()

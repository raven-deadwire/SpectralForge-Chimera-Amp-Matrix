#!/usr/bin/env python3
"""Build Chimera's native practice probe and publish one verified set of screenshots."""
import argparse
from datetime import datetime, timezone
from fnmatch import fnmatchcase
import hashlib
import json
import math
import os
from pathlib import Path
import platform
import subprocess
import sys
import tempfile

from PIL import Image
from chimera_version import identity, validate_build

ROOT = Path(__file__).resolve().parents[1]
TARGET = "ChimeraEditorSnapshotProbe"
# A changed recipe requires a deliberate review of the manual pins and text.
RECIPES = {
    "dual": {
        "mode": "DUAL", "page": "HEAD", "type": "BLEND", "blend": 0.5,
        "rig1": "Twinstone", "rig2": "Weald 50", "width": 1180, "height": 780,
    },
    "cabinet-library": {
        "mode": "DUAL", "rig": 1, "search": "V30", "filter": "Factory",
        "filename": "Engl Celestion V30 SM57 center-01.wav", "loadEnabled": True,
        "loadedSource": 1, "width": 1000, "height": 672,
    },
    "dynamics": {
        "mode": "CLASSIC", "page": "MULTIBAND", "bands": 4, "band": 2,
        "thresholdDb": -24.0, "ratio": 3.0, "width": 1180, "height": 780,
    },
}


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def git(*args, root=ROOT):
    return subprocess.check_output(["git", "-C", str(root), *args])


def capture_inputs(root=ROOT, paths=None):
    # A working-tree patch has the same HEAD as its parent. Fingerprint local
    # build inputs so that SHA alone cannot imply a pristine product build.
    paths = paths or ["CMakeLists.txt", "cmake", "Source", "Shared", "Tests", "Assets",
             "VERSION", "RELEASE_CHANNEL", "Validation", "Tools/beta_lifecycle.py",
             "Tools/chimera_version.py", "Tools/capture_manual_practice.py", "docs/MANUAL.html"]
    tracked = git("diff", "--name-only", "--no-renames", "-z", "HEAD", "--", *paths, root=root)
    added = git("ls-files", "--others", "--exclude-standard", "-z", "--", *paths, root=root)
    names = sorted(set(os.fsdecode(p) for p in (tracked + added).split(b"\0") if p))
    return {name: sha256(root / name) if (root / name).is_file() else None for name in names}


def check_capture_ui_inputs(root, recorded_inputs):
    # A documentation edit after capture is normal. Compare only the native
    # controls and artwork used in these three views when HEAD is unchanged.
    patterns = (
        "Source/PluginEditor.*", "Source/SignalPath*.h", "Source/AmpHead*.h",
        "Source/AmpSelector.h", "Source/AmpCatalog.h", "Source/CabHeadView.h",
        "Source/IRBrowserPanel.h", "Source/IRCollection.h", "Source/IRMetadata.h",
        "Source/MicrophoneCatalog.h", "Source/CapturedCabArt.h", "Source/CabArtwork.h",
        "Source/CommonDynamicsPanel.h", "Source/DynamicsSpectrumPanel.h",
        "Assets/Artwork/HeadShells/head-shell-31.png", "Assets/Artwork/HeadShells/head-shell-36.png",
        "Assets/Artwork/atwinstone.png", "Assets/Artwork/aweald.png",
        "Assets/Artwork/Cab/cab-guitar-412.png", "Assets/Artwork/chimera-wordmark.png",
    )
    recorded = {name: digest for name, digest in recorded_inputs.items()
                if any(fnmatchcase(name, pattern) for pattern in patterns)}
    if recorded != capture_inputs(root, patterns):
        raise ValueError("Practice screen controls or artwork differ from the captured working tree")


def verify_screens(stage, state):
    screens = state["screens"]
    if set(screens) != set(RECIPES):
        raise ValueError(f"unexpected native screen keys: {list(screens)}")
    results = {}
    for key, expected in RECIPES.items():
        values = screens[key]
        path = stage / f"{key}.png"
        for name, value in {**expected, "file": path.name}.items():
            actual = values.get(name)
            if isinstance(value, float):
                # APVTS normalization can round-trip a continuous UI target a
                # few float32 ULPs away. Retain the exact native readback.
                matches = type(actual) in (float, int) and math.isclose(
                    actual, value, rel_tol=0.0, abs_tol=0.0001)
            else:
                matches = type(actual) is type(value) and actual == value
            if not matches:
                raise ValueError(f"{key}.{name}: expected {value!r}, got {actual!r}")
        with Image.open(path) as icon:
            if icon.format != "PNG" or icon.size != (expected["width"], expected["height"]):
                raise ValueError(f"{path.name}: expected the native PNG at the recorded size")
            icon.verify()  # Includes chunk CRC errors.
        with Image.open(path) as icon:
            icon.load()
            if all(low == high for low, high in icon.convert("RGB").getextrema()):
                raise ValueError(f"{path.name}: uniform screenshot")
        results[key] = {
            "file": path.name, "width": expected["width"], "height": expected["height"],
            "sha256": sha256(path), "conditions": values,
        }
    if len({entry["sha256"] for entry in results.values()}) != len(results):
        raise ValueError("duplicate capture bytes")
    return results


def collect(args):
    out = args.out.resolve()
    if out.exists():
        raise FileExistsError(f"choose a new output directory: {out}")
    build = args.build_dir.resolve(strict=True)
    cache = {}
    for line in (build / "CMakeCache.txt").read_text(encoding="utf-8").splitlines():
        if line and line[0] not in "#/" and ":" in line and "=" in line:
            key, value = line.split("=", 1)
            cache[key.split(":", 1)[0]] = value
    if Path(cache["CMAKE_HOME_DIRECTORY"]).resolve() != ROOT:
        raise ValueError("CMake cache belongs to another source tree")
    if not cache.get("CMAKE_CONFIGURATION_TYPES") and cache.get("CMAKE_BUILD_TYPE") != args.config:
        raise ValueError(f"configured CMAKE_BUILD_TYPE differs from --config {args.config}")
    expected_identity = identity(ROOT)
    source_sha = expected_identity["source_sha"]
    if args.source_sha and args.source_sha.lower() != source_sha:
        raise ValueError(f"checkout HEAD {source_sha} differs from --source-sha")
    inputs = capture_inputs()
    subprocess.run(["cmake", "--build", str(build), "--config", args.config,
                    "--target", TARGET], cwd=ROOT, check=True)
    validate_build(build, expected_identity)
    probe = build / f"{TARGET}_artefacts" / args.config / (TARGET + (".exe" if os.name == "nt" else ""))
    probe_hash = sha256(probe)
    out.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".chimera-capture-", dir=out.parent) as work:
        stage = Path(work) / "captures"
        stage.mkdir()
        env = os.environ.copy()
        if sys.platform.startswith("linux"):
            for key in ("XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_CACHE_HOME"):
                directory = Path(work) / key
                directory.mkdir()
                env[key] = str(directory)
        subprocess.run([str(probe), "--manual-practice", str(stage)], env=env,
                       cwd=ROOT, check=True, timeout=120)
        state_path = stage / "capture-state.json"
        state = json.loads(state_path.read_text(encoding="utf-8-sig"))
        if (state["source_sha"] != source_sha or state["revision"] != source_sha[:10]
                or state["version"] != expected_identity["version"]):
            raise ValueError("native probe, checkout and CMake identities do not agree")
        screens = verify_screens(stage, state)
        if (git("rev-parse", "HEAD").decode("ascii").strip() != source_sha or
                inputs != capture_inputs() or sha256(probe) != probe_hash):
            raise ValueError("capture inputs changed during the run")
        manifest = {
            "schema_version": 1, "status": "CAPTURED",
            "source_sha": source_sha, "version": state["version"], "revision": state["revision"],
            "platform": "macOS" if sys.platform == "darwin" else platform.system(),
            "os_release": platform.release(), "machine": platform.machine(),
            "captured_utc": datetime.now(timezone.utc).isoformat(),
            "build_config": args.config, "cmake_generator": cache["CMAKE_GENERATOR"],
            "qualification_only": cache.get("CHIMERA_BETA_QUALIFICATION_ONLY"),
            "local_build_inputs_sha256": inputs, "probe_sha256": probe_hash,
            "capture_state_sha256": sha256(state_path), "screens": screens,
        }
        (stage / "manifest.json").write_text(
            json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        stage.rename(out)
    print(out / "manifest.json")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True, help="configured CMake build directory")
    parser.add_argument("--out", type=Path, required=True, help="new directory for the complete set")
    parser.add_argument("--config", default="Release")
    parser.add_argument("--source-sha", help="require this full checkout SHA (default: current HEAD)")
    args = parser.parse_args()
    try:
        collect(args)
    except (OSError, KeyError, ValueError, subprocess.SubprocessError) as exc:
        parser.exit(1, f"capture failed: {exc}\n")


if __name__ == "__main__":
    main()

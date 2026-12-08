#!/usr/bin/env python3
"""Write a staged MANUAL.html using three completed native captures (requires Pillow with WebP)."""
import argparse
import base64
import hashlib
import io
import json
from pathlib import Path
import re
import tempfile

from PIL import Image
from capture_manual_practice import check_capture_ui_inputs, verify_screens
from chimera_version import identity


SCREEN_KEYS = ("dual", "cabinet-library", "dynamics")
ROOT = Path(__file__).resolve().parents[1]


def encode_screen(captures, key, record):
    if record["file"] != key + ".png" or not record["conditions"]:
        raise ValueError(f"{key}: missing capture conditions or unexpected filename")
    data = (captures / record["file"]).read_bytes()
    if hashlib.sha256(data).hexdigest() != record["sha256"]:
        raise ValueError(f"{key}: native PNG hash differs from the manifest")
    with Image.open(io.BytesIO(data)) as image:
        if image.format != "PNG" or image.size != (record["width"], record["height"]):
            raise ValueError(f"{key}: native PNG format or dimensions differ")
        if image.mode not in ("RGB", "RGBA"):
            raise ValueError(f"{key}: unexpected native image mode {image.mode}")
        image.load()
        if image.mode == "RGBA" and image.getchannel("A").getextrema() == (255, 255):
            image = image.convert("RGB")
        webp = io.BytesIO()
        image.save(webp, format="WEBP", lossless=True, method=4, exact=True)
        with Image.open(io.BytesIO(webp.getvalue())) as check:
            if check.convert(image.mode).tobytes() != image.tobytes():
                raise ValueError(f"{key}: WebP encoding changed native pixels")
        uri = "data:image/webp;base64," + base64.b64encode(webp.getvalue()).decode("ascii")
        return uri, image.width, image.height


def make_manual(manual, captures, output):
    if manual.resolve() == output.resolve():
        raise ValueError("Choose a different --output for the staged manual")
    expected = identity(manual.resolve().parent.parent)
    manifest = json.loads((captures / "manifest.json").read_text(encoding="utf-8"))
    if manifest["status"] != "CAPTURED" or manifest["schema_version"] != 1:
        raise ValueError("Expected a completed version-1 capture manifest")
    for field in ("source_sha", "version"):
        if manifest[field] != expected[field]:
            raise ValueError(f"Capture {field} differs from the manual checkout")
    check_capture_ui_inputs(manual.resolve().parent.parent, manifest["local_build_inputs_sha256"])
    if manifest["platform"] not in ("Linux", "macOS", "Windows"):
        raise ValueError("Unknown capture platform")
    state_bytes = (captures / "capture-state.json").read_bytes()
    if hashlib.sha256(state_bytes).hexdigest() != manifest["capture_state_sha256"]:
        raise ValueError("Native capture-state hash differs from the manifest")
    state = json.loads(state_bytes.decode("utf-8-sig"))
    if any(state[k] != manifest[k] for k in ("source_sha", "version", "revision")):
        raise ValueError("Native capture identity differs from the manifest")
    screens = verify_screens(captures, state)
    if screens != manifest["screens"] or set(screens) != set(SCREEN_KEYS):
        raise ValueError("Recorded captures or conditions differ from the verified screens")
    source = manual.read_bytes().decode("utf-8")
    if "function screenCaption(capture,t,lang)" not in source:
        raise ValueError("Apply the practice-screen manual patch before updating the captures")
    matches = list(re.finditer(r"^const INLINE_SCREENS=(\[.*?\]);\r?$", source, re.MULTILINE))
    if len(matches) != 1:
        raise ValueError("Expected one INLINE_SCREENS array")
    match = matches[0]
    rows = json.loads(match[1])
    for key in SCREEN_KEYS:
        matches_for_key = [row for row in rows if row[2] == key]
        if len(matches_for_key) != 1 or len(matches_for_key[0]) not in (12, 13):
            raise ValueError(f"Expected one compatible manual row for {key}")
        row = matches_for_key[0]
        uri, width, height = encode_screen(captures, key, screens[key])
        row[9:13] = [uri, width, height, {
            "version": manifest["version"], "platform": manifest["platform"],
            "source_sha": manifest["source_sha"], "png_sha256": screens[key]["sha256"],
        }]
    updated = json.dumps(rows, ensure_ascii=False, separators=(",", ":"))
    result = source[:match.start(1)] + updated + source[match.end(1):]
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=output.parent, delete=False) as tmp:
        pending = Path(tmp.name)
        try:
            tmp.write(result.encode("utf-8"))
            tmp.close()
            pending.replace(output)
        finally:
            pending.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manual", type=Path, default=ROOT / "docs" / "MANUAL.html")
    parser.add_argument("--captures", type=Path, required=True, help="Completed capture directory")
    parser.add_argument("--output", type=Path, required=True, help="Staged HTML file")
    args = parser.parse_args()
    try:
        make_manual(args.manual, args.captures, args.output)
    except (KeyError, ValueError, OSError) as exc:
        parser.exit(1, f"Manual update failed: {exc}\n")


if __name__ == "__main__":
    main()

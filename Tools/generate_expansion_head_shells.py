#!/usr/bin/env python3
"""Build the six appended head shells (models 31-36) from photographic material.

Each shell is one of the owner-supplied photographic shells of models 26-29
with its covering, grille cloth, control plate and piping given a new colour.
Light, shadow and surface texture come from the photograph: a region's new
colour is multiplied by the photograph's brightness relative to that region's
median. The silhouette (alpha) is the donor's, unchanged, so the donor's
control frame, plate and baseline in Source/AmpHeadShellMetadata.h apply.

The same method as Tools/generate_pre_pedal_photo_materials.py, for heads.
Requires numpy and Pillow. Deterministic. Run from anywhere:
  python3 Tools/generate_expansion_head_shells.py [--preview sheet.png]
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
SHELLS = ROOT / 'Assets/Artwork/HeadShells'
ART = ROOT / 'Assets/Artwork'
W, H = 1672, 941
LUMA = np.array([.2126, .7152, .0722], np.float32)

# Donor geometry: the reviewed plate rectangle (Tests/CabHeadAppearanceTests.h)
# and the inner edge of the piping frame (left x, top y, right x), measured on
# the donor.
DONORS = {
    26: {'plate': (100, 588, 1472, 198), 'frame': (97, 237, 1575)},
    27: {'plate': (118, 576, 1436, 190), 'frame': (115, 219, 1557)},
    28: {'plate': (116, 574, 1442, 206), 'frame': (113, 221, 1560)},
    29: {'plate': (104, 584, 1464, 190), 'frame': (99, 235, 1573)},
}

# Colours are the new median colour of each region. None keeps the photograph.
MODELS = [
    {'index': 31, 'name': 'Twinstone', 'surface': 'atwinstone', 'donor': 29,
     'tolex': None, 'grille': (58, 60, 64), 'plate': (30, 31, 34), 'piping': (222, 220, 212)},
    {'index': 32, 'name': 'Sovereign 20', 'surface': 'asovereign', 'donor': 27,
     'tolex': (118, 158, 140), 'grille': (176, 160, 120), 'plate': (222, 212, 184), 'piping': (236, 230, 212)},
    {'index': 33, 'name': 'Railspike', 'surface': 'arailspike', 'donor': 28,
     'tolex': (88, 52, 30), 'grille': None, 'plate': (34, 33, 32), 'piping': (150, 112, 70), 'wood': True},
    {'index': 34, 'name': 'Skybolt', 'surface': 'askybolt', 'donor': 26,
     'tolex': (62, 80, 104), 'grille': (150, 168, 184), 'plate': None, 'piping': (214, 220, 226)},
    {'index': 35, 'name': 'Atelier 100', 'surface': 'aatelier', 'donor': 28,
     'tolex': None, 'grille': None, 'plate': (176, 180, 186), 'piping': (196, 200, 206)},
    {'index': 36, 'name': 'Weald 50', 'surface': 'aweald', 'donor': 27,
     'tolex': (104, 30, 34), 'grille': (150, 122, 78), 'plate': (226, 218, 196), 'piping': (232, 222, 190)},
]
# Contrast kept from the photograph, per region.
GAMMA = {'tolex': .5, 'grille': .55, 'plate': .9, 'piping': .7}
# Alpha bounds of the donors as Source/AmpHeadShellMetadata.h holds them.
BOUNDS = {26: (43, 85, 1586, 796), 27: (49, 68, 1574, 808), 28: (48, 74, 1577, 810), 29: (42, 72, 1589, 812)}


def soft(mask, radius=1.2):
    image = Image.fromarray((np.clip(mask, 0, 1) * 255).astype(np.uint8))
    return np.asarray(image.filter(ImageFilter.GaussianBlur(radius)), np.float32) / 255


def blurred(values, radius):
    image = Image.fromarray(np.clip(values, 0, 255).astype(np.uint8))
    return np.asarray(image.filter(ImageFilter.GaussianBlur(radius)), np.float32)


def rounded(x0, y0, x1, y1, r):
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    qx = np.abs(xx - (x0 + x1) / 2) - ((x1 - x0) / 2 - r)
    qy = np.abs(yy - (y0 + y1) / 2) - ((y1 - y0) / 2 - r)
    return (np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r) < 0


def regions(rgb, alpha, donor):
    """Masks for covering, grille, plate and piping, from the donor's geometry."""
    luma = rgb @ LUMA
    chroma = rgb.max(-1) - rgb.min(-1)
    px, py, pw, ph = DONORS[donor]['plate']
    fx, fy, right = DONORS[donor]['frame']
    width = (alpha > 128).sum(1)
    rows = np.where(width > .8 * width.max())[0]
    top, bottom = int(rows[0]), int(rows[-1])
    low = py + ph + 4
    inside = rounded(fx, fy, right, low, 10)                  # everything within the piping frame
    outer = rounded(fx - 12, fy - 12, right + 12, low + 12, 20)
    ring = outer & ~rounded(fx + 3, fy + 3, right - 3, low - 4, 8)
    yy, xx = np.mgrid[0:H, 0:W]
    plate = inside & (yy >= py - 2)
    grille = inside & (yy < py - 12)
    divider = inside & ~plate & ~grille
    bright = (luma > 84) | (chroma > 46)
    piping = (ring | divider) & bright
    body = (alpha > 0) & (yy >= top) & (yy <= bottom)
    # Handle brackets are bright neutral metal above and just below the roof line.
    metal = (luma > 96) & (chroma < 40) & (alpha > 128)
    metal[top + 30:] = False
    bracket = soft(metal, 5) > .02
    tolex = body & ~outer & ~bracket
    corner = tolex & bright                                   # piping ticks at the corners
    tolex &= ~corner
    return {'tolex': tolex, 'grille': grille, 'plate': plate & ~piping, 'piping': piping | corner}


def recolour(rgb, mask, colour, gamma, wood=False, seed=0):
    luma = rgb @ LUMA
    reference = max(float(np.median(luma[mask])), 6.)
    if wood:
        # Stained wood: keep the photograph's broad light and shadow, replace the
        # pebbled texture with a horizontal grain.
        rng = np.random.default_rng(seed)
        grain = blurred(128 + rng.normal(0, 1, (H, W // 24 + 2)).repeat(24, 1)[:, :W] * 40, 1.1) / 128 - 1
        band = rng.normal(0, 1, (H // 9 + 2, 1)).repeat(9, 0)[:H].repeat(W, 1)
        local = np.power(np.maximum(blurred(luma, 7), 1) / reference, .55) * (1 + .16 * grain + .10 * band)
    else:
        local = np.power(np.maximum(luma, 1) / reference, gamma)
    tone = np.clip(local, 0, 2.6)[..., None] * np.array(colour, np.float32)
    # Strong highlights stay the colour of the light, not of the pigment.
    spec = np.clip((np.maximum(luma, 1) / reference - 1.9) / 1.6, 0, 1)[..., None] * .35
    tone = tone * (1 - spec) + np.minimum(luma * 1.6, 255)[..., None] * spec
    return np.clip(tone, 0, 255)


def shell(m):
    with Image.open(SHELLS / f"head-shell-{m['donor']}.png") as im:
        assert im.mode == 'RGBA' and im.size == (W, H), (m['donor'], im.mode, im.size)
        source = np.asarray(im, np.float32)
    rgb, alpha = source[..., :3], source[..., 3]
    masks = regions(rgb, alpha, m['donor'])
    luma = rgb @ LUMA
    out = rgb.copy()
    for key in ('tolex', 'grille', 'plate', 'piping'):
        colour = m.get(key)
        if colour is None:
            continue
        # A light colour laid on a dark photograph needs its contrast lowered.
        dark_source = float(np.median(luma[masks[key]])) < 70
        light_target = float(np.array(colour, np.float32) @ LUMA) > 110
        gamma = GAMMA[key] * (.62 if dark_source and light_target else .7 if light_target and key == 'plate' else 1.)
        painted = recolour(rgb, masks[key], colour, gamma, wood=bool(m.get('wood')) and key == 'tolex', seed=m['index'])
        a = soft(masks[key])[..., None]
        out = out * (1 - a) + painted * a
    return Image.fromarray(np.dstack([np.clip(out, 0, 255), alpha]).astype(np.uint8), 'RGBA')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--preview', type=Path)
    opts = parser.parse_args()
    provenance_path = SHELLS / 'provenance.json'
    provenance = json.loads(provenance_path.read_text())
    first = MODELS[0]['index']
    provenance['assets'] = [a for a in provenance['assets'] if a['modelIndex'] < first]
    images = []
    for m in MODELS:
        img = shell(m)
        images.append(img)
        path = SHELLS / f"head-shell-{m['index']}.png"
        img.save(path, optimize=True)
        bounds = BOUNDS[m['donor']]
        fascia = img.crop((bounds[0], bounds[1], bounds[0] + bounds[2], bounds[1] + bounds[3]))
        fascia = fascia.resize((960, round(960 * fascia.height / fascia.width)), Image.LANCZOS)
        fascia.save(ART / f"{m['surface']}.png", optimize=True)
        donor = SHELLS / f"head-shell-{m['donor']}.png"
        data = path.read_bytes()
        print(f"{m['index']} {m['name']}: donor {m['donor']}, alpha bounds {bounds}")
        provenance['assets'].append({
            'modelIndex': m['index'], 'modelName': m['name'], 'catalogStatus': 'active',
            'asset': f"Assets/Artwork/HeadShells/head-shell-{m['index']}.png",
            'identityReference': f"Assets/Artwork/{m['surface']}.png",
            'sha256': hashlib.sha256(data).hexdigest(), 'byteLength': len(data),
            'pixelSize': [W, H], 'pixelMode': 'RGBA', 'alphaBounds': list(bounds),
            'runtimeMetadataIndex': m['index'],
            'generation': {'tool': 'Tools/generate_expansion_head_shells.py',
                           'instructionRecord': {'kind': 'photographic_material_derivation',
                                                 'text': "Recoloured from an owner-supplied photographic shell: covering, grille cloth, control plate and piping take new colours while light, shadow and texture stay the photograph's. The silhouette is the donor's. Blank control plate, no manufacturer logo or trade dress."},
                           'donor': {'asset': f"Assets/Artwork/HeadShells/head-shell-{m['donor']}.png",
                                     'modelIndex': m['donor'],
                                     'sha256': hashlib.sha256(donor.read_bytes()).hexdigest()}},
            'postGenerationProcessing': 'None. The script writes the production PNG directly.'})
    provenance['assetCount'] = len(provenance['assets'])
    provenance['activeCatalogCount'] = len(provenance['assets']) - 1
    provenance_path.write_text(json.dumps(provenance, indent=2, ensure_ascii=False) + '\n')
    if opts.preview:
        sheet = Image.new('RGB', (W * 3 // 2, H), (86, 88, 94))
        for i, img in enumerate(images):
            small = img.resize((W // 2, H // 2), Image.LANCZOS)
            sheet.paste(small, ((i % 3) * (W // 2), (i // 3) * (H // 2)), small)
        sheet.save(opts.preview)


if __name__ == '__main__':
    main()

#!/usr/bin/env python3
"""Rendered head shells for the six appended heads (models 31-36).

These are rendered here, not photographed and not AI-generated: every part
(covering grain, grille cloth, brushed plate, piping, handle, feet) is a height
and colour layer built from seeded noise and simple shapes, then lit once with
a directional light, cast shadows and ambient occlusion so the shells sit
beside the photographic shells 00-30.
Each image is an original Chimera enclosure with a blank control plate and no
manufacturer logo or trade dress; live knobs and labels stay JUCE controls.

The script writes the shells, the selector fascias and the provenance entries,
and prints the rows for Source/AmpHeadShellMetadata.h and the plate fixtures
for Tests/CabHeadAppearanceTests.h. It is deterministic: the same script gives
the same bytes.
Run: python3 Tools/generate_expansion_head_shells.py
"""
from pathlib import Path
import hashlib
import json
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
SHELLS = ROOT / 'Assets/Artwork/HeadShells'
ART = ROOT / 'Assets/Artwork'
W, H, S = 1672, 941, 2  # S: supersampling of the shape masks

MODELS = [
    dict(index=31, name='Twinstone', surface='atwinstone', seed=3101, body=(52, 150, 1620, 836), radius=44,
         shell='tolex', tolex=(24, 24, 26), piping=(196, 198, 200), grille='sparkle', cloth=(58, 60, 64), thread=(168, 172, 178),
         plate=(46, 48, 52), plate_gloss=.5, split=.60, corners=False, strap=(20, 20, 22)),
    dict(index=32, name='Sovereign 20', surface='asovereign', seed=3202, body=(86, 170, 1586, 836), radius=58,
         shell='tolex', tolex=(104, 128, 112), piping=(232, 224, 200), grille='basket', cloth=(176, 158, 118), thread=(214, 198, 160),
         plate=(226, 218, 196), plate_gloss=.35, split=.62, corners=False, strap=(96, 66, 40)),
    dict(index=33, name='Railspike', surface='arailspike', seed=3303, body=(96, 190, 1576, 836), radius=22,
         shell='wood', tolex=(96, 58, 32), piping=(40, 28, 18), grille='mesh', cloth=(22, 22, 24), thread=(70, 70, 74),
         plate=(34, 34, 36), plate_gloss=.6, split=.52, corners=False, strap=(52, 34, 22)),
    dict(index=34, name='Skybolt', surface='askybolt', seed=3404, body=(60, 160, 1612, 836), radius=40,
         shell='tolex', tolex=(62, 66, 72), piping=(236, 236, 232), grille='stripe', cloth=(120, 132, 146), thread=(200, 208, 218),
         plate=(188, 190, 192), plate_gloss=.8, split=.66, corners=False, strap=(30, 30, 32)),
    dict(index=35, name='Atelier 100', surface='aatelier', seed=3505, body=(44, 140, 1628, 836), radius=30,
         shell='tolex', tolex=(18, 18, 19), piping=(120, 122, 126), grille='mesh', cloth=(14, 14, 15), thread=(64, 66, 70),
         plate=(150, 154, 158), plate_gloss=.9, split=.58, corners=True, strap=(16, 16, 17)),
    dict(index=36, name='Weald 50', surface='aweald', seed=3606, body=(70, 156, 1602, 836), radius=38,
         shell='tolex', tolex=(74, 22, 28), piping=(214, 190, 120), grille='basket', cloth=(122, 96, 60), thread=(172, 144, 96),
         plate=(232, 226, 208), plate_gloss=.4, split=.60, corners=True, strap=(34, 14, 16)),
]


def mask(draw_fn):
    """Antialiased float mask from a PIL drawing at S times the size."""
    image = Image.new('L', (W * S, H * S), 0)
    draw_fn(ImageDraw.Draw(image))
    return np.asarray(image.resize((W, H), Image.LANCZOS), dtype=np.float32) / 255.


def rounded(box, radius):
    return mask(lambda d: d.rounded_rectangle([v * S for v in box], radius * S, fill=255))


def blur(a, radius):
    image = Image.fromarray(np.clip(a * 255, 0, 255).astype(np.uint8), 'L').filter(ImageFilter.GaussianBlur(radius))
    return np.asarray(image, dtype=np.float32) / 255.


def noise(rng, radius, shape=(H, W)):
    n = rng.random(shape, dtype=np.float32)
    if radius > 0:
        n = blur(n, radius)
    n -= n.mean()
    return n / (np.abs(n).max() + 1e-6)


def over(canvas, alpha, colour, a):
    """Composite colour (H,W,3 or 3-tuple) with coverage a onto the RGBA float canvas."""
    colour = np.asarray(colour, dtype=np.float32)
    if colour.ndim == 1:
        colour = np.broadcast_to(colour, (H, W, 3))
    a3 = a[..., None]
    canvas[:] = colour * a3 + canvas * (1 - a3)
    alpha[:] = a + alpha * (1 - a)


def tolex_texture(rng, base):
    # Pebbled grain: two scales of blurred noise, lit from above by an emboss.
    grain = .65 * noise(rng, 1.3) + .35 * noise(rng, 3.2)
    lit = np.roll(grain, 1, axis=0) - np.roll(grain, -1, axis=0)
    shade = 1 + .22 * grain + .55 * lit
    return np.asarray(base, dtype=np.float32)[None, None, :] * shade[..., None]


def wood_texture(rng, base):
    # Long horizontal figure: noise stretched along x, with a few darker bands.
    rows = rng.random((H, W // 48 + 2), dtype=np.float32)
    streak = np.asarray(Image.fromarray((rows * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC), dtype=np.float32) / 255.
    streak = blur(streak, 1.1) - .5
    y = np.arange(H, dtype=np.float32)[:, None]
    band = .5 + .5 * np.sin(y / 9.5 + 6 * blur(rng.random((H, W), dtype=np.float32), 22))
    shade = 1 + .5 * streak + .16 * (band - .5)
    return np.asarray(base, dtype=np.float32)[None, None, :] * shade[..., None]


def cloth_texture(rng, m):
    y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    cloth, thread = (np.asarray(m[k], dtype=np.float32) for k in ('cloth', 'thread'))
    fine = noise(rng, .6)
    if m['grille'] == 'basket':
        period = 11.
        warp = (np.sin(2 * np.pi * x / period) > 0) ^ (np.sin(2 * np.pi * y / period) > 0)
        ridge = .5 + .5 * np.where(warp, np.sin(2 * np.pi * y / (period / 2)), np.sin(2 * np.pi * x / (period / 2)))
        t = .25 + .55 * ridge
    elif m['grille'] == 'stripe':
        row = np.sin(2 * np.pi * y / 13.) > .25
        dash = np.sin(2 * np.pi * (x + 9 * np.floor(y / 13.)) / 18.) > -.3
        t = .16 + .7 * (row & dash) * (.6 + .4 * np.sin(2 * np.pi * x / 4.5))
    elif m['grille'] == 'sparkle':
        weave = .5 + .25 * np.sin(2 * np.pi * x / 5.) + .25 * np.sin(2 * np.pi * y / 5.)
        speck = (rng.random((H, W), dtype=np.float32) > .93).astype(np.float32)
        t = .22 * weave + .8 * blur(speck, .7)
    else:  # mesh: staggered round perforations in dark sheet metal
        px, py = 13., 11.
        ox = x + (np.floor(y / py) % 2) * px / 2
        dx, dy = (ox % px) - px / 2, (y % py) - py / 2
        hole = np.clip((4.1 - np.sqrt(dx * dx + dy * dy)) / 1.2, 0, 1)
        t = .55 * (1 - hole) + .06 * hole
    t = np.clip(t + .08 * fine, 0, 1)
    return cloth[None, None, :] * (1 - t[..., None]) + thread[None, None, :] * t[..., None]


def plate_texture(rng, m, box):
    x0, y0, x1, y1 = box
    y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    rows = rng.random((H, W // 90 + 2), dtype=np.float32)
    brush = np.asarray(Image.fromarray((rows * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC), dtype=np.float32) / 255. - .5
    u = (x - x0) / max(1, x1 - x0)
    # Broad reflections of an overhead soft light, as on the photographed plates.
    sheen = .5 * np.cos(2 * np.pi * (u * 1.5 + .18)) + .3 * np.cos(2 * np.pi * (u * 3.1 + .4))
    v = (y - y0) / max(1, y1 - y0)
    shade = 1 + .07 * brush + m['plate_gloss'] * (.13 * sheen + .06 * (.5 - v))
    return np.asarray(m['plate'], dtype=np.float32)[None, None, :] * shade[..., None]


def sdf(box, radius):
    """Signed distance to a rounded rectangle, negative inside (pixels)."""
    x0, y0, x1, y1 = box
    y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    qx = np.abs(x - (x0 + x1) / 2) - ((x1 - x0) / 2 - radius)
    qy = np.abs(y - (y0 + y1) / 2) - ((y1 - y0) / 2 - radius)
    return np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - radius


def step(value, low, high):
    t = np.clip((value - low) / (high - low), 0, 1)
    return t * t * (3 - 2 * t)


class Scene:
    """Albedo, height, gloss and coverage layers, lit once at the end."""

    def __init__(self):
        self.albedo = np.zeros((H, W, 3), dtype=np.float32)
        self.height = np.zeros((H, W), dtype=np.float32)
        self.gloss = np.zeros((H, W), dtype=np.float32)
        self.shine = np.full((H, W), 20., dtype=np.float32)
        self.alpha = np.zeros((H, W), dtype=np.float32)
        self.extra = np.zeros((H, W), dtype=np.float32)   # view-independent sheen of brushed metal

    def put(self, cover, colour, height, gloss=.05, shine=20.):
        colour = np.asarray(colour, dtype=np.float32)
        if colour.ndim == 1:
            colour = np.broadcast_to(colour, (H, W, 3))
        c3 = cover[..., None]
        self.albedo = colour * c3 + self.albedo * (1 - c3)
        self.height = height * cover + self.height * (1 - cover)
        self.gloss = gloss * cover + self.gloss * (1 - cover)
        self.shine = shine * cover + self.shine * (1 - cover)
        self.extra = self.extra * (1 - cover)
        self.alpha = cover + self.alpha * (1 - cover)

    def render(self):
        h = self.height
        gy, gx = np.gradient(h)
        n = np.dstack([-gx, -gy, np.ones_like(h)])
        n /= np.linalg.norm(n, axis=2, keepdims=True)
        light = np.array([-.28, -.6, .75], dtype=np.float32)
        light /= np.linalg.norm(light)
        half = light + np.array([0, 0, 1], dtype=np.float32)
        half /= np.linalg.norm(half)
        diffuse = np.clip(n @ light, 0, 1) / light[2]            # 1 on a surface facing the viewer
        specular = np.clip(n @ half, 0, 1) ** self.shine * self.gloss
        # Cast shadows: march towards the light and compare heights.
        shadow = np.zeros_like(h)
        for k in range(2, 44, 2):
            occluder = np.roll(h, (int(round(k * .8)), int(round(k * .37))), axis=(0, 1))
            shadow = np.maximum(shadow, np.clip((occluder - h - k * .62) / 4., 0, 1))
        shadow = blur(shadow, 2.2)
        # Ambient occlusion: darker where the surroundings stand higher.
        occlusion = np.clip((blur(np.clip(h / 80., 0, 1), 9) * 80. - h) / 18., 0, 1)
        shade = (.3 + .7 * diffuse * (1 - .78 * shadow)) * (1 - .45 * occlusion)
        colour = self.albedo * shade[..., None] * (1 + self.extra)[..., None] + 255. * (specular * (1 - shadow))[..., None]
        rgba = np.dstack([np.clip(colour, 0, 255), np.clip(self.alpha, 0, 1) * 255]).astype(np.uint8)
        rgba[rgba[..., 3] < 8] = 0
        return Image.fromarray(rgba, 'RGBA')


def flat(rng, base, amount=.06, radius=1.):
    return np.asarray(base, dtype=np.float32)[None, None, :] * (1 + amount * noise(rng, radius))[..., None]


def shell(m):
    rng = np.random.default_rng(m['seed'])
    scene = Scene()
    x0, y0, x1, y1 = m['body']
    y, x = np.mgrid[0:H, 0:W].astype(np.float32)
    cx = (x0 + x1) / 2
    ground = 36.                                           # height of the cabinet face above the feet

    # Feet: short rubber cylinders under the cabinet.
    support = y1 + 38
    for fx in (x0 + 96, x1 - 96 - 108):
        d = sdf((fx, y1 - 14, fx + 108, support), 10)
        barrel = 26 * np.sqrt(np.clip(1 - ((x - fx - 54) / 56.) ** 2, 0, 1))
        scene.put(step(-d, -.7, .7), flat(rng, (22, 22, 23)), barrel, .12, 14)

    # Handle: a padded strap arched over the roof, between two metal end plates.
    half, rise, thick = 196, 74, 17.
    arch = y0 + 2 - rise * np.clip(1 - ((x - cx) / half) ** 2, 0, 1) ** .62
    across = np.abs(y - arch + thick * .4)
    tube = thick * np.sqrt(np.clip(1 - (across / thick) ** 2, 0, 1))
    stitch = .6 * (np.abs(across - thick * .55) < 1.2) * (np.sin(x / 2.6) > 0)
    cover = step(thick - across, -.8, .8) * (np.abs(x - cx) < half)
    scene.put(cover, flat(rng, m['strap'], .1), ground + 8 + tube + 1.1 * noise(rng, 1.1) - stitch, .2, 26)
    for side in (-1, 1):
        ex = cx + side * (half + 2)
        d = sdf((ex - 46, y0 - 24, ex + 46, y0 + 10), 6)
        scene.put(step(-d, -.7, .7), flat(rng, (186, 182, 170), .03, 2.), ground + 10 + 6 * step(-d, 0, 5), .5, 60)
        for sx in (-24, 24):
            r = np.hypot(x - ex - sx, y - y0 + 7)
            scene.put(step(6 - r, -.7, .7), (120, 116, 108), ground + 16 + 3 * np.sqrt(np.clip(1 - (r / 6.) ** 2, 0, 1)) - 1.5 * (np.abs(x - ex - sx) < 1.2), .5, 50)

    # Cabinet: rounded shoulders rolling back from the front face.
    d_body = -sdf((x0, y0, x1, y1), m['radius'])
    shoulder = 34. if m['shell'] != 'wood' else 12.
    roll = shoulder * np.sqrt(np.clip(1 - (1 - np.clip(d_body / shoulder, 0, 1)) ** 2, 0, 1))
    body = step(d_body, -.7, .7)
    if m['shell'] == 'wood':
        covering, grain, gloss, shine = wood_texture(rng, m['tolex']), .5 * noise(rng, 1.5), .22, 40
    else:
        pebble = .6 * noise(rng, 1.4) + .4 * noise(rng, 3.4)
        covering, grain, gloss, shine = flat(rng, m['tolex'], .1, 2.5), 2.4 * pebble, .16, 18
    # The camera sits slightly above: the roof shows as a tilted strip that meets the front at a crisp edge.
    roof = 44.
    lid = shoulder * np.minimum(1., (y - y0) / roof)
    roll = np.minimum(roll, np.maximum(lid, shoulder * step(y - y0, roof - 3, roof + 3))) if m['shell'] != 'wood' else roll
    scene.put(body, covering, ground - shoulder + roll + grain, gloss, shine)

    # Recessed front: a wall down from the cabinet face, behind a round piping bead.
    inset = 54 if m['shell'] != 'wood' else 40
    fx0, fy0, fx1, fy1 = x0 + inset, y0 + inset + 22, x1 - inset, y1 - inset + 4
    d_front = -sdf((fx0, fy0, fx1, fy1), 16)
    depth = 24.
    bead_offset, bead_radius = 6., 7.
    bead = np.sqrt(np.clip(1 - ((d_front + bead_offset) / bead_radius) ** 2, 0, 1))
    scene.put(step(bead_radius - np.abs(d_front + bead_offset), -.7, .7), flat(rng, m['piping'], .03), ground + 2 + 7 * bead, .45, 44)
    front = step(d_front, -.7, .7)
    split = int(fy0 + (fy1 - fy0) * m['split'])
    wall = depth * step(d_front, 0, 5)
    cloth = cloth_texture(rng, m)
    weave = cloth.mean(axis=2)
    weave = (weave - weave.min()) / (weave.max() - weave.min() + 1e-6)
    mesh = m['grille'] == 'mesh'
    scene.put(front * (y < split), cloth, ground - wall + (2.6 if mesh else 2.) * weave, .3 if mesh else .04, 30 if mesh else 10)

    # Blank control plate standing proud of the cloth, with a narrow bevel.
    plate_box = (fx0, split, fx1, fy1)
    inside = np.minimum(d_front, y - split)
    rows = rng.random((H, W // 70 + 2), dtype=np.float32)
    brush = np.asarray(Image.fromarray((rows * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC), dtype=np.float32) / 255. - .5
    plate_cover = front * step(y - split, -.7, .7)
    scene.put(plate_cover, plate_texture(rng, m, plate_box), ground - depth + 9 * step(inside, 0, 4) + .5 * brush, .1 + .3 * m['plate_gloss'], 70)
    u = (x - fx0) / (fx1 - fx0)
    scene.extra += plate_cover * m['plate_gloss'] * (.1 * np.cos(2 * np.pi * (u * 1.4 + .2)) + .06 * np.cos(2 * np.pi * (u * 3.3 + .45)))

    if m['corners']:
        for px, py in ((x0, y0), (x1, y0), (x0, y1), (x1, y1)):
            sx, sy = (1 if px == x0 else -1), (1 if py == y0 else -1)
            reach = np.abs(x - px) + np.abs(y - py)
            guard = body * step(92 - reach, -.7, .7) * (np.abs(x - px) < 70) * (np.abs(y - py) < 70)
            lift = 3.5 * step(92 - reach, 0, 5) * step(d_body, 0, 6)
            scene.put(guard, flat(rng, (178, 174, 162), .04, 2.), ground - shoulder + roll + lift, .55, 50)
            r = np.hypot(x - px - sx * 24, y - py - sy * 24)
            scene.put(step(5.5 - r, -.7, .7), (112, 108, 100), ground - shoulder + roll + lift + 2.5 * np.sqrt(np.clip(1 - (r / 5.5) ** 2, 0, 1)), .5, 50)

    return scene.render(), (fx0, fy0, fx1, fy1), plate_box, support


def alpha_bounds(img):
    a = img.getchannel('A').point(lambda v: 255 if v > 32 else 0)
    left, top, right, bottom = a.getbbox()
    return left, top, right - left, bottom - top


def main():
    provenance_path = SHELLS / 'provenance.json'
    provenance = json.loads(provenance_path.read_text())
    first = MODELS[0]['index']
    provenance['assets'] = [a for a in provenance['assets'] if a['modelIndex'] < first]
    for m in MODELS:
        img, front, plate, support = shell(m)
        path = SHELLS / f"head-shell-{m['index']}.png"
        img.save(path, optimize=True)
        bounds = alpha_bounds(img)
        support = min(support, bounds[1] + bounds[3])
        fr = (front[0], front[1], front[2] - front[0], front[3] - front[1])
        # The fixture is the flat interior of the plate, clear of bevel and rounded corners.
        pl = (plate[0] + 14, plate[1] + 8, plate[2] - plate[0] - 28, plate[3] - plate[1] - 18)
        print(f"META Definition{{\"headshell{m['index']}_png\",{W},{H},{{{bounds[0]},{bounds[1]},{bounds[2]},{bounds[3]}}},"
              f"{{{fr[0]},{fr[1]},{fr[2]},{fr[3]}}},{support},true}}, // {m['index']}: {m['name']}")
        print(f"PLATE {{{pl[0]},{pl[1]},{pl[2]},{pl[3]}}}, // {m['index']}")
        print(f"KNOB-Y {m['index']}: plate centre {((pl[1] + pl[3] / 2) - fr[1]) / fr[3]:.4f}; plate y {(pl[1] - fr[1]) / fr[3]:.4f}..{(pl[1] + pl[3] - fr[1]) / fr[3]:.4f}")
        x0, y0, x1, y1 = m['body']
        fascia = img.crop((x0 - 6, bounds[1], x1 + 6, bounds[1] + bounds[3]))
        fascia = fascia.resize((960, round(960 * fascia.height / fascia.width)), Image.LANCZOS)
        fascia.save(ART / f"{m['surface']}.png", optimize=True)
        data = path.read_bytes()
        provenance['assets'].append({
            'modelIndex': m['index'], 'modelName': m['name'], 'catalogStatus': 'active',
            'asset': f"Assets/Artwork/HeadShells/head-shell-{m['index']}.png",
            'identityReference': f"Assets/Artwork/{m['surface']}.png",
            'sha256': hashlib.sha256(data).hexdigest(), 'byteLength': len(data),
            'pixelSize': [W, H], 'pixelMode': 'RGBA', 'alphaBounds': list(bounds),
            'runtimeMetadataIndex': m['index'],
            'generation': {'tool': 'Tools/generate_expansion_head_shells.py',
                           'instructionRecord': {'kind': 'procedural_rendering',
                                                 'text': 'Original Chimera enclosure rendered from seeded noise and simple shapes to sit beside the photographic shells; blank control plate, no manufacturer logo or trade dress. Not a photograph and not AI-generated.'}},
            'postGenerationProcessing': 'None. The script writes the production PNG directly.'})
    provenance['assetCount'] = len(provenance['assets'])
    provenance['activeCatalogCount'] = len(provenance['assets']) - 1
    provenance_path.write_text(json.dumps(provenance, indent=2, ensure_ascii=False) + '\n')


if __name__ == '__main__':
    main()

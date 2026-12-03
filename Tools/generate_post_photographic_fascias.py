#!/usr/bin/env python3
"""Rebuild the eighteen POST faces using the rack grammar of the existing art.

Each photographed chassis has a fixed left hardware feature, a clean right
face for the actual editor controls, and real mounting ears. These are original
Chimera photo-materials, not a facsimile or an active UI overlay. Right fields
are recoloured per model. Source assets and runtime knobs are not modified.
"""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw, ImageOps

W, H = 1300, 360
# name, photographic chassis source, end of packed hardware zone (%),
# individual finish. Split stays before the renderer's 36% fixed boundary.
FACES = [
    ('rpolar', 'r1176', .334, (36,38,44)),
    ('rthrust', 'rla2a', .272, (58,64,72)),
    ('rdiode', 'rsslvca', .224, (78,86,96)),
    ('rdiscrete', 'rpultec', .247, (40,44,52)),
    ('rdesk', 'rmemory', .253, (92,98,92)),
    ('rclear', 'rsslvca', .224, (172,176,180)),
    ('rstepped', 'rpultec', .247, (34,36,40)),
    ('rair', 'rmemory', .253, (210,206,196)),
    ('rcurve', 'rstone', .339, (60,46,40)),
    ('rtapcloud', 'r2290', .290, (30,52,60)),
    ('rbloom', 'rre201', .344, (96,52,78)),
    ('rdualdig', 'r2290', .290, (34,48,66)),
    ('rhallprime', 'rlex', .278, (44,50,70)),
    ('rvoid', 'rmemory', .253, (18,14,30)),
    ('rgated', 'rsslvca', .224, (96,82,54)),
    ('rspin', 'rre201', .344, (110,76,46)),
    ('rthrob', 'rpulsar', .254, (70,40,86)),
    ('rring', 'rstone', .339, (86,86,40)),
]

def mix(a,b,k): return tuple(round(x*(1-k)+y*k) for x,y in zip(a,b))

def finish(src, body):
    nominal = ImageOps.grayscale(src)
    lo=mix(body,(7,9,11),.48)
    hi=mix(body,(241,236,228),.22)
    revised=ImageOps.colorize(nominal,lo,hi,mid=body,blackpoint=13,midpoint=91,whitepoint=213)
    return Image.blend(revised,src,.12)

def render(reference, fraction, colour, donor):
    chassis=reference.resize((W,H),Image.Resampling.LANCZOS).convert('RGB')
    result=chassis.copy()
    # Keep the complete, contrast-rich photographic module; alter just the
    # material to the right. An 18px fade softens the finish transition.
    x=round(W*fraction); end=round(W*.947)
    mask=Image.new('L',(end-x,H),255)
    m=ImageDraw.Draw(mask)
    for i in range(18):
        m.line((i,0,i,H),fill=round(i*255/18))
        m.line((mask.width-1-i,0,mask.width-1-i,H),fill=round(i*255/18))
    result.paste(finish(chassis.crop((x,0,end,H)),colour),(x,0),mask)
    if donor=="rre201":
        # Its lower enamel fascia is one continuous part, not a second
        # vertical split beneath the reels. Refinish it all the way across.
        low=(50,184,W-53,H-8)
        enamel=finish(chassis.crop(low),mix(colour,(28,29,24),.22))
        result.paste(enamel,low[:2])
    # No decorative right-hand compartments: the real controls own that space.
    silhouette=Image.new('L',(W,H),0)
    ImageDraw.Draw(silhouette).rounded_rectangle((0,3,W-1,H-4),9,fill=255)
    result=result.convert('RGBA')
    result.putalpha(silhouette)
    return result

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1])
    p.add_argument('--source-art',type=Path,help='Existing production JPGs (default: Assets/Artwork of --root)')
    a=p.parse_args()
    dest=a.root/'Assets/Artwork'
    dest.mkdir(parents=True,exist_ok=True)
    source=a.source_art or dest
    for key,donor,frac,col in FACES:
        assert 0 < frac < .36, key
        with Image.open(source/(donor+'.jpg')) as im:
            render(im,frac,col,donor).save(dest/(key+'.png'),optimize=True)

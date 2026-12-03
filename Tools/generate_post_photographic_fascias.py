#!/usr/bin/env python3
"""Rebuild 18 native POST fascias using Chimera's Console VCA photo substrate.

Run from a checkout with Pillow:
  python Tools/generate_post_photographic_fascias.py
Optional --root selects a checkout/output root and --reference selects the
released rsslvca.jpg if the output directory is isolated. The original asset
remains untouched. The output has no nominal LEDs, meters, knobs or buttons:
those are painted above the image by the real editor.
"""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageOps

W,H=1300,360
FACES=[
 ('rpolar','POLAR PRESS',(36,38,44),(210,120,60)),
 ('rthrust','THRUST BUS',(58,64,72),(220,226,232)),
 ('rdiode','DIODE BRIDGE',(78,86,96),(196,64,52)),
 ('rdiscrete','DISCRETE LIFT',(40,44,52),(226,210,120)),
 ('rdesk','DESK TWO',(92,98,92),(238,236,226)),
 ('rclear','CLEAR LINE',(172,176,180),(24,28,32)),
 ('rstepped','STEPPED EQ',(34,36,40),(90,160,220)),
 ('rair','AIR BAND',(210,206,196),(40,92,160)),
 ('rcurve','CURVE SHAPER',(60,46,40),(232,196,120)),
 ('rtapcloud','TAP CLOUD',(30,52,60),(130,210,230)),
 ('rbloom','BLOOM DELAY',(96,52,78),(250,200,220)),
 ('rdualdig','DUAL DIGITAL',(34,48,66),(200,220,240)),
 ('rhallprime','HALL PRIME',(44,50,70),(210,216,236)),
 ('rvoid','VOID SPACE',(18,14,30),(170,120,240)),
 ('rgated','GATED ROOM',(96,82,54),(36,30,20)),
 ('rspin','SPIN CABINET',(110,76,46),(240,222,190)),
 ('rthrob','THROB VIBE',(70,40,86),(240,200,120)),
 ('rring','RING BELL',(86,86,40),(20,20,20)),
]
DEFAULT_FONT='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def mix(a,b,t):return tuple(round((1-t)*x+t*y) for x,y in zip(a,b))
def tinted_finish(reference,body,size):
    # Keep luminance from the original brushed panel, not its colour. No repeat,
    # procedural scan lines or random noise: light and grain come from the asset.
    w,h=reference.size
    grain=reference.crop((int(w*.225),int(h*.04),int(w*.935),int(h*.96))).convert('L')
    grain=ImageOps.autocontrast(grain,cutoff=(2,2))
    grain=grain.resize(size,Image.Resampling.LANCZOS)
    low=mix(body,(4,5,6),.58)
    high=mix(body,(246,240,230),.16)
    return ImageOps.colorize(grain,low,high,mid=mix(body,(120,124,128),.10),midpoint=145).convert('RGBA')
def render(reference,body,accent,label,font):
    surface=tinted_finish(reference,body,(W,H))
    w,h=reference.size
    # Retain real recessed fastener geometry only in the two constant-width ends.
    for x0,x1,left in ((0,27,True),(W-27,W,False)):
       a,b=(0,int(w*.040)) if left else (int(w*.960),w)
       ear=reference.crop((a,0,b,h)).convert('L').resize((x1-x0,H),Image.Resampling.LANCZOS)
       ear=ImageOps.colorize(ear,(4,5,7),(139,142,145)).convert('RGBA')
       surface.paste(ear,(x0,0))
    # Top/bottom rail highlights extend through the stretchable centre; all
    # hard geometry and lettering stay outside the renderer's slice seams.
    d=ImageDraw.Draw(surface)
    d.line((27,14,W-28,14),fill=mix(body,(220,222,224),.31),width=2)
    d.line((27,17,W-28,17),fill=mix(body,(245,246,248),.15),width=1)
    d.line((27,H-15,W-28,H-15),fill=mix(body,(2,3,5),.75),width=2)
    for x in (27,W-28):
       d.line((x,15,x,H-16),fill=mix(body,(5,6,8),.66),width=2)
    # Name and a tiny enamel rule are above the existing live meter at 64 px
    # rendered height. Keep a quiet centre/right field for knobs and values.
    ink=(241,239,233) if sum(body)/3<128 else (21,25,29)
    edge=mix(accent,ink,.22)
    d.line((66,36,66,66),fill=edge,width=4)
    d.text((80,34),label,font=font,fill=ink,anchor='lt',
           stroke_width=1,stroke_fill=mix(ink,body,.61))
    mask=Image.new('L',(W,H),0)
    ImageDraw.Draw(mask).rounded_rectangle((0,8,W-1,H-9),11,fill=255)
    surface.putalpha(mask)
    return surface

if __name__=='__main__':
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1])
    args.add_argument('--reference',type=Path)
    args.add_argument('--font',default=DEFAULT_FONT)
    opts=args.parse_args()
    art=opts.root/'Assets/Artwork'
    art.mkdir(parents=True,exist_ok=True)
    with Image.open(opts.reference or art/'rsslvca.jpg') as im:
        face=im.convert('RGB')
        font=ImageFont.truetype(opts.font,35)
        for key,label,body,accent in FACES:
            assert font.getlength(label)+81<round(W*.36),label
            render(face,body,accent,label,font).save(art/(key+'.png'),optimize=True)

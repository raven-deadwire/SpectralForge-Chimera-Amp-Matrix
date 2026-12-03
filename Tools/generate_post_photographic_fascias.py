#!/usr/bin/env python3
"""Rebuild 18 native POST fascias using Chimera's Console VCA photo substrate.

Run from a checkout with Pillow:
  python Tools/generate_post_photographic_fascias.py
Optional --root selects a checkout/output root and --reference selects the
released rsslvca.jpg if the output directory is isolated. The original asset
remains untouched. The model-specific mounting hardware, nameplates and recessed control bed
are artwork. The actual meter's glass surround, LEDs, knobs and switches are
painted above it by the real editor.
"""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageOps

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
def recess(surface, bounds, metal, accent, style):
    """Machine a bay into the photo-derived face. Geometry spans the stretch seam
    only horizontally: there are no circles or text crossing the seam."""
    x0,y0,x1,y1=bounds
    d=ImageDraw.Draw(surface)
    light=mix(metal,(208,211,213),.42)
    shadow=mix(metal,(0,2,4),.81)
    d.rounded_rectangle(bounds,12,fill=shadow,outline=light,width=2)
    inner=(x0+7,y0+7,x1-7,y1-7)
    patch=surface.info["photo"].crop((x0+7,y0+7,x1-7,y1-7))
    patch=Image.blend(patch,Image.new('RGBA',patch.size,mix(metal,(8,11,16),.65)),
                      .28 if style in (1,2) else .43)
    mask=Image.new('L',patch.size,0)
    ImageDraw.Draw(mask).rounded_rectangle((0,0,patch.width-1,patch.height-1),8,fill=255)
    surface.paste(patch,(inner[0],inner[1]),mask)
    d.line((x0+16,y0+6,x1-16,y0+6),fill=mix(metal,(0,0,0),.77),width=2)
    d.line((x0+16,y1-4,x1-16,y1-4),fill=mix(metal,(225,226,228),.22),width=2)
    # Family-dependent rail, out of the readout/knob region at the 64px scale.
    if style in (0,1):
        d.line((x0+25,y1-17,x1-25,y1-17),fill=mix(metal,accent,.25),width=2)
    elif style==2:
        for y in (y1-28,y1-19,y1-10):
            d.line((x0+25,y,x1-25,y),fill=mix(metal,(12,13,15),.57),width=2)
    elif style==3:
        d.line((x0+20,y0+17,x1-20,y0+17),fill=mix(metal,accent,.32),width=2)
    else:
        d.line((x0+22,y1-19,x1-22,y1-19),fill=mix(metal,accent,.39),width=2)
        d.line((x0+22,y1-14,x1-22,y1-14),fill=shadow,width=2)

def render(reference,body,accent,label,font,style):
    surface=tinted_finish(reference,body,(W,H))
    surface.info["photo"]=surface.copy()
    w,h=reference.size
    # Original rack mounting ears and fasteners, outside the stretch seams.
    for x0,x1,left in ((0,37,True),(W-37,W,False)):
       a,b=(0,int(w*.046)) if left else (int(w*.954),w)
       ear=reference.crop((a,0,b,h)).convert('L').resize((x1-x0,H),Image.Resampling.LANCZOS)
       ear=ImageOps.colorize(ear,(4,5,7),(177,179,181)).convert('RGBA')
       surface.paste(ear,(x0,0))
    d=ImageDraw.Draw(surface)
    # Metal frame, machined edges and recessed full-width control carrier.
    d.line((38,18,W-39,18),fill=mix(body,(230,233,236),.60),width=3)
    d.line((38,24,W-39,24),fill=mix(body,(1,2,4),.74),width=3)
    d.line((38,H-21,W-39,H-21),fill=mix(body,(1,2,4),.82),width=4)
    d.line((38,H-16,W-39,H-16),fill=mix(body,(234,229,222),.34),width=2)
    x=380   # After rescaling this pocket overlaps the real live-meter/control zone.
    recess(surface,(x,41,W-53,H-44),body,accent,style)
    # Silkscreen identity on a separate nameplate (not a button). Keep it
    # within the fixed left slice. Actual meter position is owned by JUCE.
    ink=(244,242,234) if sum(body)/3<128 else (24,27,30)
    pw=round(font.getlength(label))+31
    d.rounded_rectangle((54,34,54+pw,81),4,fill=mix(body,ink,.10),
                        outline=mix(body,ink,.43),width=1)
    d.line((64,43,64,70),fill=mix(accent,ink,.26),width=4)
    d.text((74,45),label,font=font,fill=ink,anchor='lt',
           stroke_width=1,stroke_fill=mix(ink,body,.57))
    # Slim horizontal rebate on the left; real meter bezel is rendered above.
    d.line((53,H-68,350,H-68),fill=mix(body,(2,3,6),.78),width=2)
    d.line((53,H-65,350,H-65),fill=mix(body,(217,220,223),.32),width=1)
    mask=Image.new('L',(W,H),0)
    ImageDraw.Draw(mask).rounded_rectangle((0,8,W-1,H-9),11,fill=255)
    surface.putalpha(mask)
    del surface.info["photo"]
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
        font=ImageFont.truetype(opts.font,29)
        for model,(key,label,body,accent) in enumerate(FACES):
            assert font.getlength(label)+81<round(W*.36),label
            render(face,body,accent,label,font,model//3).save(art/(key+'.png'),optimize=True)

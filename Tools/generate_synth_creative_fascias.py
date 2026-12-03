#!/usr/bin/env python3
"""Build Chimera's native SYNTH/CREATIVE fascias from its own Northlight finish.
Usage: python3 Tools/generate_synth_creative_fascias.py [--root CHECKOUT]
The source image's unmarked brushed surface is sampled, not the amplifier itself.
Existing filenames, raster geometry, and SYNTH's right-hand 520 px zone are fixed.
Finish colours follow the original model families; only the brushed-metal
light and grain are shared. Source chroma is deliberately discarded.
"""
import argparse
from math import cos, pi, sin
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageOps

FACE = [
    ("cslicer", "GATE SLICER", "gate", "#d7ad81", "#702637"),
    ("charmonizer", "STEP HARMONIZER", "harmony", "#9eb8d8", "#373c75"),
    ("ctimebend", "TIME BEND", "bend", "#ceb892", "#655424"),
    ("czap", "LASER", "laser", "#9bc8c9", "#21574e"),
    ("cfreqshift", "FREQ SHIFT", "shift", "#b5a6d2", "#582d74"),
    ("cfreeze", "FREEZE HOLD", "freeze", "#afcadc", "#35566b"),
    ("cglitch", "GLITCH STUTTER", "glitch", "#d5a17e", "#754422"),
    ("cbitcrush", "BIT CRUSH", "bits", "#b6c0a0", "#425824"),
    ("cgrain", "GRAIN CLOUD", "grain", "#c1a9c4", "#673f5c"),
]
SYNTH = [
    ("sdvergr", "DVERGR ANALOG", "harmonic", "#d5ad79", "#634127"),
    ("sseidr", "SEIDR DYNAMIC", "weave", "#9abdd1", "#284b64"),
    ("smimir", "MIMIR IMPACT", "attack", "#b5abd5", "#493a61"),
]

def metal(reference, size, finish):
    # 960 × 262 source; stay inside the blank plate, away from rim and feet.
    reference = reference.convert("RGB")
    w, h = reference.size
    sample = reference.crop((int(w*.16), int(h*.44), int(w*.84), int(h*.84)))
    plate = ImageOps.fit(sample, size, method=Image.Resampling.LANCZOS, centering=(.5,.55))
    grain = ImageOps.grayscale(plate)
    # Reuse luminance only. Do not tint every model with Northlight's blue.
    base = rgb(finish)
    low = tuple(round(v*.50) for v in base)
    high = tuple(round(v+(255-v)*.25) for v in base)
    return ImageOps.colorize(grain, black=low, mid=base, white=high,
                             blackpoint=9, midpoint=34, whitepoint=72).convert("RGBA")

def bevel(draw, box, radius):
    x0,y0,x1,y1=box
    draw.rounded_rectangle(box, radius, outline="#5e6369",width=2)
    draw.line((x0+radius,y0+2,x1-radius,y0+2), fill="#9c9fa3", width=1)
    draw.line((x0+radius,y1-2,x1-radius,y1-2), fill="#101115", width=2)

def rgb(color):
    return tuple(int(color[i:i+2],16) for i in (1,3,5))

def motif(draw, kind, area, accent):
    x,y,w,h=area
    a=rgb(accent)
    mid=tuple(int(v*.55+14) for v in a)
    low=tuple(int(v*.30+10) for v in a)
    def line(points,color=a,weight=None):
        draw.line([(round(x+u*w),round(y+v*h)) for u,v in points],
                  fill=color,width=weight or max(2,round(h*.034)),joint="curve")
    def rect(u,v,uw,vh,col=a):
        draw.rounded_rectangle((round(x+u*w),round(y+v*h),round(x+(u+uw)*w),round(y+(v+vh)*h)),
                               radius=max(1,round(h*.028)),fill=col)
    if kind in ("gate","glitch","bits","harmony"):
        if kind == "gate":
            for i,v in enumerate((.85,.23,.63,.35,.85,.22,.65,.38)):
                rect(.025+i*.12,.87-.73*v,.073,.73*v,a if i%4==0 else mid)
        elif kind == "glitch":
            for i in range(19):
                if i not in (3,8,9,14):
                    level=(3+(i*11)%7)/11
                    rect(.018+i*.051,.50-level*.38,.028,level*.76,a if i%4==1 else mid)
                    if i%3==1: rect(.022+i*.051,.86,.019,.07,low)
        elif kind == "bits":
            vals=(.54,.27,.27,.42,.72,.72,.48,.25,.41,.69,.69,.48)
            pts=[(.03,vals[0])]
            for i,val in enumerate(vals):
                last=.03+i*.078
                if i: pts.append((last,val))
                pts.append((last+.078,val))
            line(pts,a)
        else:
            for j,vals in enumerate(((.70,.62,.62,.51,.51,.56),(.48,.48,.38,.29,.29,.38),(.32,.26,.26,.18,.18,.22))):
                for i,v in enumerate(vals): line([(.035+i*.16,v),(.143+i*.16,v)],a if j==0 else mid)
    elif kind=="grain":
        for i in range(48):
            u=.07+((i*37)%97)/115; v=.14+((i*23)%79)/112
            rect(u,v,.009+(i%3)*.004,.024+(i%4)*.011,a if i%7==0 else mid if i%3 else low)
    else:
        for phase in range(3 if kind in ("weave","shift","harmonic") else 1):
            pts=[]
            for i in range(141):
                u=.025+.95*i/140
                if kind=="laser": v=.77-.54/(1+pow(2.71828,-20*(u-.57)))
                elif kind=="bend": v=.52+.28*sin(2*pi*(.34*u+1.4*u*u))
                elif kind=="freeze": v=.52+.18*sin(2*pi*5*u)*max(0,1-u*2.8)-(.24 if u>.45 else 0)
                elif kind=="attack": v=.50+.42*sin(2*pi*18*u)*pow(2.71828,-4*u)
                elif kind=="shift": v=.50+.25*sin(2*pi*(2.0+phase*.6)*u+phase*.62)
                else: v=.50+.27*sin(2*pi*(2.4 if kind=="harmonic" else 1.55)*u+phase*1.8)/(1+phase*.22)
                pts.append((u,v))
            line(pts,a if phase==0 else (mid if phase==1 else low))

def build(root, fontfile):
    art=root/"Assets/Artwork"
    with Image.open(art/"anorthlight.png") as ref:
        for key,label,kind,accent,finish in FACE:
            img=metal(ref,(1300,360),finish)
            mask=Image.new("L",img.size,0)
            ImageDraw.Draw(mask).rounded_rectangle((0,8,1299,351),15,fill=255)
            img.putalpha(mask)
            draw=ImageDraw.Draw(img)
            bevel(draw,(1,8,1298,351),15)
            for cx in (26,1274):
                for yy in (56,303):
                    draw.ellipse((cx-8,yy-8,cx+8,yy+8),fill="#0d1522",outline="#708095",width=2)
                    draw.line((cx-3,yy+3,cx+3,yy-3),fill="#bcc6cf",width=2)
            draw.rounded_rectangle((55,155,453,303),12,fill="#101923",outline="#4c5d71",width=2)
            draw.text((56,47),label,font=ImageFont.truetype(fontfile,35),fill="#ecedf0",anchor="lt")
            draw.line((56,104,440,104),fill=accent,width=2)
            motif(draw,kind,(76,170,357,116),accent)
            draw.line((469,261,1192,261),fill="#314156",width=2)
            draw.line((1190,51,1190,306),fill="#748296",width=2)
            img.save(art/(key+".png"),optimize=True)
        for key,label,kind,accent,finish in SYNTH:
            img=metal(ref,(2800,56),finish)
            mask=Image.new("L",img.size,0)
            ImageDraw.Draw(mask).rounded_rectangle((0,0,2799,55),9,fill=255)
            img.putalpha(mask)
            draw=ImageDraw.Draw(img)
            bevel(draw,(1,1,2798,54),9)
            draw.rounded_rectangle((2282,5,2792,50),6,fill=tuple(round(v*.37) for v in rgb(finish)),outline="#5e6369",width=1)
            draw.line((2301,10,2301,46),fill=accent,width=3)
            draw.text((2322,28),label,font=ImageFont.truetype(fontfile,29),fill="#ecedf0",anchor="lm")
            for j in range(4): motif(draw,kind,(70+j*550,10,479,36),accent)
            img.save(art/(key+".png"),optimize=True)
            # Full chassis behind the real section boxes. No baked controls, labels, or grids.
            # The separate narrow strip remains available for compact surfaces.
            body=Image.blend(Image.new("RGBA",(1180,650),"#090d13"),
                             metal(ref,(1180,650),finish), .58)
            edge=ImageDraw.Draw(body)
            bevel(edge,(1,1,1178,648),9)
            rule=tuple(round(v*.55) for v in rgb(finish))
            edge.line((10,5,1169,5),fill=rule,width=2)
            edge.line((10,644,1169,644),fill=rule,width=2)
            body.save(art/(key+"panel.png"),optimize=True)

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root",type=Path,default=Path(__file__).resolve().parents[1])
    p.add_argument("--font",default="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf")
    a=p.parse_args()
    build(a.root,a.font)

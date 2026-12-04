#!/usr/bin/env python3
"""Fit original generated POST modules into model-specific production rack faces.

Raw source: three post-original-atlas-{0,1,2}.png and post-original-polar.png in --source-art.
No existing Chimera artwork is read. Pack static art, never live widgets.
"""
import argparse
import hashlib
import json
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

W, H = 1300, 360
# Atlas order, rack finish RGB, trim RGB, frame profile, hardware aspect width.
MODELS = [
 ('rpolar','Polar Press',(45,54,62),(123,163,174),0,363),
 ('rthrust','Thrust Bus',(53,49,44),(150,103,65),1,327),
 ('rdiode','Diode Bridge',(65,45,36),(179,104,66),2,341),
 ('rdiscrete','Discrete Lift',(43,52,65),(106,128,169),3,357),
 ('rdesk','Desk Two',(67,59,44),(153,131,93),4,331),
 ('rclear','Clear Line',(172,176,180),(102,112,124),5,349),
 ('rstepped','Stepped EQ',(46,48,50),(136,142,145),2,369),
 ('rair','Air Band',(210,206,196),(129,133,125),4,339),
 ('rcurve','Curve Shaper',(64,44,33),(179,131,74),1,353),
 ('rtapcloud','Tap Cloud',(36,62,66),(82,149,150),3,370),
 ('rbloom','Bloom Delay',(66,43,67),(156,105,149),0,343),
 ('rdualdig','Dual Digital',(38,49,76),(86,122,182),5,354),
 ('rhallprime','Hall Prime',(44,53,73),(121,135,162),2,369),
 ('rvoid','Void Space',(30,23,44),(98,76,142),3,334),
 ('rgated','Gated Room',(60,49,36),(179,147,82),4,340),
 ('rspin','Spin Cabinet',(97,62,32),(191,129,68),1,367),
 ('rthrob','Throb Vibe',(65,43,81),(145,102,173),5,348),
 ('rring','Ring Bell',(60,66,40),(156,156,88),0,356),
]

def cut(im,index):
    if index is None:
        rgb=im.convert('RGB')
    else:
        c,r=index%2,index//2
        x0,x1=im.width*c//2,im.width*(c+1)//2
        y0,y1=im.height*r//3,im.height*(r+1)//3
        rgb=im.crop((x0,y0,x1,y1)).convert('RGB')
    a=np.asarray(rgb)
    dark=np.min(a,axis=2)<218
    # Ignore the outer-cell edge and near-white fringe for bounding the object.
    dark[:6]=False;dark[-6:]=False;dark[:,:6]=False;dark[:,-6:]=False
    ys,xs=np.where(dark)
    assert len(xs)>3000, (index,len(xs))
    box=(max(0,xs.min()-4),max(0,ys.min()-4),min(rgb.width,xs.max()+5),min(rgb.height,ys.max()+5))
    rgb=rgb.crop(box)
    # Only remove light pixels connected to the crop perimeter: preserve ivory
    # bezels and highlights inside the hardware, including the Polar dial.
    a=np.asarray(rgb)
    opaque=np.min(a,axis=2)<225
    matte=Image.fromarray((opaque*255).astype('uint8')).convert('L')
    pad=Image.new('L',(rgb.width+2,rgb.height+2))
    pad.paste(matte,(1,1))
    ImageDraw.floodfill(pad,(0,0),128)
    alpha=np.where(np.asarray(pad)[1:-1,1:-1]==128,0,255).astype('uint8')
    rgb.putalpha(Image.fromarray(alpha))
    return rgb

def frame(col,trim,profile,w,idx,module):
    rng=np.random.default_rng(31294+idx)
    xx,yy=np.meshgrid(np.arange(W),np.arange(H))
    fine=rng.normal(0,.78,(H,W))+rng.normal(0,.80,(H,1))
    upper=7*np.cos(np.pi*yy/(H-1)) + 4*np.exp(-((yy-49)/19)**2)
    shimmer=(3*np.sin(xx/(89+profile*16)+idx*.42)+2*np.cos(xx/45+idx))
    if profile in [1,4]: shimmer*=.45
    shade=upper+shimmer+fine
    ar=np.clip(np.asarray(col)[None,None,:]+shade[:,:,None],0,255).astype('uint8')
    face=Image.fromarray(ar).convert('RGBA')
    d=ImageDraw.Draw(face)
    clamp=lambda x: tuple(max(0,min(255,int(v))) for v in x)
    adj=lambda k: clamp(v+k for v in col)
    # Distinct restrained manufacturing patterns; none extends into knob faces.
    d.rectangle((0,7,W-1,14),fill=adj(-27));d.line((57,15,1242,15),fill=adj(32),width=2)
    yline=[322,332,312,322,338,318][profile]
    d.rectangle((57,yline,1242,350),fill=adj(-13))
    d.line((57,yline,1242,yline),fill=adj(16),width=2)
    if profile in [1,4]:
        d.line((57,yline+5,1242,yline+5),fill=tuple(int(.6*x+.4*y) for x,y in zip(trim,col)),width=2)
    d.line((57,347,1242,347),fill=adj(-24),width=2)
    for l,r in [(1,54),(1245,1298)]:
        d.rounded_rectangle((l,9,r,350),radius=7,fill=adj(-22),outline=adj(-35),width=2)
        d.line((l+3,23,l+3,333),fill=adj(13),width=2)
        for y in [42,318]:
            mid=(l+r)//2
            d.rounded_rectangle((mid-10,y-6,mid+10,y+6),radius=5,fill=(12,14,15),outline=adj(12),width=2)
            d.line((mid-7,y-1,mid+7,y-1),fill=(3,4,5),width=2)
    module.thumbnail((w,244 if profile!=4 else 226),Image.Resampling.LANCZOS)
    x=70+[3,13,0,9,19,7][profile]+(370-module.width)//9
    y=(H-module.height)//2+[0,-7,4,-3,3,-4][profile]
    assert x+module.width<=457, (idx,x,module.width)
    bb=(x-8,y-7,x+module.width+8,y+module.height+7)
    assert bb[2]<int(.36*W), (idx,bb)
    if profile in [0,4]:
        d.rounded_rectangle(bb,radius=[13,8,8,8,24,8][profile],fill=adj(-23),outline=adj(16),width=2)
    elif profile in [2,3]:
        l,t,r,b=bb
        d.polygon([(l+11,t),(r-11,t),(r,t+11),(r,b-11),(r-11,b),(l+11,b),(l,b-11),(l,t+11)],fill=adj(-20),outline=adj(16),width=2)
    else:
        d.rounded_rectangle(bb,radius=4,fill=adj(-18),outline=adj(24),width=2)
    # Restrained finishing mark ends within the decorative module region.
    d.line((bb[0]+10,bb[1]-4,min(bb[0]+56,bb[2]-10),bb[1]-4),fill=trim,width=2)
    face.alpha_composite(module,(x,y))
    alpha=Image.new('L',(W,H),0)
    ImageDraw.Draw(alpha).rounded_rectangle((0,3,W-1,H-4),radius=9,fill=255)
    face.putalpha(alpha)
    return face,bb

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1])
    p.add_argument('--source-art',type=Path,required=True)
    a=p.parse_args()
    dest=a.root/'Assets/Artwork';dest.mkdir(parents=True,exist_ok=True)
    imgs=[Image.open(a.source_art/f'post-original-atlas-{i}.png') for i in range(3)]
    polar_path=a.source_art/'post-original-polar.png'
    polar=Image.open(polar_path)
    manifest={}; rendered=[]
    for idx,(key,title,col,trim,profile,w) in enumerate(MODELS):
        atlas=idx//6
        source_path=polar_path if idx==0 else a.source_art/f'post-original-atlas-{atlas}.png'
        part=cut(polar,None) if idx==0 else cut(imgs[atlas],idx%6)
        out,bb=frame(col,trim,profile,w,idx,part)
        path=dest/(key+'.png');out.save(path,optimize=True)
        manifest[key]={'source':source_path.name,'cell':None if idx==0 else idx%6+1,
                       'source_sha256':hashlib.sha256(source_path.read_bytes()).hexdigest(),
                       'module_bounds':bb,'size':[W,H],
                       'sha256':hashlib.sha256(path.read_bytes()).hexdigest()}
        rendered.append((title,out))
    (a.root/'POST-RACK-MANIFEST.json').write_text(json.dumps(manifest,indent=2)+'\n')
    for page in range(3):
        sheet=Image.new('RGB',(1014,1840),(25,26,29))
        d=ImageDraw.Draw(sheet);font=ImageFont.truetype('DejaVuSans.ttf',23)
        d.text((30,20),f'CHIMERA / POST  •  ORIGINAL RACK ART  {page+1}/3',font=font,fill=(229,231,234))
        for j,(title,im) in enumerate(rendered[page*6:page*6+6]):
            y=66+j*291
            d.text((31,y),title,font=font,fill=(218,220,222))
            im=im.resize((952,264),Image.Resampling.LANCZOS)
            sheet.paste(im,(31,y+23),im)
        sheet.save(a.root/f'POST-original-rack-art-{page+1}.png')
if __name__=='__main__': main()

#!/usr/bin/env python3
"""Build the twelve expanded PRE enclosures from reviewed photoreal materials.

Coordinate-normalizes existing repository-owned enclosure photographs/realistic
renders onto the already-released alpha silhouettes. The masks are not touched.
Only blank chassis, neutral rubber and metal side ports are raster; JUCE draws all
labels and controls. Requires numpy, Pillow and scipy. Execute in product root:
  python3 Tools/generate_pre_pedal_photo_materials.py [--preview /path/proof.png]
Optional --references allows an equivalent, SHA-verified artwork directory.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import distance_transform_edt, map_coordinates

W, H = 440, 748
# asset, prior documented finish, base colour, pinstripe, rubber kind,
# reviewed photo material, its face bounds excluding feet and source pad start.
SKINS = [
    ("pparaeq", "brushed", (178,184,190), (52,104,168), "pad", "pflange", (30,18,410,731,500)),
    ("pmulticomp", "hammer", (34,52,92), (214,218,222), "pad", "pdimension", (29,4,410,729,493)),
    ("ptightboost", "flake", (226,112,34), (246,230,200), "pad", "pyellowasym", (27,3,412,731,500)),
    ("ppowerwah", "matte", (30,32,34), (150,156,160), "treadle", "pmanualwah", (28,4,412,731,462)),
    ("pbasssynth", "flake", (112,176,52), (24,30,24), "pad", "pchorus", (27,5,413,731,500)),
    ("pdreadfulperil", "brushed", (64,66,70), (176,28,32), "pad", "pspectraloctave", (29,5,410,734,504)),
    ("pseveneq", "gloss", (232,228,214), (90,94,98), "pad", "pobsession", (30,7,408,727,503)),
    ("pmultiwah", "brushed", (104,108,114), None, "treadle", "pmanualwah", (28,4,412,731,462)),
    ("poctavefuzz", "flake", (24,132,142), (220,236,232), "pad", "pdualcircuit", (28,5,411,730,507)),
    ("pvioletrage", "hammer", (100,50,146), (230,210,250), "pad", "pdimension", (29,4,410,729,493)),
    ("pfiredrake", "matte", (26,24,24), (232,96,24), "pad", "pspectraloctave", (29,5,410,734,504)),
    ("ppitchbend", "gloss", (30,84,180), None, "treadle", "pmanualwah", (28,4,412,731,462)),
]
Y,X=np.mgrid[0:H,0:W].astype(np.float32)
LUMA=np.array([.2126,.7152,.0722],np.float32)

def digest(p:Path):
    return hashlib.sha256(p.read_bytes()).hexdigest()

def verify_source(provenance, refs, stem):
    rec=next((rec for rec in provenance["assets"] if rec["name"]==stem),None)
    if rec is None: raise ValueError(stem)
    for item in rec["files"]:
        f=refs / Path(item["path"]).name
        if f.stat().st_size!=item["bytes"] or digest(f)!=item["sha256"]:
            raise ValueError(f"Reviewed source hash does not match: {f}")
    return rec

def pad_mask_sdf(yy,xx,left,top,right,bottom,r):
    qx, qy = np.abs(xx-(left+right)/2)-((right-left)/2-r),np.abs(yy-(top+bottom)/2)-((bottom-top)/2-r)
    return np.hypot(np.maximum(qx,0),np.maximum(qy,0)) + np.minimum(np.maximum(qx,qy),0)-r

def rgb_read(path):
    with Image.open(path) as im:
        assert im.mode=="RGB" and im.size==(W,H),(path,im.mode,im.size)
        return np.asarray(im,np.float32)

def alpha_read(path):
    with Image.open(path) as im:
        assert im.mode=="L" and im.size==(W,H),(path,im.mode,im.size)
        return np.asarray(im,np.uint8)

def panel(refs, stem, geom, target_pad, kind):
    rgb=rgb_read(refs/(stem+".jpg"))
    alpha=alpha_read(refs/(stem+"-alpha.png"))
    x0,y0,x1,y1,pad=geom
    sx=x0+(x1-x0)*(X-28)/(412-28)
    # Keep the rubber/face boundary at the old procedural asset's y, rather
    # than shifting the tactile region into an existing control area.
    sy=np.interp(Y,(6,target_pad,742),(y0,pad,y1)).astype(np.float32)
    # Thin silver pixels are preserved for antialiasing, never interpolated
    # against the reference's black matte/outside. Target alpha stays untouched.
    valid=(alpha>229)&(X>=24)&(X<=416)&(Y>=y0)&(Y<=y1)
    iy,ix=distance_transform_edt(~valid,return_distances=False,return_indices=True)
    field=rgb[iy,ix]
    return np.stack([map_coordinates(field[:,:,i],(sy,sx),order=1,mode="nearest") for i in range(3)],axis=-1)

def recolor(warp, base, pad_y, finish, trim):
    luminance=warp@LUMA
    # Luma relationships and fine-grained texture come from the source instead
    # of a flat fill. Keep lighter specular reflections appropriately neutral.
    reference=np.median(luminance[44:pad_y-15,80:360])
    local=np.maximum(luminance,1)/max(reference,15)
    pigment=np.array(base,np.float32)
    brightness=np.power(local,.90 if finish in ("flake","gloss") else .83)
    tone=brightness[...,None]*pigment
    spec=(np.clip((local-1.25)/.65,0,1)*.43)[...,None]
    tone=tone*(1-spec)+luminance[...,None]*spec
    # The central field is fully model-colored. Transition to neutral
    # photographic edge metal and rubber in a narrow engineered margin.
    inset=np.minimum.reduce((X-30,410-X,Y-8,pad_y+4-Y))
    fac=np.clip((inset-3)/20,0,1)
    if trim is not None:
        # Preserve the photo's beveled edge; a 1-2 px light-catching model
        # accent only around the upper face, outside the live control area.
        d=pad_mask_sdf(Y,X,44,20,396,pad_y-11,19)
        rail=np.exp(-.5*((d+1.3)/.72)**2)*.62
        railpix=np.array(trim,np.float32)[None,None,:]
    else:
        rail=np.zeros((H,W),np.float32)
        railpix=0.
    neutral=(luminance[...,None]*np.array([.98,1.,1.02]))*.85 + warp*.15
    rgb=neutral*(1-fac[...,None])+tone*fac[...,None]
    return rgb*(1-rail[...,None])+railpix*rail[...,None]

def render(refs, art, spec):
    name,finish,base,trim,kind,stem,geom=spec
    target=alpha_read(art/(name+"-alpha.png"))
    assert ((target==0).any() and (target==255).any())
    top=160 if kind=="treadle" else 504
    warp=panel(refs,stem,geom,top,kind)
    rgb=recolor(warp,base,top,finish,trim)
    # Source jack material is relative to body geometry; port locations and
    # exact extent are determined only by the original released target mask.
    chroma=rgb_read(refs/"pobsession.jpg")
    jt=Image.fromarray(chroma[294:335,8:29].astype(np.uint8))
    left=np.asarray(jt.resize((24,31),Image.Resampling.LANCZOS),np.float32)
    jt=Image.fromarray(chroma[294:335,411:432].astype(np.uint8))
    right=np.asarray(jt.resize((24,31),Image.Resampling.LANCZOS),np.float32)
    rgb[285:316,6:28]=left[:,:22]
    rgb[285:316,412:435]=right[:,1:]
    rgb=np.clip(np.rint(rgb),0,255).astype(np.uint8)
    rgb[target==0]=0
    return Image.fromarray(rgb),Image.fromarray(target)

def save_preview(tiles, path):
    tilew,tileh=150,259
    preview=Image.new("RGB",(8+6*(tilew+8),8+2*(tileh+8)),"#141820")
    draw=ImageDraw.Draw(preview)
    font=ImageFont.load_default()
    for i,(name,img,mask) in enumerate(tiles):
        x=8+i%6*(tilew+8)
        y=8+i//6*(tileh+8)
        draw.text((x+5,y+3),name,fill="#ccd5e1",font=font)
        sz=(140,238)
        preview.paste(img.resize(sz,Image.Resampling.LANCZOS),(x+5,y+16),mask.resize(sz,Image.Resampling.LANCZOS))
    preview.save(path,optimize=True)

def main():
    a=argparse.ArgumentParser(description=__doc__)
    a.add_argument("--root",type=Path,default=Path(__file__).resolve().parents[1])
    a.add_argument("--references",type=Path)
    a.add_argument("--preview",type=Path)
    opts=a.parse_args()
    art=opts.root/"Assets/Artwork"
    refs=opts.references or art
    p=art/"ExpandedArtwork-Provenance.json"
    data=json.loads(p.read_text())
    originals={name:verify_source(data,refs,name) for name in sorted({s[5] for s in SKINS}|{"pobsession"})}
    tiles=[]
    for spec in SKINS:
        name,finish,base,trim,kind,stem,geom=spec
        record=next(r for r in data["assets"] if r["name"]==name)
        old=record["files"]
        mask=art/(name+"-alpha.png")
        expected=next(entry for entry in old if entry["path"].endswith("-alpha.png"))
        if digest(mask)!=expected["sha256"] or mask.stat().st_size!=expected["bytes"]:
            raise ValueError(f"Released cutout must be preserved: {mask}")
        body,alpha=render(refs,art,spec)
        jpg=art/(name+".jpg")
        body.save(jpg,quality=92,subsampling=0,optimize=True)
        record["files"]=[{"path":str(jpg.relative_to(opts.root)),"bytes":jpg.stat().st_size,"sha256":digest(jpg)},expected]
        record["generator"]="Tools/generate_pre_pedal_photo_materials.py (reviewed photographic materials; composited, no live controls)"
        record["photo_material_sources"]=[{"name":key,"files":originals[key]["files"]} for key in dict.fromkeys((stem,"pobsession"))]
        record["finish_palette_rgb"]=list(base)
        record["alpha_mask_preserved"]=True
        tiles.append((name,body,alpha))
    data["total_asset_bytes"]=sum(f["bytes"] for a in data["assets"] for f in a["files"])
    p.write_text(json.dumps(data,indent=2)+"\n")
    if opts.preview: save_preview(tiles,opts.preview)

if __name__=="__main__":
    main()

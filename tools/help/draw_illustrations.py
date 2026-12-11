#!/usr/bin/env python3
"""Render the original, schematic illustrations for the offline help (Pillow + DejaVu Sans)."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).resolve().parents[2] / "krita/data/aboutdata/help"
INK, BLUE, PALE, EDGE = "#172334", "#235990", "#e9f2fb", "#7288a1"
GOLD, ROSE, WHITE = "#f6db9c", "#eeb8bc", "#fff"
S = 3
W, H = 248, 125


def figure():
    global im, d
    im = Image.new("RGB", (W*S, H*S), WHITE)
    d = ImageDraw.Draw(im)
    box(1, 1, W-2, H-2, "#f7faff", "#d4dfeb", 8)


def box(x,y,w,h,fill=WHITE,outline=EDGE,r=0):
    xy = [x*S,y*S,(x+w)*S,(y+h)*S]
    if r:
        d.rounded_rectangle(xy,r*S,fill,outline,S)
    else:
        d.rectangle(xy,fill,outline,S if outline else 0)


def line(*coords, color=EDGE, width=1):
    d.line([(int(x*S),int(y*S)) for x,y in zip(coords[::2],coords[1::2])], color, width*S)


def dot(x,y,r,fill=WHITE,outline=BLUE):
    d.ellipse([(x-r)*S,(y-r)*S,(x+r)*S,(y+r)*S],fill,outline,S)


def text(x,y,s,sz=11,bold=False,color=INK):
    font = ImageFont.truetype("DejaVuSans-Bold.ttf" if bold else "DejaVuSans.ttf",sz*S)
    d.text((x*S,y*S),s,fill=color,font=font,anchor="lt")


def pill(x,y,w,s,fill=PALE):
    box(x,y,w,23,fill,EDGE,5)
    text(x+8,y+7,s,10,True)


def arrow(x,y,end):
    line(x,y,end,y,color=BLUE,width=2)
    line(end-5,y-4,end,y,end-5,y+4,color=BLUE,width=2)


def pic(x,y,w,h, sky=PALE, mountain=BLUE):
    box(x,y,w,h,sky)
    dot(x+w-11,y+10,4,GOLD,None)
    p = [(x+2,y+h-2),(x+w*.37,y+h*.35),(x+w*.58,y+h*.64),
         (x+w*.73,y+h*.46),(x+w-2,y+h-2)]
    d.polygon([(int(u*S),int(v*S)) for u,v in p],fill=mountain)


def dashbox(x,y,w,h):
    for u in range(x,x+w,8):
        for v in (y,y+h): line(u,v,min(u+4,x+w),v,color=INK)
    for v in range(y,y+h,8):
        for u in (x,x+w): line(u,v,u,min(v+4,y+h),color=INK)


def save(name):
    im.resize((W,H), Image.Resampling.LANCZOS).save(OUT / (name+".png"), optimize=True)


OUT.mkdir(parents=True,exist_ok=True)

figure()
pic(18,18,78,62); box(12,75,90,13,PALE)
pic(151,18,78,69)
arrow(109,49,139)
text(17,98,"KRA: keep layers",10,True); text(147,98,"PNG: share",10,True)
save("file")

figure()
pic(20,16,84,62); dashbox(40,29,39,34)
pic(147,16,84,62); box(167,29,39,34,ROSE,INK)
arrow(111,46,139)
text(24,96,"Select an area",10,True); text(149,96,"Fill that area",10,True)
save("edit")

figure()
pic(16,31,49,34); box(89,16,66,56,WHITE,BLUE); pic(97,26,49,34); pic(178,25,57,47); dashbox(185,31,36,29)
box(170,18,65,58,None,BLUE)
text(14,89,"Image size",10,True); text(91,89,"Canvas size",10,True); text(181,89,"Crop",10,True)
text(12,105,"Resample",9); text(89,105,"Change bounds",9); text(180,105,"Keep region",9)
save("image")

figure()
for y, name, color in [(18,"Paint layer",PALE),(50,"Transparency mask",WHITE),(82,"Background layer",GOLD)]:
    x = 30 if "mask" in name else 17
    box(x,y,213-x,25,color,EDGE,4); box(x+7,y+5,18,15,ROSE if y==18 else INK if y==50 else WHITE)
    if y==50: box(x+16,y+6,8,13,WHITE,None)
    text(x+32,y+7,name,11,True)
line(22,43,22,63,29,63,color=BLUE,width=2)
save("layer")

figure()
box(31,20,185,65,WHITE,BLUE)
text(67,36,"Krimble",24,True); text(69,63,"Editable text",11)
for x,y in [(31,20),(216,20),(31,85),(216,85),(31,52),(216,52)]:
    dot(x,y,3)
text(22,103,"Corner: scale   Side: change box width",10,True)
save("type")

figure()
box(19,20,81,63,WHITE); box(149,20,81,63,WHITE)
dashbox(31,32,34,27); dashbox(51,49,35,24)
box(161,32,35,27,PALE,None); box(181,49,35,24,PALE,None)
line(161,32,196,32,196,49,216,49,216,73,181,73,181,59,161,59,161,32,color=BLUE,width=2)
arrow(108,53,139)
text(23,99,"Two selections",10,True); text(155,99,"Add together",10,True)
save("select")

figure()
pic(15,17,88,67)
pic(145,17,88,67,"#ebedf1","#777f8b")
arrow(111,51,137)
text(17,99,"Original image",10,True); text(149,99,"Filter preview",10,True)
save("filter")

figure()
pic(17,17,85,66); pic(147,17,85,66)
for x in range(158,232,12): line(x,18,x,82,color=EDGE)
for y in range(29,82,12): line(148,y,231,y,color=EDGE)
arrow(109,50,139)
text(17,98,"Original pixels",10,True); text(146,98,"Grid on screen",10,True)
save("view")

figure()
box(18,18,210,68,WHITE,EDGE,4)
pic(26,27,99,50)
box(131,24,90,54,PALE)
box(132,25,38,18,WHITE); text(135,30,"Layers",9,True)
text(174,30,"Options",9)
line(140,51,209,51); line(140,61,209,61); line(140,69,181,69)
text(24,99,"Canvas",10,True); text(126,99,"Tab between panels",10,True)
save("panels")

figure()
box(14,18,88,64,WHITE); box(22,25,63,41,PALE); box(34,34,62,40,GOLD)
box(149,18,86,64,WHITE); box(150,19,39,15,PALE); box(189,19,44,15,GOLD)
text(156,22,"One",9); text(198,22,"Two",9); pic(155,39,72,37)
arrow(109,50,140)
text(14,98,"Floating windows",10,True); text(158,98,"Document tabs",10,True)
save("window")

figure()
pill(17,17,102,"Go to: Layer"); pill(125,17,105,"Find: mask")
box(17,50,213,56,WHITE,EDGE,4)
text(26,57,"Layer menu",14,True)
text(26,81,"Add a transparency",11)
box(140,77,34,20,"#c6ddff",None,3); text(144,81,"mask",11)
save("help")

figure()
pill(18,19,83,"Tools"); pill(26,52,83,"Scripts")
line(20,42,20,64,26,64,color=BLUE,width=2)
box(133,19,97,57,WHITE,EDGE,4)
text(141,34,"Installed and",10,True); text(141,52,"enabled scripts",10,True)
arrow(113,63,128)
text(20,100,"Optional: availability varies by build",10)
save("tools")

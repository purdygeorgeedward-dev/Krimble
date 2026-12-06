# 2026-12-06 1:55 PM MST: the knob without the glowing ring: the strongly colored pixels (the ring and its glow) turned to dimmed steel gray; the rest as make.py
import sys, colorsys
from PIL import Image
src, out, size = sys.argv[1], sys.argv[2], int(sys.argv[3])
im = Image.open(src).convert('RGBA')
bbox = im.getchannel('A').point(lambda v: 255 if v > 24 else 0).getbbox()
x0,y0,x1,y1 = bbox; cx=(x0+x1)/2; cy=(y0+y1)/2; r=max(x1-x0,y1-y0)/2
im = im.crop((int(cx-r), int(cy-r), int(cx+r), int(cy+r)))
px = im.load(); w,h = im.size
for y in range(h):
    for x in range(w):
        R,G,B,A = px[x,y]
        if A==0: continue
        hh,ss,vv = colorsys.rgb_to_hsv(R/255,G/255,B/255)
        g = 0.299*R/255 + 0.587*G/255 + 0.114*B/255
        k = min(1.0, max(0.0, (ss-0.15)/0.35))       # 0 = metal, 1 = ring/glow
        if k > 0:
            v2 = g*(1-k) + min(g, 0.62)*k
            mix = lambda c: c/255*(1-k) + v2*k
            px[x,y] = (round(mix(R)*255), round(mix(G)*255), round(mix(B)*255), A)
im = im.resize((size,size), Image.LANCZOS)
im.save(out)

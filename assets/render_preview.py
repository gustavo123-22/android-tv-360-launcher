#!/usr/bin/env python3
"""Render a static 1280x720 preview of TV Home 360 (Pillow required)."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

OUT = Path(__file__).with_name("dashboard-preview.png")
W, H = 1280, 720
img = Image.new("RGB", (W, H), (6, 25, 31))
d = ImageDraw.Draw(img)

font_path = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
bold_path = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
def font(size, bold=False):
    path = bold_path if bold else font_path
    try:
        return ImageFont.truetype(path, size)
    except OSError:
        return ImageFont.load_default()

f18, f20, f26, f34 = font(18), font(20), font(26, True), font(34, True)

def draw_gradient(box, top, bottom):
    x0, y0, x1, y1 = box
    for y in range(y0, y1):
        t = (y - y0) / max(1, y1 - y0 - 1)
        c = tuple(round(top[i] * (1-t) + bottom[i] * t) for i in range(3))
        d.line((x0, y, x1, y), fill=c)

def label(x, y, text, fill, f=f18):
    d.text((x, y), text, font=f, fill=fill)

# top bar
label(138, 56, "●", (232, 9, 20), f26)
label(180, 62, "Search movies, TV, and more", (174, 187, 194), f20)
label(916, 62, "2      SETTINGS      2:55", (174, 187, 194), f18)

# sidebar
for cy, color, icon, caption in [(180, (232,9,20), "▦", "Apps"), (340, (22,136,232), "▶", "Watch Next"), (500, (248,250,252), "N", "Recommended")]:
    d.ellipse((88, cy-32, 152, cy+32), fill=color)
    if caption == "Recommended":
        label(108, cy-20, icon, (232,9,20), f26)
    else:
        label(105, cy-19, icon, (255,255,255), f26)
    label(70 if caption != "Watch Next" else 58, cy+45, caption, (155,166,174), f18)

# apps row
apps = [
    (290, 140, 190, 100, (246,244,242), "NETFLIX", (229,9,20), 34),
    (490, 160, 130, 80, (229,9,20), "YouTube", (255,255,255), 21),
    (630, 160, 130, 80, (236,239,241), "NBC", (30,35,40), 25),
    (770, 160, 130, 80, (34,37,43), "ZATTOO", (255,255,255), 20),
    (910, 160, 130, 80, (8,120,201), "NBA", (255,255,255), 26),
    (1050, 160, 130, 80, (24,35,43), "myCANAL", (255,255,255), 19),
]
for x,y,w,h,bg,text,fg,size in apps:
    d.rounded_rectangle((x,y,x+w,y+h), radius=4, fill=bg)
    f = font(size, True)
    bbox = d.textbbox((0,0), text, font=f)
    tw, th = bbox[2]-bbox[0], bbox[3]-bbox[1]
    d.text((x+(w-tw)//2, y+(h-th)//2-4), text, font=f, fill=fg)
# selection border on Netflix tile
d.rectangle((281,131,489,249), outline=(244,247,250), width=4)

label(290, 258, "WATCH NEXT", (174,187,194), f18)
watch = [
    ((290,280,560,420),(69,36,49),(154,77,74),"ACTION","38 MIN LEFT"),
    ((580,280,850,420),(23,29,56),(65,70,108),"NIGHT RUN","EPISODE 04"),
    ((870,280,1140,420),(20,68,56),(36,134,107),"THE JOURNEY","12 MIN LEFT"),
    ((1160,280,1280,420),(87,59,41),(187,112,64),"MYSTERY","EP. 02"),
]
for box,top,bot,title,sub in watch:
    draw_gradient(box, top, bot)
    x0,y0,x1,y1=box
    d.ellipse((x0+28,y0+18,x0+72,y0+62), fill=(218,226,232))
    d.polygon([(x0+45,y0+28),(x0+45,y0+52),(x0+63,y0+40)], fill=(32,39,47))
    label(x0+12,y1-53,title,(255,255,255),font(18,True))
    label(x0+12,y1-28,sub,(217,225,232),font(14))

label(290, 438, "RECOMMENDED FOR YOU", (174,187,194), f18)
posters = [
    ((290,460,560,640),(25,29,41),(81,52,68),"HOUSE OF","CARDS"),
    ((580,460,850,640),(241,238,232),(134,138,140),"MASTER","OF NONE"),
    ((870,460,1140,640),(255,214,151),(207,130,70),"GIRLBOSS","SEASON 1"),
    ((1160,460,1280,640),(24,23,34),(75,51,72),"STRANGER","THINGS"),
]
for box,top,bot,title,sub in posters:
    draw_gradient(box,top,bot)
    x0,y0,x1,y1=box
    label(x0+12,y0+10,"NETFLIX",(229,9,20),font(15,True))
    fg=(31,37,41) if title=="MASTER" else (255,255,255)
    label(x0+12,y1-67,title,fg,font(23,True))
    label(x0+12,y1-39,sub,fg,font(23,True))

label(290, 674, "D-PAD: navegar   A: selecionar   B: sair", (143,160,170), font(14))
img.save(OUT, optimize=True)
print(OUT)

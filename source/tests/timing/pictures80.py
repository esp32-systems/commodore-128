#!/usr/bin/env python3
# *******************************************************************************************
#
#       Name :      pictures80.py
#       Purpose :   Compares the 8568's picture with VICE's x128, pixel by pixel.
#       Date :      24th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
#
#       python3 pictures80.py [part of a name] [-k <directory>]     (-k keeps the pictures there)
#
#       Each is a list of what to do : (register, value), or ("fill", address, pages, and with). After those the
#       picture stands still.
#

import concurrent.futures,os,subprocess,sys,tempfile
from PIL import Image,ImageChops

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE,"../../..")
VICE = "/aux/builds/svn-mirror/vice"

LEFT,TOP = 112,39                                                                  # Where VICE's picture is, in its border

NOCURSOR = [(10,0x20)]
TEXT = NOCURSOR + [("fill",0,8,0xFF),("fill",0x800,12,0xEF)]                        # (Nothing blinks.)
BITMAP = NOCURSOR + [(28,0x30),("fill",0,80,0xFF),(20,0x50),(21,0),("fill",0x5000,9,0xFF)]

DOUBLE = [(25,0x57),(1,40),(0,63),(2,51),(22,0x89)]

PICTURES = [
    ("Text",TEXT),
    ("Text, no attributes",TEXT + [(25,0x07),(26,0xE4)]),
    ("Text, across 3",TEXT + [(25,0x43)]),
    ("Text, across 0",TEXT + [(25,0x40)]),
    ("Text, down 3",TEXT + [(24,0x23)]),
    ("Text, down 7",TEXT + [(24,0x27)]),
    ("Reversed",TEXT + [(24,0x60)]),
    ("Semigraphics",TEXT + [(25,0x67)]),
    ("Double width",TEXT + DOUBLE),
    ("Double width, across 2",TEXT + DOUBLE + [(25,0x52)]),
    ("Double width, bitmap",BITMAP + DOUBLE + [(25,0xD7)]),
    ("Semigraphics, 4 of 8 wide",TEXT + [(25,0x67),(22,0x74)]),
    ("Characters 6 of 8 wide",TEXT + [(22,0x76)]),
    ("Characters 10 lines high",TEXT + [(9,9),(6,20),(4,30),(7,25)]),
    ("Characters 5 lines shown",TEXT + [(23,5)]),
    ("Underline at 4",TEXT + [(29,4)]),
    ("60 columns, 20 left out",TEXT + [(1,60),(27,20)]),
    ("Screen from $0123",TEXT + [(12,1),(13,0x23),(20,8),(21,0x51)]),
    ("Cursor",TEXT + [(10,0x03),(11,0x06),(14,0),(15,85)]),
    ("Cursor, upside down",TEXT + [(10,0x05),(11,0x02),(14,0),(15,85)]),
    ("Cursor, all",TEXT + [(10,0x00),(11,0x07),(14,0),(15,85)]),
    ("Cursor, to 8",TEXT + [(10,0x02),(11,0x08),(14,0),(15,85)]),
    ("Cursor, a line",TEXT + [(10,0x03),(11,0x03),(14,0),(15,85)]),
    ("Cursor, from 7 to 0",TEXT + [(10,0x07),(11,0x00),(14,0),(15,85)]),
    ("Bitmap",BITMAP + [(25,0x87),(26,0xE4)]),
    ("Bitmap, with attributes",BITMAP + [(25,0xC7)]),
    ("Bitmap, across 3 and down 2",BITMAP + [(25,0xC3),(24,0x22)]),
    ("Bitmap, reversed, more a row",BITMAP + [(25,0x87),(26,0xE4),(24,0x60),(27,16)]),
    ("Bitmap, 6 of 8 wide",BITMAP + [(25,0x87),(26,0xE4),(22,0x75)]),
    ("Bitmap, semigraphics",BITMAP + [(25,0xA7),(26,0xE4),(22,0x75)]),
]

def Program(steps):
    base = 0x1C01
    basic = bytes([0x0B,0x1C,10,0,0x9E]) + b"7181" + bytes([0,0,0])
    code = bytearray([0x78,0x4C,0,0])                                               # SEI, JMP past these
    start = base + len(basic)
    write = start + len(code)
    code += bytes([0x8E,0x00,0xD6,0x2C,0x00,0xD6,0x10,0xFB,0x8D,0x01,0xD6,0x60])
    data = start + len(code)
    code += bytes([0x86,0xFA,0xA2,31,0x20,write & 255,write >> 8,0xA6,0xFA,0x60])
    code[2],code[3] = (start + len(code)) & 255,(start + len(code)) >> 8
    def Register(r,v): return bytes([0xA2,r,0xA9,v,0x20,write & 255,write >> 8])
    for s in steps:
        if s[0] != "fill": code += Register(*s); continue
        code += Register(18,s[1] >> 8) + Register(19,s[1] & 255)
        for p in range(s[2]): code += bytes([0xA2,0,0x8A,0x49,(p * 29) & 255,0x29,s[3],0x20,data & 255,data >> 8,0xE8,0xD0,0xF5])
    here = start + len(code)
    return bytes([base & 255,base >> 8]) + basic + code + bytes([0x4C,here & 255,here >> 8])

def Compare(steps,h,v):
    """ Cut both down to a pixel for each pixel, and see what is different """
    reg = {6 : 25,9 : 7}
    reg.update({s[0] : s[1] for s in steps if s[0] != "fill"})
    lines = reg[6] * (reg[9] + 1)
    high = 3 if lines <= 240 else 2 if lines <= 360 else 1
    top = (720 - lines * high) // 2
    a = h.crop((0,top,1280,top + lines * high)).resize((640,lines),Image.NEAREST)
    best = None
    for y in range(-14,15):                                                         # VICE's moves with the chip's timing,
        for x in (range(-80,81,2) if any(s[0] == 0 for s in steps) else [0]):  # and mine is in the middle.
            if (x,y) != (0,0) and not set(s[0] for s in steps) & {0,4,9}: continue
            if y != 0 and any(s[0] == 0 for s in steps): continue
            b = v.crop((LEFT + x,TOP + y,LEFT + x + 640,TOP + y + lines))
            d = ImageChops.difference(a,b).convert("L").point(lambda c : 255 if c else 0)
            count = sum(1 for c in d.tobytes() if c)
            if best is None or count < best[0]: best = count,b,d
    return a,best[1],best[2]

def Run(picture):
    name,steps = picture
    with tempfile.TemporaryDirectory() as d:
        with open(d + "/p.prg","wb") as f: f.write(Program(steps))
        env = dict(os.environ,SDL_VIDEODRIVER = "dummy")
        subprocess.run([VICE + "/src/x128","-config",d + "/vice.cfg","-directory",f"{VICE}/data/C128:{VICE}/data/DRIVES:{VICE}/data","-console",
            "-sounddev","dummy","-warp","-limitcycles","12000000","-80col","-VDC64KB","-VDCRevision","2","-autostartprgmode","1","+VDCdscan","+VDCdsize","-exitscreenshot",d + "/v.png",d + "/p.prg"],
            env = env,stdout = subprocess.DEVNULL,stderr = subprocess.DEVNULL,timeout = 90)
        subprocess.run([ROOT + "/build/c128","-headless","-storage",d,"-80","-vdc","-load",d + "/p.prg","-speed","0","-frames","400","-screenshot",d + "/h.ppm"],
            stdout = subprocess.DEVNULL,stderr = subprocess.DEVNULL,timeout = 90)
        return name,Image.open(d + "/h.ppm").convert("RGB").copy(),Image.open(d + "/v.png").convert("RGB").copy()

if __name__ == "__main__":
    args = sys.argv[1:]
    keep,good = None,0
    if "-k" in args: i = args.index("-k"); keep = args[i + 1]; del args[i:i + 2]
    wanted = [p for p in PICTURES if not args or args[0].lower() in p[0].lower()]
    with concurrent.futures.ThreadPoolExecutor(max(1,os.cpu_count() // 2)) as pool:
        for n,(name,h,v) in enumerate(pool.map(Run,wanted)):
            a,b,d = Compare(wanted[n][1],h,v)
            count = sum(1 for c in d.tobytes() if c)
            good += count == 0
            if count != 0:
                x0,y0,x1,y1 = d.getbbox()
                print(f"{name:32} {count} pixels different : lines {y0}-{y1 - 1}, across {x0}-{x1 - 1}")
            if keep:
                v.save(f"{keep}/v{PICTURES.index(wanted[n])}.png")
                w = Image.new("RGB",(640 * 3 + 8,a.height)); w.paste(a,(0,0)); w.paste(b,(644,0)); w.paste(d,(1288,0)); w.save(f"{keep}/q{PICTURES.index(wanted[n])}.png")
    print(f"{good} of {len(wanted)} are the same as VICE's")

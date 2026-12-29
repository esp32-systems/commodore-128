#!/usr/bin/env python3
# *******************************************************************************************
#
#       Name :      pictures.py
#       Purpose :   Compares the VIC's picture with VICE's x64sc, pixel by pixel.
#       Date :      24th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
#
#       python3 pictures.py [part of a name] [-k <directory>]       (-k keeps the pictures there)
#
#       Each is a program that sets something up, then does the same in every frame, from exactly the same
#       place in it (see timing.py). x64sc's picture is 384 x 272, from line 16 : the 240 lines here are compared.
#

import concurrent.futures,os,subprocess,sys,tempfile,time
from PIL import Image,ImageChops
import timing
from timing import Set,Line,VICE

TOP = 31                                                                    # The first line here
VICETOP = 28 if timing.NTSC else 16                                         # and in VICE

def Fill(address,pages,value = None):                                       # A page or more, with a pattern or a value
    v = "    txa\n    eor #{0}\n" if value is None else f"    lda #{value}\n"
    return "    ldx #0\n-\n" + "".join((v.format(17 * p & 255) if value is None else v) + f"    sta ${address + p * 256:04x},x\n" for p in range(pages)) + "    inx\n    beq +\n    jmp -\n+\n"
def Registers(**k): return "".join(Set("$" + n,v) for n,v in k.items())
def Many(first,values): return "".join(Set(f"${first + i:04x}",v) for i,v in enumerate(values))
def Colours(): return Many(0xD020,[6,0,2,5,7])
TEXT = Colours() + Fill(0x0400,4) + Fill(0xD800,4)
BITMAP = Colours() + Fill(0x2000,32) + Fill(0x0400,4) + Fill(0xD800,4)
def SpriteSet(extra = ""):
    s = Fill(0x3F00,1) + Many(0x07F8,[0xFC,0xFD,0xFE,0xFF] * 2) + Many(0xD025,[1,2]) + Many(0xD027,[3,4,5,7,8,10,13,14])
    return s + "".join(Set(f"$d0{i * 2:02x}",40 + i * 27) + Set(f"$d0{i * 2 + 1:02x}",70 + i * 9) for i in range(8)) + Set("$d015",255) + extra
def Bars(n): return "    ldy #0\n" + "".join(f"    inc ${0xD020 + (i & 1):04x}\n" for i in range(n))
def Wait(n): return f"    #delay {n}\n"

PICTURES = [                                                                # Name, set up, in each frame from line $13
    ("Text",TEXT,""),
    ("Multicolour text",TEXT + Set("$d016","$18"),""),
    ("Extended colour text",TEXT + Set("$d011","$5b"),""),
    ("Bitmap",BITMAP + Registers(d011 = "$3b",d018 = "$18"),""),
    ("Multicolour bitmap",BITMAP + Registers(d011 = "$3b",d018 = "$18",d016 = "$18"),""),
    ("Modes that can't be : black",TEXT + Registers(d011 = "$5b",d016 = "$18"),""),
    ("Scrolled across 3, 38 columns",TEXT + Set("$d016","$03"),""),
    ("Scrolled across 7, multicolour",TEXT + Set("$d016","$1f"),""),
    ("Scrolled down 6, 24 rows",TEXT + Set("$d011","$16"),""),
    ("Scrolled down 0",TEXT + Set("$d011","$18"),""),
    ("No picture",TEXT + Set("$d011","$0b"),""),
    ("Sprites",TEXT + SpriteSet(),""),
    ("Sprites, multicolour, behind",TEXT + SpriteSet(Registers(d01c = "$ff",d01b = "$aa")),""),
    ("Sprites, expanded",TEXT + SpriteSet(Registers(d01d = "$f0",d017 = "$cc",d01c = "$55")),""),
    ("Sprites at the edges",TEXT + SpriteSet(Many(0xD000,[0,60,10,90,24,120,80,60,88,90,100,120,30,49,60,240]) + Set("$d010","$38")),""),
    ("Sprites behind multicolour text",TEXT + Set("$d016","$18") + SpriteSet(Registers(d01b = "$ff",d01d = "$ff")),""),
    ("Sprites used twice",TEXT + SpriteSet(),"".join(Set(f"$d0{i * 2 + 1:02x}",60 + i) for i in range(8)) + Line(0x13 + 80) + "".join(Set(f"$d0{i * 2 + 1:02x}",120 + i * 5) for i in range(8))),
    ("Colours changed in a line",TEXT + Set("$d011","$0b"),Line(0x40) + Bars(12) + Line(0x30) + Wait(9) + Bars(9) + Set("$d020",6) + Set("$d021",0)),
    ("Background changed, with text",TEXT + Set("$d020",6),Set("$d021",0) + Line(0x34) + Wait(6) + "    inc $d021\n    inc $d021\n    inc $d021\n    inc $d021\n" * 3 + Set("$d021",0)),
    ("Top and bottom borders open",TEXT + SpriteSet(Many(0xD001,[40]) + Set("$d003",245) + Set("$d005",255) + Set("$3fff","$a5")),
        Set("$d011","$1b") + Line(0x13 + 58) * 3 + "-   lda $d012\n    cmp #$f9\n    bne -\n" + Set("$d011","$13") + "-   lda $d012\n    cmp #$ff\n    bne -\n" + Set("$d011","$1b")),
    ("Side borders open",TEXT + Set("$d011","$0b") + SpriteSet(Many(0xD000,[88,60]) + Set("$d010",1) + Set("$d015",1)) + Set("$d011","$1b"),
        Line(0x34) + Wait(20) + "    ldx #6\n-   dec $d016\n    inc $d016\n    #delay 46+more\n    dex\n    bne -\n"),
    ("Scroll changed at a line",TEXT,Set("$d016",8) + Line(0x44) + Set("$d016",12) + Line(0x33) + Set("$d016",15)),
    ("Bad lines put off (FLD)",TEXT,Set("$d011","$1b") + Line(0x13 + 29) + Wait(20) + "    ldx #20\n-   lda $d012\n    clc\n    adc #2\n    and #7\n    ora #$18\n    sta $d011\n    #delay 42+more\n    dex\n    bne -\n" + Set("$d011","$1f")),
    ("Picture moved across (VSP)",TEXT,Set("$d011","$1c") + Line(0x13 + 31) + Wait(63 + timing.MORE + 30) + Set("$d011","$1b")),
    ("Picture moved across, further",TEXT,Set("$d011","$1c") + Line(0x13 + 31) + Wait(63 + timing.MORE + 8) + Set("$d011","$1b")),
    ("Bad line every line (FLI)",BITMAP + Registers(d011 = "$3b",d018 = "$18"),
        Line(0x13 + 30) + Wait(5) + "    ldx #0\n-   lda $d012\n    and #7\n    ora #$38\n    sta $d011\n    inx\n    cpx #80\n    nop\n    nop\n" + "    nop\n" * (timing.MORE // 2) + "    bne -\n" + Set("$d011","$3b")),
] + [                                                                       # The write is just after a bad line lets the CPU go (Turrican 2)
    (f"Text moved as a bad line ends, {n}",TEXT + Fill(0x3C00,4),Set("$d018","$14") + Line(0x13 + 31) + Wait(n) + Set("$d018","$f4") + Wait(200) + Set("$d018","$14"))
    for n in range(52,58)
]

def Program(name,start,frame,folder):
    source,program = os.path.join(folder,"p.asm"),os.path.join(folder,"p.prg")
    with open(source,"w") as f:
        f.write(timing.START + f"""
    lda #0
    sta $d015
{start}
    lda #0
    sta count
loop
    jsr sync
{frame}
-   bit $d011
    bpl -
    inc count
    lda count
    cmp #20
    bne loop
stop lda #19
    sta count
    jmp loop
""")
    r = subprocess.run(["64tass","-a","--quiet","--labels=" + os.path.join(folder,"p.lbl"),"-o",program,source],capture_output = True,text = True)
    if r.returncode != 0: raise Exception(name + "\n" + r.stderr[:800])
    for l in open(os.path.join(folder,"p.lbl")):
        if l.split()[0] == "stop": return program,int(l.split("=")[1].strip().replace("$","0x"),0)

def Compare(picture):
    name,start,frame = picture
    with tempfile.TemporaryDirectory() as folder:
        program,stop = Program(name,start,frame,folder)
        ours,theirs,commands = [os.path.join(folder,n) for n in ("o.ppm","t.png","c")]
        os.makedirs(os.path.join(folder,"store"))
        subprocess.run([timing.C128,*timing.HERE,"-headless","-storage",os.path.join(folder,"store"),"-speed","0","-load",program,"-frames","320","-screenshot",ours],
                       stdout = subprocess.DEVNULL,timeout = 50)
        open(commands,"w").write(f'break exec {stop:04x}\ncommand 1 "screenshot \\"{theirs}\\" 2"\n')
        vice = subprocess.Popen([VICE + "/src/x64sc","-config",os.path.join(folder,"rc"),"-directory",f"{VICE}/data/C64:{VICE}/data/DRIVES:{VICE}/data",
                    "-console","-VICIImodel","6567" if timing.NTSC else "6569","-sounddev","dummy","-warp","-limitcycles","60000000","-autostartprgmode","1","-moncommands",commands,"-autostart",program],
                   env = dict(os.environ,SDL_VIDEODRIVER = "dummy"),stdout = subprocess.DEVNULL,stderr = subprocess.DEVNULL,stdin = subprocess.DEVNULL)
        end = time.time() + 30
        while time.time() < end and vice.poll() is None and not (os.path.exists(theirs) and os.path.getsize(theirs) > 0): time.sleep(0.1)
        time.sleep(0.2);vice.kill();vice.wait()
        if not os.path.exists(theirs): return name,None,None,None
        a = Image.open(ours).convert("RGB").resize((1280,240),Image.NEAREST).crop((64,0,1216,240)).resize((384,240),Image.NEAREST)
        b = Image.open(theirs).convert("RGB").crop((0,TOP - VICETOP,384,TOP - VICETOP + 240))
        a.load();b.load()
    pa,pb = list(a.get_flattened_data()),list(b.get_flattened_data())                           # The palettes differ : pair the colours, by the commonest.
    pairs,match = {},{}
    for x,y in zip(pa,pb): pairs[(x,y)] = pairs.get((x,y),0) + 1
    for (x,y),n in sorted(pairs.items(),key = lambda p:-p[1]):
        if x not in match and y not in match.values(): match[x] = y
    bad = [i for i,(x,y) in enumerate(zip(pa,pb)) if match.get(x) != y]
    d = Image.new("RGB",a.size)
    for i in bad: d.putpixel((i % 384,i // 384),(255,255,255))
    where = "" if not bad else "lines {0}-{1}, across {2}-{3}".format(bad[0] // 384 + TOP,bad[-1] // 384 + TOP,min(i % 384 for i in bad),max(i % 384 for i in bad))
    both = Image.new("RGB",(1160,240));both.paste(a,(0,0));both.paste(b,(388,0));both.paste(d,(776,0))
    return name,len(bad),where,both

def Main():
    words = sys.argv[1:];keep = None
    if "-k" in words: i = words.index("-k");keep = words[i + 1];del words[i:i + 2]
    pictures = [p for p in PICTURES if not words or words[0].lower() in p[0].lower()]
    wrong = 0
    with concurrent.futures.ThreadPoolExecutor(8) as pool:
        for n,(name,bad,where,both) in enumerate(pool.map(Compare,pictures)):
            print("{0:34} {1}".format(name,"VICE didn't draw it" if bad is None else "the same" if bad == 0 else "{0} pixels different : {1}".format(bad,where)))
            wrong += bad != 0
            if keep and both: both.save(os.path.join(keep,"p{0:02}.png".format(n)))
    print("{0} of {1} are the same as VICE's".format(len(pictures) - wrong,len(pictures)))
    return wrong != 0

if __name__ == "__main__": sys.exit(Main())

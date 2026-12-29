#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      cartridges.py
#       Purpose :   Tries every type of banked cartridge, and a function ROM, against VICE.
#       Date :      26th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       cartridges.py <roms> [name ...]
#
#       roms is the directory with the C128's ROMs. It makes a small cartridge of each type, with 64tass. Each bank of
#       it knows its number. Its program writes to the cartridge's registers, and after each shows what is at $8000,
#       $A000 and $E000, then an EasyFlash's RAM, and how many NMIs there were. The same file is run here and in VICE
#       (VICE is the directory with x64sc and x128, and VICEDATA its ROMs), and the two pictures are compared.
#
#       What is in RAM as it starts, and what is read where there is nothing, are shown as they are, and are
#       different : final3 (one number), action (two) and easy (its RAM until it is written, and one number).
#
import concurrent.futures,os,struct,subprocess,sys,tempfile
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
C128 = os.path.join(HERE,"../../../build/c128")
VICE = os.environ.get("VICE","/usr/bin");DATA = os.environ.get("VICEDATA","/usr/share/vice")
ENV = dict(os.environ,SDL_VIDEODRIVER = "dummy",SDL_AUDIODRIVER = "dummy")
MAYDIFFER = ("final3","action","easy")
work = tempfile.mkdtemp()

def seq(addr,vals): return [('w',addr,v) for v in vals]
T={
 'ocean':(5,0,0,16,'LH',seq(0xDE00,[0x80,0x81,0x85,0x8F,0x80])),
 'ocean8':(5,0,1,32,'L',seq(0xDE00,[0x80,0x91,0x9F,0x80])),
 'magic':(19,0,1,16,'L',seq(0xDE00,[0,1,5,15,0x80,0x83,2,0])),
 'dinamic':(17,0,1,16,'L',[('r',0xDE00+n,0) for n in (0,1,7,15,3,0)]),
 'system3':(15,0,1,64,'L',[('w',0xDE00+n,n) for n in (0,1,33,63,5)]+[('w',0xDE07,0),('w',0xDE00,0)]),
 'funplay':(7,0,1,16,'L',seq(0xDE00,[0,8,0x10,0x38,1,0x39,0x86,0])),
 'super':(8,0,0,4,'F',seq(0xDF00,[0,1,2,3,4,1,0])),
 'super2':(8,0,0,4,'F',seq(0xDF00,[1,9,2,0])),
 'super3':(8,0,0,4,'F',seq(0xDF00,[1,0xC,2,0])),
 'comal':(21,0,0,4,'F',seq(0xDE00,[0x80,0x81,0x82,0x83,0xC0,0x81,0x40,0x80])),
 'ocean512':(5,0,1,64,'L',seq(0xDE00,[0x80,0xA1,0xBF,0x80])),
 'simons':(4,0,1,1,'LH',[('w',0xDE00,1),('r',0xDE00,0),('w',0xDE00,0),('r',0xDE00,0)]),
 'wester':(11,0,0,1,'F',[('r',0xDE00,0),('r',0xDF00,0),('r',0xDE00,0)]),
 'rex':(12,0,1,1,'L',[('r',0xDE00,0),('r',0xDF00,0),('r',0xDFC0,0),('r',0xDF00,0)]),
 'final1':(13,0,0,1,'F',[('r',0xDE00,0),('r',0xDF00,0),('w',0xDE00,0),('w',0xDF00,0)]),
 'final3':(3,0,0,4,'F',seq(0xDFFF,[0x40,0x41,0x42,0x43,0x50,0x60,0x70,0x41,0x01,0x43,0x02,0xC2,0x43])),
 'action':(1,0,1,4,'L',seq(0xDE00,[0,8,0x10,0x18,1,9,2,0x20,0x28,0])),
 'easy':(32,1,0,64,'LH',[('w',0xDE02,v) for v in (7,6,5,4,0,1,2,3,0x87)]+[('w',0xDE00,5),('w',0xDE02,6),('w',0xDE00,63),('w',0xDE00,0),('w',0xDF10,0x5A),('r',0xDF10,0),('w',0xDE00,3),('w',0xDE02,5),('w',0xDE02,7)]),
}
SRC='''
base=${base:04X}
        *=base
        .word start,start
        .byte $C3,$C2,$CD,$38,$30
        *=base+$20
start   sei
        cld
        ldx #$ff
        txs
        lda #$37
        sta $01
        lda #$2f
        sta $00
        ldx #0
        stx $d020
        stx $d021
        stx $d011
        stx $d015
        lda #0
        stx $dc0e
        lda #$7f
        sta $dc0d
        sta $dd0d
        lda $dc0d
        lda $dd0d
        lda #3
        sta $dd02
        sta $dd00
        lda #$c8
        sta $d016
        lda #$15
        sta $d018
        ldx #0
-       lda #32
        sta $0400,x
        sta $0500,x
        sta $0600,x
        sta $0700,x
        lda #1
        sta $d800,x
        sta $d900,x
        sta $da00,x
        sta $db00,x
        lda code,x
        sta $0900,x
        lda code+$100,x
        sta $0a00,x
        inx
        bne -
        lda #$00
        sta $fb
        lda #$04
        sta $fc
        lda #$1b
        sta $d011
        jmp $0900
code
        .logical $0900
        lda #<nmi
        sta $0318
        sta $fffa
        lda #>nmi
        sta $0319
        sta $fffb
        lda #$11
        sta $8010
        lda #$22
        sta $a010
        lda #$33
        sta $e010
        jsr show
{ops}
-       jmp -
nmi     inc nmis
        rti
nmis    .byte 0
show    lda $8010
        jsr hex
        lda $a010
        jsr hex
        lda $e010
        jsr hex
        lda $df10
        {df}
        jsr hex
        lda nmis
        jsr hex
        clc
        lda $fb
        adc #40-15
        sta $fb
        bcc +
        inc $fc
+       rts
hex     pha
        lsr
        lsr
        lsr
        lsr
        jsr dig
        pla
        and #15
        jsr dig
        lda #32
        jmp put
dig     tax
        lda digs,x
put     ldy #0
        sta ($fb),y
        inc $fb
        bne +
        inc $fc
+       rts
digs    .byte 48,49,50,51,52,53,54,55,56,57,1,2,3,4,5,6
        .here
        .cerror *>base+$1ff0
        *=base+$1ffa
        .word start,start,start
'''
def make(n):
    t,ex,ga,banks,kind,ops=T[n]
    # the $DF10 column only where it is the cartridge's own memory
    o=''.join(('        lda #$%02X\n        sta $%04X\n'%(v,a) if k=='w' else '        lda $%04X\n'%a)+'        jsr show\n' for k,a,v in ops)
    def rom(base):
        open(os.path.join(work,n+'.asm'),'w').write(SRC.replace('{base:04X}','%04X'%base).replace('{ops}',o).replace('{df}','' if t in(32,) else 'lda #0'))
        r=subprocess.run(['64tass','-b','-q','-o',os.path.join(work,n+'.o'),os.path.join(work,n+'.asm')],capture_output=True,text=True)
        if r.returncode: raise SystemExit(n+r.stderr)
        return bytearray(open(os.path.join(work,n+'.o'),'rb').read())
    L,H=rom(0x8000),rom(0xE000)
    assert len(L)==0x2000==len(H),(n,len(L))
    out=b'C64 CARTRIDGE   '+struct.pack('>IHHBB',0x40,0x100,t,ex,ga)+bytes(6)+n.upper().encode().ljust(32,b'\0')
    def chip(b,load,d): return b'CHIP'+struct.pack('>IHHHH',16+len(d),0,b,load,len(d))+bytes(d)
    for b in range(banks):
        l=bytearray(L);h=bytearray(H);l[0x10]=0x80|b;h[0x10]=0x40|b
        bank={7:lambda b:(b&7)<<3|b>>3}.get(t,lambda b:b)(b)
        if kind=='F': out+=chip(bank,0x8000,l+h)
        elif n=='ocean': out+=chip(bank,0x8000 if b<8 else 0xA000,l if b<8 else h)
        else:
            out+=chip(bank,0x8000,l)
            if 'H' in kind: out+=chip(bank,0xA000 if n!='easy' else 0xA000,h)
    open(os.path.join(work,n+'.crt'),'wb').write(out)

def Text(name):                                                                 # The writing in a picture, as 1 pixel a dot
    picture = Image.open(name).convert("L").point(lambda v: 255 if v > 100 else 0)
    return picture.crop(picture.getbbox())

def Run(name,vice,ours,frames,typing = None):
    v,o = os.path.join(work,name + "-vice.png"),os.path.join(work,name + "-ours.ppm")
    subprocess.run([os.path.join(VICE,vice[0]),"-default","-directory",DATA,"-console","-sounddev","dummy","-warp"] + vice[1:] + [v],
                   env = ENV,capture_output = True,timeout = 100)
    subprocess.run([C128,"-storage",work,"-headless","-speed","0","-cart",ours,"-frames",str(frames),"-screenshot",o] +
                   (["-type",typing] if typing else []),env = ENV,capture_output = True,timeout = 100)
    return v,o

def Try(name):
    make(name)
    v,o = Run(name,["x64sc","-cartcrt",os.path.join(work,name + ".crt"),"-limitcycles","4000000","-exitscreenshot"],"/" + name + ".crt",260)
    if not os.path.exists(v) or not os.path.exists(o): return name,"didn't run"
    v,o = Text(v),Text(o)
    o = o.resize((o.size[0] // 3,o.size[1] // 3),Image.NEAREST)
    if v.size == o.size and v.tobytes() == o.tobytes(): return name,"same"
    return name,"different, as is known : look at them" if name in MAYDIFFER else "DIFFERENT"

def Function():                                                                 # A C128's own : to be looked at
    subprocess.run(["64tass","-q","-b","-o",os.path.join(work,"function.bin"),os.path.join(HERE,"function.asm")],check = True)
    typing = "".join("bank{0}:?peek(32784),peek(49170)\n".format(n) for n in (8,12,13,14))
    Run("function",["x128","-40col","-cartfrom",os.path.join(work,"function.bin"),"-keybuf",typing,"-limitcycles","24000000","-exitscreenshotvicii"],
        "/function.bin",1100,typing.replace("\n","\\n"))
    return "function","look at them"

if len(sys.argv) < 2: sys.exit("cartridges.py <roms> [name ...]")
os.mkdir(os.path.join(work,"commodore-128"));os.makedirs(os.path.join(work,"systems/roms"));os.symlink(os.path.abspath(sys.argv[1]),os.path.join(work,"systems/roms/commodore-128"))
names = sys.argv[2:] or list(T)
with concurrent.futures.ThreadPoolExecutor(4) as pool:
    results = list(pool.map(Try,names)) + ([] if sys.argv[2:] else [Function()])
for name,result in results: print("{0:<10}{1}".format(name,result))
print("The pictures are in",work)
sys.exit(any(r in ("DIFFERENT","didn't run") for n,r in results))

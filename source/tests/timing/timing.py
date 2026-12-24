#!/usr/bin/env python3
# *******************************************************************************************
#
#       Name :      timing.py
#       Purpose :   Compares the CIAs' and VIC's timing with VICE's x64sc, to the cycle.
#       Date :      24th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
#
#       python3 timing.py [part of a test's name] [-v]
#
#       Each test starts something at exactly the same place in a frame, waits a number of cycles, and reads
#       something : for each number of cycles. The same program is run in C64 mode here, and by x64sc.
#

import concurrent.futures,os,subprocess,sys,tempfile,time

HERE = os.path.dirname(os.path.abspath(__file__))
C128 = os.path.join(HERE,"../../../build/c128")
VICE = "/aux/builds/svn-mirror/vice"
RESULTS = 0x6000

def Timer(base,latch): return f"""
    lda #0
    sta {base}+14
    sta {base}+15
    lda #<{latch}
    sta {base}+4
    lda #>{latch}
    sta {base}+5
    lda {base}+13
"""
def Set(address,value): return f"    lda #{value}\n    sta {address}\n"
def Get(*addresses):                                                        # One after another, 4 cycles apart
    s = "".join(f"    ld{r} {a}\n" for r,a in zip("axy",addresses)) + "    jsr put\n"
    if len(addresses) > 1: s += "    txa\n    jsr put\n"
    if len(addresses) > 2: s += "    lda save\n    jsr put\n"
    return s
def StartA(latch,control): return Timer("$dc00",latch) + Set("$dc0e",control)
FREE = Timer("$dd00",0xFFFF) + Set("$dd0e","$11")
def Line(n): return f"    ldx #{n - 0x13}\n-   #delay 58\n    dex\n    bne -\n"  # On to a line, from $13, and a few cycles
def Sprites(which,line):
    return Set("$d015",which) + f"    lda #{line}\n" + "".join(f"    sta $d0{i * 2 + 1:02x}\n" for i in range(8))
def Irq(source): return source + "    cli\n"
IRQGET = """
    nop
    inc $0400
    nop
    ldx $dd04
    nop
    nop
    nop
    nop
    nop
    nop
    sei
    lda #$7f
    sta $dc0d
    lda #0
    sta $d01a
    lda save+1
    jsr put
"""
def Pen(low):                                                               # Port B's bit 4 is joined to the light pen
    return Set("$dc03","$ff") + Set("$dc01","$ff") + Set("$d019","$ff") + Line(0x40) + low
PENOFF = Set("$dc01","$ff") + Set("$dc03",0)
SCREEN,BLANK = "$1b","$0b"

TESTS = [                                                                   # Name, cycles, $D011, started, read
    ("Timer A, 9, going round : count",40,BLANK,StartA(9,"$11"),Get("$dc04")),
    ("Timer A, 9, going round : flags",40,BLANK,StartA(9,"$11"),Get("$dc0d")),
    ("Timer A, 9, once : count",30,BLANK,StartA(9,"$19"),Get("$dc04")),
    ("Timer A, 9, once : control",30,BLANK,StartA(9,"$19"),Get("$dc0e")),
    ("Timer A, 0 : flags",12,BLANK,StartA(0,"$11"),Get("$dc0d","$dc0d")),
    ("Timer A, 1 : count",12,BLANK,StartA(1,"$11"),Get("$dc04")),
    ("Timer B counts A's : count",60,BLANK,Timer("$dc00",3) + Set("$dc06",2) + Set("$dc07",0) + Set("$dc0f","$51") + Set("$dc0e","$11"),Get("$dc06")),
    ("Timer B counts A's : flags",60,BLANK,Timer("$dc00",3) + Set("$dc06",2) + Set("$dc07",0) + Set("$dc0f","$51") + Set("$dc0e","$11"),Get("$dc0d")),
    ("Timer A stopped, and on again",30,BLANK,StartA(20,"$11"),Set("$dc0e",0) + "    ldx $dc04\n" + Set("$dc0e",1) + "    lda $dc04\n    jsr put\n    txa\n    jsr put\n"),
    ("Timer A loaded while it runs",30,BLANK,StartA(20,"$11"),Set("$dc0e","$11") + Get("$dc04","$dc04")),
    ("Timer A's latch changed",40,BLANK,StartA(9,"$11") + Set("$dc04",15),Get("$dc04")),
    ("Timer A's interrupt : when",50,BLANK,FREE + Timer("$dc00",25) + Set("$dc0d","$81") + Set("$dc0e","$19") + "    cli\n",IRQGET),
    ("Interrupt waiting, then masked",50,BLANK,FREE + Timer("$dc00",25) + Set("$dc0d","$81") + Set("$dc0e","$19") + "    #delay 60\n" + Set("$dc0d","$7f") + "    cli\n",IRQGET),
    ("The raster, $D012",70,BLANK,Line(0x20),Get("$d012")),
    ("The raster's bit 8",70,BLANK,Line(0xFF),Get("$d011")),
    ("The last line : $D012",70,BLANK,Line(0xF0) + "    ldx #71\n-   #delay 58\n    dex\n    bne -\n",Get("$d012")),
    ("Raster interrupt's flag",70,BLANK,Set("$d012","$22") + Set("$d019","$ff") + Line(0x21),Get("$d019")),
    ("Raster interrupt : when",70,BLANK,FREE + Set("$d012","$22") + Set("$d019","$ff") + Set("$d01a",1) + Line(0x21) + "    cli\n",IRQGET),
    ("Bad line : the cycles taken",70,SCREEN,FREE + Line(0x32),Get("$dd04","$dd04","$dd04")),
    ("Bad line, writing",70,SCREEN,FREE + Line(0x32),"    inc $0400\n    inc $0400\n" + Get("$dd04")),
    ("Bad line made by $D011",70,BLANK,FREE + Line(0x34),"    lda #$1c\n    sta $d011\n" + Get("$dd04") + Set("$d011","$0b")),
    ("Sprite 0 : the cycles taken",70,BLANK,FREE + Sprites(1,0x18) + Line(0x1A),Get("$dd04","$dd04","$dd04")),
    ("Sprite 3 : the cycles taken",70,BLANK,FREE + Sprites(8,0x18) + Line(0x1A),Get("$dd04","$dd04","$dd04")),
    ("Sprites 0 and 2",70,BLANK,FREE + Sprites(5,0x18) + Line(0x1A),Get("$dd04","$dd04","$dd04")),
    ("Sprites 1 and 7",70,BLANK,FREE + Sprites(0x82,0x18) + Line(0x1A),Get("$dd04","$dd04","$dd04")),
    ("All the sprites",70,BLANK,FREE + Sprites(255,0x18) + Line(0x1A),Get("$dd04","$dd04","$dd04")),
    ("All the sprites, writing",70,BLANK,FREE + Sprites(255,0x18) + Line(0x1A),"    inc $0400\n    inc $0400\n" + Get("$dd04")),
    ("Sprites and a bad line",70,SCREEN,FREE + Sprites(255,0x34) + Line(0x38),Get("$dd04","$dd04","$dd04")),
    ("Sprites 5 to 7 and a bad line",70,SCREEN,FREE + Sprites(0xE0,0x34) + Line(0x38),Get("$dd04","$dd04","$dd04")),
    ("Sprites and a bad line, writing",70,SCREEN,FREE + Sprites(255,0x34) + Line(0x38),"    inc $0400\n    inc $0400\n" + Get("$dd04")),
    ("Sprites and a bad line, jumping",70,SCREEN,FREE + Sprites(255,0x34) + Line(0x38),"    jsr put\n    jsr put\n" + Get("$dd04")),
    ("A sprite's first line",70,BLANK,FREE + Sprites(1,0x20) + Line(0x1F),Get("$dd04","$dd04","$dd04")),
    ("A sprite's last line",70,BLANK,FREE + Sprites(1,0x18) + Line(0x2C),Get("$dd04","$dd04","$dd04")),
    ("Light pen : where, and its flag",70,BLANK,Pen(""),"    ldx #$ef\n    stx $dc01\n" + Get("$d013","$d014","$d019") + PENOFF),
    ("Light pen : only once a frame",20,BLANK,Pen("    ldx #$ef\n    stx $dc01\n    ldy #$ff\n    sty $dc01\n    #delay 100\n    stx $dc01\n"),Get("$d013","$d014") + PENOFF),
    ("Light pen : low as a frame starts",3,BLANK,Pen("    ldx #$ef\n    stx $dc01\n-   bit $d011\n    bpl -\n-   bit $d011\n    bmi -\n"),Get("$d013","$d014") + PENOFF),
    ("Sprites hit each other : when",70,SCREEN,Sprites(3,0x40) + "    lda $d01e\n" + Line(0x40),Get("$d01e")),
]

START = """
    * = $0801
    .word next,10
    .byte $9e
    .text "2061",0
next .word 0
zp = $fb
count = $fd
save = $02
delay .macro
    .if (\\1) % 5 == 1
    ldy #((\\1)-1)/5
    .elsif (\\1) % 5 == 3
    nop
    ldy #((\\1)-3)/5
    .elsif (\\1) % 5 == 0
    nop
    nop
    ldy #((\\1)-5)/5
    .elsif (\\1) % 5 == 2
    nop
    nop
    nop
    ldy #((\\1)-7)/5
    .else
    bit $ea
    ldy #((\\1)-4)/5
    .endif
d1  dey
    bne d1
    .cerror (>d1) != (>*), "a page is crossed"
    .endm
start sei
    lda #$7f
    sta $dc0d
    sta $dd0d
    lda $dc0d
    lda $dd0d
    lda #$35
    sta $01
    lda #0
    sta zp
    ldx #$2e
-   sta $d000,x
    dex
    bpl -
    lda #$1b
    sta $d011
    lda #8
    sta $d016
    lda #$14
    sta $d018
    lda #$60
    sta zp+1
    lda #<handler
    sta $fffe
    lda #>handler
    sta $ffff
    ldx #0
    lda #$ff
-   sta $3f00,x
    inx
    bne -
    ldx #7
    lda #$fc
-   sta $07f8,x
    dex
    bpl -
    ldx #14
    lda #100
-   sta $d000,x
    dex
    dex
    bpl -
    jmp tests
handler pha
    lda $dd04
    sta save+1
    lda $dc0d
    lda #$ff
    sta $d019
    pla
    rti
put sty save
    ldy #0
    sta (zp),y
    ldy save
    inc zp
    bne +
    inc zp+1
+   rts
    .align 256
;   sync : returns at exactly the same cycle of line $13. A place in a line is 0 to 6 cycles out, then
;   0 to 3, 0 to 1, and 0, as each time it is on the edge of a line that decides how long it waits.
sync bit $d011                              ; (Not line $10e)
    bmi sync
    lda #$0e
-   cmp $d012
    bne -
    ldx #$10
-   cpx $d012
    bne -
    inx
    #delay 52
    cpx $d012
    beq +
    nop
    bit $ea
+   inx
    #delay 52
    cpx $d012
    beq +
    bit $ea
+   inx
    #delay 53
    cpx $d012
    beq +
    nop
+   rts
tests
"""

def Test(n,test):
    name,cycles,mode,start,read = test
    return f"""
test{n} .block
    lda #0
    sta count
loop
-   bit $d011
    bpl -
    lda #{mode}
    sta $d011
    lda #0
    sta $d015
    jsr sync
    lda #<(end-2)
    sec
    sbc count
    sta vector+1
    lda #>(end-2)
    sbc #0
    sta vector+2
{start}
vector jmp end
    .fill 100,$c9
    .byte $c5,$ea
end
{read}
    inc count
    lda count
    cmp #{cycles}
    beq +
    jmp loop
+
    .bend
"""

def Build(tests,folder):
    source,program = os.path.join(folder,"t.asm"),os.path.join(folder,"t.prg")
    with open(source,"w") as f:
        f.write(START + "".join(Test(n,t) for n,t in enumerate(tests)) + "done lda #$37\n    sta $01\n    lda #$1b\n    sta $d011\nstop jmp stop\n")
    r = subprocess.run(["64tass","-a","--quiet","--labels=" + os.path.join(folder,"t.lbl"),"-o",program,source],capture_output = True,text = True)
    if r.returncode != 0: sys.exit(r.stderr[:2000])
    for l in open(os.path.join(folder,"t.lbl")):
        if l.split()[0] == "stop": return program,int(l.split("=")[1].strip().replace("$","0x"),0)

def Here(program,folder,frames):
    dump = os.path.join(folder,"here.bin")
    os.makedirs(os.path.join(folder,"store"),exist_ok = True)
    subprocess.run([C128,"-headless","-storage",os.path.join(folder,"store"),"-c64","-speed","0","-load",program,"-frames",str(frames),"-dump",dump],
                   stdout = subprocess.DEVNULL,timeout = 60)
    return open(dump,"rb").read()[RESULTS:]

def Vice(program,stop,folder):
    dump,commands = os.path.join(folder,"vice.bin"),os.path.join(folder,"commands")
    open(commands,"w").write(f'break exec {stop:04x}\ncommand 1 "bsave \\"{dump}\\" 0 {RESULTS:04x} dfff"\n')
    vice = subprocess.Popen([VICE + "/src/x64sc","-config",os.path.join(folder,"rc"),"-directory",f"{VICE}/data/C64:{VICE}/data/DRIVES:{VICE}/data",
                    "-console","-VICIImodel","8565","-sounddev","dummy","-warp","-limitcycles","200000000","-autostartprgmode","1","-moncommands",commands,"-autostart",program],
                   env = dict(os.environ,SDL_VIDEODRIVER = "dummy"),stdout = subprocess.DEVNULL,stderr = subprocess.DEVNULL,stdin = subprocess.DEVNULL)
    end = time.time() + 40
    while time.time() < end and vice.poll() is None and not (os.path.exists(dump) and os.path.getsize(dump) == 0xE000 - RESULTS): time.sleep(0.1)
    vice.kill();vice.wait()                                                 # (It waits for a command.)
    if not os.path.exists(dump): sys.exit("VICE didn't finish")
    return open(dump,"rb").read()

def Main():
    words = [w for w in sys.argv[1:] if w != "-v"]
    tests = [t for t in TESTS if not words or words[0].lower() in t[0].lower()]
    with tempfile.TemporaryDirectory() as folder:
        program,stop = Build(tests,folder)
        with concurrent.futures.ThreadPoolExecutor() as pool:
            one,other = pool.submit(Here,program,folder,sum(t[1] for t in tests) * 2 + 600),pool.submit(Vice,program,stop,folder)
            here,vice = one.result(),other.result()
    at,wrong = 0,0
    for name,cycles,mode,start,read in tests:
        size = cycles * read.count("jsr put")
        a,b = here[at:at + size],vice[at:at + size]
        different = sum(x != y for x,y in zip(a,b))
        wrong += different != 0
        print("{0:38} {1}".format(name,"the same" if different == 0 else "{0} of {1} different".format(different,size)))
        if different and "-v" in sys.argv:                                  # Each : the cycle, here, VICE's
            n = size // cycles
            print("   " + "  ".join("{0}: {1} {2}".format(i,a[i * n:i * n + n].hex(),b[i * n:i * n + n].hex()) for i in range(cycles) if a[i * n:i * n + n] != b[i * n:i * n + n]))
        at += size
    print("{0} of {1} tests are the same as VICE's".format(len(tests) - wrong,len(tests)))
    return wrong != 0

if __name__ == "__main__": sys.exit(Main())

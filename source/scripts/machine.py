#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the Commodore 128 in control.py.
#       Date :      27th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#
# *******************************************************************************************
# *******************************************************************************************

from control import *

NAME = "the Commodore 128"
GREETING = "C128CONTROL"
ROMS = "commodore-128"
HAS = "sound network profile regs load type joy mouse nmi screen"
FRAME_RATE = 985248 / (312 * 63)   # 50.12 frames a second
REGISTERS = ["A","X","Y","S","P","PC","AF","BC","DE","HL","IX","IY","SP","PC","CPU","MMU","COMMON","PORT"]
REGISTER_ROW = [6,8,4]
FLAGS = ("P","NV-BDIZC")
JOYSTICK = { "up":1,"down":2,"left":4,"right":8,"fire":16 }
PLAYERS = { "1":"1","2":"2" }
DRIVES = { "8":"8","9":"9","10":"A","11":"B" }
CART_WORD = "CARTRIDGE"
TYPING = (5,0)
MEMORIES = { "bank":("BANK {0}",None,"one of the 128's, without what is paged over it") }

ALIASES.update({ "bank":"peek bank" }) # Old words for them

MODES = { "c128":"0","c64":"1","z80":"2" }
#
#       The text on the screen, from the picture's own registers.
#
def ScreenLines(link):
    def IO(a): return int(link.Command("IO","{0:X}".format(a)),16)
    if link.Command("SHOW") == "1":                                             # The 8568 : 80 across
        def Register(n):
            link.Command("IO","D600","{0:X}".format(n))
            return IO(0xD601)
        width,height,start,bank = 80,Register(6),Register(12) * 256 + Register(13),4
    else:
        width,height,bank = 40,25,int(link.Command("REGS").split()[16],16) >> 6
        start = (~IO(0xDD00) & 3) * 0x4000 + (IO(0xD018) >> 4) * 0x400
    data = ReadMemory(link,start,width * height,"BANK {0}".format(bank))
    lines = []
    for y in range(height):
        row = [ c & 0x7F for c in data[y * width:(y + 1) * width] ]
        lines.append("".join(chr(c + 0x40) if c < 0x20 else chr(c) if c < 0x40 else chr(c) if 0x41 <= c < 0x5B or 0x61 <= c < 0x7B else "." for c in row).rstrip())
    return lines

def InDrive(link,drive,name = None):                                            # (A drive always has something : a directory, / for none.)
    if name is not None and TakenOut(name): name = "/"
    return Text(link.Command("DISK",drive,*([ Name(name) ] if name is not None else []),timeout = 60))

@Command("cart [name | -]","what cartridge is in, or change it, and restart","media",(0,1))
def Cart(link,storage,words,args):
    ShowIn("cartridge",Text(link.Command(CART_WORD,*[ Given(w) for w in words ],timeout = 60)).replace(",",", "))
    if words: link.Command("RESET")

@Command("reset [c128 | c64 | z80]","reset, and start in a mode (default c128)",words = (0,1))
def ResetCommand(link,storage,words,args):
    if words and words[0] not in MODES: raise ControlError("reset [c128 | c64 | z80]")
    link.Command("RESET",MODES[words[0]] if words else "0")

@Command("show [vic | vdc]","which picture is shown","picture",words = (0,1))
def ShowCommand(link,storage,words,args):
    print("vdc" if link.Command("SHOW",*[ "1" if w == "vdc" else "0" for w in words ]) == "1" else "vic")

@Command("turbo [0|1] [Z80's : 0|1|2]","the 8502's (0 or 1) and the Z80's (0 real, 1 4MHz, 2 turbo)",words = (0,2))
def TurboCommand(link,storage,words,args):
    cpu,z = link.Command("TURBO",*words).split()
    print("8502 : {0}, Z80 : {1}".format("turbo" if cpu == "1" else "real",("real","4MHz","turbo")[int(z)]))

@Command("io <address> [value]","read a chip's register, or write it","memory",words = (1,2))
def IoCommand(link,storage,words,args):
    print(link.Command("IO",*[ "{0:X}".format(Number(w)) for w in words ]))

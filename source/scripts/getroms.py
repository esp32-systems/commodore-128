# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      getroms.py
#       Purpose :   Copies the C128's ROMs from VICE's data into one file, if they are the right ones.
#       Date :      24th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 getroms.py <vice/data directory> <output>
#
import hashlib,os,sys

ROMS = [                                                                            # In the order main.c has them
    ("C128/basiclo-318018-04.bin",16384,"d53a7884404f7d18ebd60dd3080c8f8d71067441"),
    ("C128/basichi-318019-04.bin",16384,"c4fb4a714e48a7bf6c28659de0302183a0e0d6c0"),
    ("C128/kernal-318020-05.bin",16384,"ceb6e1a1bf7e08eb9cbc651afa29e26adccf38ab"),
    ("C128/chargen-390059-01.bin",8192,"29ed066d513f2d5c09ff26d9166ba23c2afb2b3f"),
    ("C128/basic64-901226-01.bin",8192,"79015323128650c742a3694c9429aa91f355905e"),
    ("C128/kernal64-901227-03.bin",8192,"1d503e56df85a62fee696e7618dc5b4e781df1bb"),
    ("DRIVES/dos1541-325302-01+901229-05.bin",16384,"ab16f56989b27d89babe5f89c5a8cb3da71a82f0"),
]

whole = b""
for name,size,sha in ROMS:
    data = open(os.path.join(sys.argv[1],name),"rb").read()
    if len(data) != size or hashlib.sha1(data).hexdigest() != sha: sys.exit("{0} isn't the right ROM".format(name))
    whole += data
os.makedirs(os.path.dirname(sys.argv[2]),exist_ok = True)
open(sys.argv[2],"wb").write(whole)
print("{0} ROMs, {1} bytes".format(len(ROMS),len(whole)))

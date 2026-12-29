# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      getroms.py
#       Purpose :   Copies the C128's ROMs from VICE's data, if they are the right ones.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 getroms.py <vice's data directory> [directory]
#
#       The second is build/roms/commodore-128 if not given, where the PC's emulator looks as well as in
#       /systems/roms/commodore-128 on its storage. "control.py roms" sends them from there to the SD card. Any that
#       aren't there, or aren't right, are listed : the rest are still copied. See documents/roms.md.
#
import hashlib,os,sys

TARGET = os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../build/roms/commodore-128")
ROMS = {                                                                        # SHA-256 of each
    "C128/basiclo-318018-04.bin":"ccb0d516219f12857fef3ae7409fff072e47b9480d7eafb5eea7e0b188c958f5",
    "C128/basichi-318019-04.bin":"121b7c7f15f9b72e83f293f8fb3c4686730ee02359cea71d18a72c6f489cd2d7",
    "C128/kernal-318020-05.bin":"64ed21ad31da2840aa90eab70c6ed4731f63268a1b3c5cf85273e28d6cfa6d4d",
    "C128/chargen-390059-01.bin":"f08d8f525b44f5cbb3f5776739fcdff737886e1813f1eb7a20aedb128db1d4a8",
    "C128/basic64-901226-01.bin":"89878cea0a268734696de11c4bae593eaaa506465d2029d619c0e0cbccdfa62d",
    "C128/kernal64-901227-03.bin":"83c60d47047d7beab8e5b7bf6f67f80daa088b7a6a27de0d7e016f6484042721",
    "DRIVES/dos1541-325302-01+901229-05.bin":"d1d45afb46fd4e2b48d93ca367b889d75654a3b7acf73044e51f6d880c09369e",
}

if len(sys.argv) < 2: sys.exit("getroms.py <vice's data directory> [directory]")
target = sys.argv[2] if len(sys.argv) > 2 else TARGET
os.makedirs(target,exist_ok = True)
bad = 0
for name,sha in ROMS.items():
    try: data = open(os.path.join(sys.argv[1],name),"rb").read()
    except OSError: data = b""
    if hashlib.sha256(data).hexdigest() != sha:
        print("{0} {1}".format(name,"isn't the right ROM" if data else "isn't there"));bad += 1
        continue
    with open(os.path.join(target,os.path.basename(name)),"wb") as f: f.write(data)
print("{0} of {1} ROMs, in {2}".format(len(ROMS) - bad,len(ROMS),target))
sys.exit(1 if bad else 0)

"""Optional local PS2 disc image. Run with Python 3 and pycdlib installed."""
from pathlib import Path
import hashlib
import argparse
import io
import pycdlib

parser = argparse.ArgumentParser()
parser.add_argument("elf", type=Path)
parser.add_argument("rom", type=Path)
parser.add_argument("out", type=Path)
args = parser.parse_args()
if args.rom.stat().st_size != 65552 or hashlib.sha256(args.rom.read_bytes()).hexdigest() != "540ae932219bb24f4b290c80e7e87ea33e9c8305704229b2aad02dc5e517ad11":
    parser.error("Se necesita Adventure Island Classic (Europe).nes")
if args.elf.read_bytes()[:4] != b"\x7fELF":
    parser.error("ELF no válido")
cnf = b"BOOT2 = cdrom0:\\DELUXE.ELF;1\r\nVER = 1.00\r\nVMODE = NTSC\r\n"
iso = pycdlib.PyCdlib()
iso.new(interchange_level=1, sys_ident="PLAYSTATION", vol_ident="AIDELUXE")
iso.add_fp(io.BytesIO(cnf), len(cnf), iso_path="/SYSTEM.CNF;1")
iso.add_file(str(args.elf), iso_path="/DELUXE.ELF;1")
iso.add_file(str(args.rom), iso_path="/ISLAND.NES;1")
with args.out.open("xb") as output:
    iso.write_fp(output)
iso.close()

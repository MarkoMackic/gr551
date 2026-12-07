#!/usr/bin/python

import sys
import os
import binascii
import struct
from os import path

assert len(sys.argv) == 3, "must be 2 params, (w)rite/(v)erify and flash file location"

mode = sys.argv[1]
flash_file = sys.argv[2]

flash_offset = 0x1000000

flash_file_contents  = None

with open(flash_file, 'rb') as f:
    flash_file_contents = f.read()

assert flash_file_contents is not None, "something went wrong"

flash_file_contents = bytearray(flash_file_contents)

binary_size, = struct.unpack('<I', flash_file_contents[:4])
file_checksum, = struct.unpack('<I', flash_file_contents[4:8])
load_addr, = struct.unpack('<I', flash_file_contents[8:12])
run_addr, = struct.unpack('<I', flash_file_contents[12:16])

assert load_addr == run_addr, "load_addr = run_addrs seems to be the case"

actual_checksum = sum(flash_file_contents[load_addr - flash_offset:load_addr + binary_size - flash_offset]) & 0xFFFFFFFF

if mode == 'w':
    if actual_checksum == file_checksum:
        print("checksum is already fine")
        exit(0)

    flash_file_contents[4:8] = struct.pack('<I', actual_checksum)
    
    filename = path.basename(flash_file)
    dirname = path.dirname(flash_file)
    os.rename(path.join(dirname, filename), path.join(dirname, filename + ".old"))
    with open(flash_file, "wb+") as f:
        f.write(flash_file_contents)
    
else:
    print("checksum ok" if file_checksum == actual_checksum else "checksum not ok")

import serial
import struct
import os
import binascii
import sys
import configparser
from contextlib import nullcontext

assert len(sys.argv) >= 2 and len(sys.argv) <= 3, "only config file should be passed, or config file and section name"
assert os.path.exists(sys.argv[1]), "config file must exist"

cfg = configparser.ConfigParser()
cfg.read(sys.argv[1])

section = 'DEFAULT'
if(len(sys.argv) > 2) and cfg.has_section(sys.argv[2]):
    section = sys.argv[2]


port = cfg.get(section, 'port');
addr_start = int.from_bytes(binascii.unhexlify(cfg.get(section, 'addr_start').split("x")[-1]))
addr_end = int.from_bytes(binascii.unhexlify(cfg.get(section, 'addr_end').split("x")[-1]))
out = cfg.get(section, 'out')
#cmd = cfg.get(section, 'cmd')
is_stdout = out.strip() == "stdout"

assert addr_end >= addr_start, "end address must be larger or equal"

def readmem(ser):
    b = struct.pack('<BII', 0, addr_start, addr_end);
    ser.write(b)
    bw = 0
    with open(out, 'wb+') if not is_stdout else  nullcontext(sys.stdout) as f:
        while bw != addr_end - addr_start + 1:
            bytes_read = ser.read_all()
            if not len(bytes_read):
                continue
            bw += len(bytes_read)
            if(is_stdout):
                f.write(bytes_read.hex())
                continue
            f.write(bytes_read)


def readpc(ser):
    b = struct.pack('<BB', 1, 15)
    ser.write(b)
    ser.timeout = 0.1
    out = ser.read(4)
    ser.timeout = None
    print(hex(struct.unpack_from("<I",out)[0]))

cmd_arr = {
    "readmem": readmem,
    "readpc": readpc
}

with serial.Serial(port, 115200) as ser:
    while True:
        cmd_arr[input("enter cmd")](ser)
        print()
    
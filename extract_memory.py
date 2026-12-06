import serial
import struct
import os
import binascii
from time import sleep

port = os.environ["EM_SERIAL"] if "EM_SERIAL" in os.environ and os.environ["EM_SERIAL"] else input('Enter serial: ')
addr_start = int.from_bytes(binascii.unhexlify(input("Enter start addr: ").split("x")[-1]))
addr_end = int.from_bytes(binascii.unhexlify(input("Enter end addr: ").split("x")[-1]))
filename = input("enter filename to save to: ")

assert addr_end >= addr_start, "end address must be larger or equal"

with serial.Serial('/dev/ttyACM0', 115200) as ser:
    b = struct.pack('<II', addr_start, addr_end);
    ser.write(b)
    bw = 0
    with open(filename, 'wb+') as f:
        while bw != addr_end - addr_start + 1:
            bytes_read = ser.read_all()
            if not len(bytes_read):
                continue
            bw += len(bytes_read)
            f.write(bytes_read)

#!/usr/bin/env python

from re import A

import os
import binascii
import sys
import configparser
from debugger import serial_device

assert len(sys.argv) >= 2 and len(sys.argv) <= 3, "only config file should be passed, or config file and section name"
assert os.path.exists(sys.argv[1]), "config file must exist"

cfg = configparser.ConfigParser()
cfg.read(sys.argv[1])

section = 'DEFAULT'
if(len(sys.argv) > 2) and cfg.has_section(sys.argv[2]):
    section = sys.argv[2]


port = cfg.get(section, 'port');
addr_start = int.from_bytes(binascii.unhexlify(cfg.get(section, 'flash_start_addr').split("x")[-1]))
dump_size = int.from_bytes(binascii.unhexlify(cfg.get(section, 'flash_dump_size').split("x")[-1]))
out = cfg.get(section, 'out')
#cmd = cfg.get(section, 'cmd')
is_stdout = out.strip() == "stdout"


def readmem(dbgr: serial_device.SerialDebugger):
    for b in dbgr.read_memory(addr_start, dump_size):
        print(b.hex())


def readpc(dbgr: serial_device.SerialDebugger):
    print(hex(dbgr.get_register_value(15)))
    

def writepc(dbg: serial_device.SerialDebugger):
    dbgr.set_register_value(15, int.from_bytes(binascii.unhexlify(input("ENter pc hex: ").split("x")[-1])))

def run(dbg: serial_device.SerialDebugger):
    dbgr.run()

def simpleprog(dbg: serial_device.SerialDebugger):
    # shuffles between green and red led on board
    with open("test_asm_blink/blink_leds", "rb") as f:
        program = f.read()
        dbg.load_simple_program_and_run(0x800000, program)

def halt(dbgr: serial_device.SerialDebugger):
    dbgr.halt()

def wait_halted(dbg: serial_device.SerialDebugger):
    dbgr.wait_halted()


cmd_arr = {
    "readmem": readmem,
    "readpc": readpc,
    "writepc": writepc,
    "simpleprog": simpleprog,
    "run": run,
    "halt": halt,
    "wait_halted": wait_halted
}


with serial_device.SerialDebugger.create(port) as dbgr:
    while True:
        cmd_arr[input("enter cmd: ")](dbgr)
        print()    

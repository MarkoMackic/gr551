from contextlib import contextmanager
from enum import Enum
from typing import Iterable
from serial import Serial
from time import sleep
import struct
import itertools
import ctypes

class Command(Enum):
    READ_MEM = 0x00
    READ_REGISTER = 0x01
    WRITE_MEM = 0x02
    WRITE_REGISTER = 0x03
    CMD_HALT = 0x04
    CMD_RUN = 0x05
    CMD_WAIT_HALT = 0x06

    def __get__(self, instance, owner):
        return self.value

def batch(iteration, batchSize):
    items = []
    for item in iteration:
        items.append(item)
        if len(items) == batchSize:
            yield items
            items = []
    if items:
        yield items


class SerialDebugger:

    def __init__(self, serial: Serial):
        self.serial = serial

    @contextmanager
    @staticmethod
    def create(port: str, baud: int = 115200):
        with Serial(port, baud) as serial:
            serial.original_write = serial.write
            def clear_serial_before_write(*args,**kwargs):
                serial.reset_input_buffer()
                serial.reset_output_buffer()
                print(args)
                serial.original_write(struct.pack(*args,**kwargs));

            serial.write = clear_serial_before_write

            yield SerialDebugger(serial)

    @contextmanager
    def _with_serial_timeout(self, rt = .1, wt = .1):
        try:
            self.serial.timeout = rt
            self.serial.write_timeout = wt
            yield
        finally:
            self.serial.timeout = None
            self.serial.write_timeout = None


    def read_memory(self, addr, num_bytes, chunk_size = 1024) -> Iterable[bytes]:
        # we'll read chunks as we get them, yield
        n = 0
        with self._with_serial_timeout(rt=None):
            self.serial.write("<BII", Command.READ_MEM, addr, num_bytes)
            while n != num_bytes:
                to_read = min(num_bytes - n, chunk_size)
                bytes_read = self.serial.read(to_read)
                assert len(bytes_read) == to_read, f"should be good {bytes_read} != {to_read}"
                n+=to_read
                yield bytes_read

    def write_memory(self, addr, num_bytes, content: Iterable[bytes]):
        # with self._with_serial_timeout(wt=None):
        self.serial.write("<BII", Command.WRITE_MEM, addr, num_bytes)
        for c in content:
            self.serial.original_write(c)
            num_bytes-=len(c) if isinstance(c, bytes) else 1 #probably char
        while(self.serial.out_waiting != 0):
            print("HERE")
            sleep(.1)


        assert num_bytes == 0, "all content must be delivered, not less, not more"

    def make_sure_memory(self, addr, num_bytes, content):
        to_write = None
        if isinstance(content, bytes):
            to_write = content
        elif isinstance(content, Iterable):
            to_write = b''.join(content)
        else:
            raise RuntimeError("yo")

        self.write_memory(addr, num_bytes, content)
        read = b''.join(self.read_memory(addr, num_bytes))
        assert to_write == read

    def chunked(self, b:bytes):
        for i in range(0, len(b), 1024):
            yield b[i:min(len(b), i+1024)]

    def get_register_value(self, reg_num):
        with self._with_serial_timeout():
            self.serial.write("<BB", Command.READ_REGISTER, reg_num)
            return struct.unpack("<I", self.serial.read(4))[0]

    def set_register_value(self, reg_num, value):
        self.serial.write("<BBI", Command.WRITE_REGISTER, reg_num, value)

    def make_sure_register_value(self, reg_num, value):
        while self.get_register_value(reg_num) != value:
            self.set_register_value(reg_num, value)
            sleep(.1)

    def wait_halted(self):
        with self._with_serial_timeout(rt=10):
            self.serial.write("<B", Command.CMD_WAIT_HALT)
            assert self.serial.read(1) == 1 # halt success


    def halt(self):
        self.serial.write("<B", Command.CMD_HALT)

    def run(self):
        self.serial.write("<B", Command.CMD_RUN)

    def load_simple_program_and_run(self, ram_begin_addr, program:bytes):
        # load memory,
        # verify memory
        # set pc to begginging ( thumb mode )
        # set sp to ram end
        self.write_memory(ram_begin_addr, len(program), self.chunked(program))
        sleep(1)
        bytes_readout = b''.join([x for x in self.read_memory(ram_begin_addr, len(program))])
        print(bytes_readout)
        assert bytes_readout == program
        print("is ok")
        sleep(1)
        while self.get_register_value(13) != 0x820000:
            self.set_register_value(13, 0x820000) # pc thumb mode
            sleep(1)

        while self.get_register_value(15) != ram_begin_addr:
            self.set_register_value(15, ram_begin_addr) # pc thumb mode
            sleep(1)
        self.run()
        sleep(1)


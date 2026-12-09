from contextlib import contextmanager
from enum import Enum
from typing import Iterable
from serial import Serial
from time import sleep
import struct

class Command(Enum):
    READ_MEM = 0x00
    READ_REGISTER = 0x01
    WRITE_MEM = 0x02
    WRITE_REGISTER = 0x03

    def __get__(self, instance, owner):
        return self.value

class SerialDebugger:

    def __init__(self, serial: Serial):
        self.serial = serial
        
    @contextmanager
    @staticmethod
    def create(port: str, baud: int = 115200):
        with Serial(port, baud) as serial:
            serial._orig_write = serial.write
            def clear_serial_before_write(b):
                serial.reset_input_buffer()
                serial.reset_output_buffer()
                serial._orig_write(b);
            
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

    
    def get_memory_view(self, addr, num_bytes, chunk_size = 1024) -> Iterable[bytes]:
        # we'll read chunks as we get them, yield
        n = 0
        with self._with_serial_timeout(rt=None):
            self.serial.write(struct.pack("<BII", Command.READ_MEM, addr, num_bytes))
            while n != num_bytes:
                to_read = min(num_bytes - n, chunk_size)
                bytes_read = self.serial.read(to_read)
                assert len(bytes_read) == to_read, f"should be good {bytes_read} != {to_read}"
                n+=to_read
                yield bytes_read

    def write_memory(self, addr, num_bytes, content: Iterable[bytes]):
        with self._with_serial_timeout(wt=.2):
            self.serial.write(struct.pack("<BII", Command.WRITE_MEM, addr, num_bytes))
            for c in content:
                self.serial.write(c)
                num_bytes-=len(c)
                while(self.serial.out_waiting != 0):
                    sleep(.001) 

        assert num_bytes == 0, "all content must be delivered, not less, not more"                

    def get_register_value(self, reg_num):
        with self._with_serial_timeout():
            self.serial.write(struct.pack("<BB", Command.READ_REGISTER, reg_num))
            return struct.unpack("<I", self.serial.read(4))[0]
    
    def set_register_value(self, reg_num, value):
        self.serial.write(struct.pack("<BBI", Command.READ_REGISTER, reg_num, value))


    def wait_halted(self):
        pass

    def halt(self):
        pass




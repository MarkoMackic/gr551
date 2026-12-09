#!/usr/bin/env python

from contextlib import contextmanager
import os
from elftools.elf.elffile import ELFFile
from elftools.elf.sections import NullSection
class FLM:
    def __init__(self, fPath):
        assert os.path.exists(fPath)
        self.fPath = fPath

    @contextmanager
    def get_raw_file(self):
        with open(self.fPath, 'rb') as f:
            yield ELFFile(f)

    def get_filtered_sections(self):
        with self.get_raw_file() as f:
            return list(filter(lambda x: x.name.find("Prg") != -1  or isinstance(x, NullSection) ,  f.iter_sections()))

if __name__ == "__main__":
    file = FLM("flm/GR5XXX16MBJFlash.flm") 
    # extract sections, use serialdebugger to load and run

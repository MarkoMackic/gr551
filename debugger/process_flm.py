#!/usr/bin/env python

from contextlib import contextmanager
from multiprocessing import context
from pprint import pprint
from elftools.elf.elffile import ELFFile
from elftools.elf.sections import Section, Symbol, SymbolTableSection, NullSection

from serial_device import SerialDebugger

class FLM:
    def __init__(self, f):
        self.file = ELFFile(f)

    @contextmanager
    @staticmethod
    def in_ctx(fPath):
        with open(fPath, 'rb') as f:
            yield FLM(f)


    def _get_filtered_sections(self):
        return list(filter(lambda x: x.name.find("Prg") != -1 and not isinstance(x, NullSection), self.file.iter_sections()))

    def get_upload_bytes(self) -> bytes:
        filtered_sections = self._get_filtered_sections()
        # check they are one next to other
        assert len(filtered_sections) > 0, "must be at least 1 section"

        for i in range(1, len(filtered_sections)):
            assert filtered_sections[i-1]['sh_addr'] + filtered_sections[i-1]['sh_size'] == filtered_sections[i]['sh_addr'], "must be contiguous memory block"

        return b''.join([s.data() for s in filtered_sections])

    # seems we already get thumb addr
    def get_function_offset(self, symbol_name):
        symtab: SymbolTableSection = self.file.get_section_by_name('.symtab')
        symbol: Symbol = symtab.get_symbol_by_name(symbol_name)[0]
        e = symbol.entry
        assert e['st_info']['type'] == 'STT_FUNC' and e['st_info']['bind'] == 'STB_GLOBAL'
        return symbol.entry['st_value']

if __name__ == "__main__":
    with FLM.in_ctx("flm/GR5XXX16MBJFlash.flm") as file:
        with SerialDebugger.create("/dev/ttyACM0") as sd:
            print(hex(sd.get_register_value(15)))
            input("wait")
            sd.make_sure_register_value(13, 0x820000)
            sd.make_sure_memory(0x800000, 2, b'\x00\xbe') # bkpt 0 , halts the core
            sd.make_sure_register_value(14, 0x8000001) # thumb mode bkpt
            bin = file.get_upload_bytes()
            bin_base_addr = 0x800004
            sd.make_sure_memory(bin_base_addr, len(bin), bin)
            input("hello")

    # extract sections, use serialdebugger to load and run

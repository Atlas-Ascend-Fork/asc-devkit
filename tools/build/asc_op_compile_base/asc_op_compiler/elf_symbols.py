#!/usr/bin/python
# -*- coding: utf-8 -*-
# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
"""Read defined weak function names for SK object localization."""

import os
import struct

ELFCLASS64 = 2
ET_REL = 1
SHT_SYMTAB = 2
SHT_STRTAB = 3
SHN_UNDEF = 0
SHN_LORESERVE = 0xFF00
SHN_XINDEX = 0xFFFF
STB_WEAK = 2
STT_FUNC = 2


class _ElfReader:
    """Read ELF64 symbol names needed by SK localization, without rewriting the object.

    Numeric encodings and record layouts follow the ELF gABI definitions
    for the ELF header, section headers and symbol table entries.
    """

    def __init__(self, data):
        self.data = data
        # Elf64_Ehdr is 64 bytes; e_ident[4:7] holds class, byte order and version.
        if len(data) < 64 or data[:4] != b"\x7fELF" or data[4] != ELFCLASS64:
            raise ValueError("expected an ELF64 object")
        if data[5] not in (1, 2) or data[6] != 1:
            raise ValueError("unsupported ELF encoding or version")
        self.endian = "<" if data[5] == 1 else ">"
        # ELF64 header byte offsets: e_type=16, e_shoff=40, e_shentsize/e_shnum=58/60.
        if self.unpack("H", 16)[0] != ET_REL:
            raise ValueError("expected a relocatable ELF object")
        self.section_offset = self.unpack("Q", 40)[0]
        self.section_size, count = self.unpack("HH", 58)
        if self.section_size < 64 or self.section_offset == 0:
            raise ValueError("missing or invalid section header table")
        if count == 0:
            # Extended section counts are stored in section header 0's sh_size (+32).
            count = self.unpack("Q", self.section_offset + 32)[0]
        self.region(self.section_offset, count * self.section_size)
        # Elf64_Shdr: name, type, flags, address, offset, size, link, info, alignment, entry size.
        self.sections = [self.unpack("IIQQQQIIQQ", self.section_offset + i * self.section_size) for i in range(count)]

    def region(self, offset, size):
        """Read a byte range only after checking it fits within the object."""
        data_size = len(self.data)
        invalid_offset = offset < 0 or offset > data_size
        invalid_size = size < 0 or size > data_size - offset
        if invalid_offset or invalid_size:
            raise ValueError("ELF data extends beyond the object")
        end = offset + size
        return self.data[offset:end]

    def unpack(self, fmt, offset):
        """Decode a record at a file byte offset using the object's byte order."""
        parser = struct.Struct(self.endian + fmt)
        return parser.unpack(self.region(offset, parser.size))

    def weak_function_symbols(self):
        """Yield defined weak function names from symbol table sections."""
        for section in self.sections:
            if section[1] != SHT_SYMTAB:
                continue
            yield from self._symbol_table(section)

    def _symbol_table(self, section):
        # sh_offset/sh_size locate entries; sh_link identifies their string table.
        # sh_entsize gives the stride; each Elf64_Sym record needs at least 24 bytes.
        offset, size, strings_index, entry_size = section[4], section[5], section[6], section[9]
        if entry_size < 24 or size % entry_size or strings_index >= len(self.sections):
            raise ValueError("invalid symbol table layout")
        self.region(offset, size)
        strings = self.sections[strings_index]
        if strings[1] != SHT_STRTAB:
            raise ValueError("symbol table does not reference a string table")
        names = self.region(strings[4], strings[5])
        for pos in range(offset, offset + size, entry_size):
            # Elf64_Sym: name, info, other, section index, value, size (I/B/B/H/Q/Q).
            name_offset, info, _, section_index, _, _ = self.unpack("IBBHQQ", pos)
            is_regular_section = SHN_UNDEF < section_index < SHN_LORESERVE
            # SHN_XINDEX denotes a definition; objcopy resolves its extended section index.
            is_defined = is_regular_section or section_index == SHN_XINDEX
            # st_info packs binding in the high nibble and symbol type in the low nibble.
            if info >> 4 != STB_WEAK or info & 0xF != STT_FUNC or not is_defined:
                continue
            if name_offset >= len(names):
                raise ValueError("invalid symbol name offset")
            end = names.find(b"\0", name_offset)
            if end < 0:
                raise ValueError("unterminated symbol name")
            if end > name_offset:
                yield os.fsdecode(names[name_offset:end])


def read_weak_func_symbols(obj_file):
    """Return defined WEAK FUNC names; leave other symbols to the linker."""
    try:
        with open(obj_file, "rb") as source:
            return sorted(set(_ElfReader(source.read()).weak_function_symbols()))
    except (ValueError, OSError) as error:
        raise ValueError(f"Cannot read ELF symbols from {obj_file}: {error}") from error

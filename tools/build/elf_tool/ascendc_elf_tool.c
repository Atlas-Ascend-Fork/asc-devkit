/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*!
 * \file elf_tool.c
 * \brief
 */

#include "ascendc_elf_tool.h"

// Check whether the elf file is valid.
#if !defined(UT_TEST) && !defined(ST_TEST)
static int32_t ElfHeaderCheck(uint8_t* elf, size_t elfSize, bool checkProgHeader)
#else
int32_t ElfHeaderCheck(uint8_t* elf, size_t elfSize, bool checkProgHeader)
#endif
{
    if (elf == NULL) {
        printf("[Error] input elf buffer is NULL.\n");
        return ELF_ERR_NULL_POINTER;
    }
    // check elf min size
    if (elfSize < sizeof(Elf_Ehdr)) {
        printf("[Error] elf file size %zu is too small!\n", elfSize);
        return ELF_ERR_BUFFER_TOO_SMALL;
    }

    if (elf[EI_CLASS] != ELFCLASS64) {
        printf("[Error] elf CLASS %u\n", elf[EI_CLASS]);
        return ELF_ERR_NOT_64BIT;
    }

    // check keyword e_phoff
    if (!checkProgHeader) {
        Elf_Ehdr header;
        if (memcpy_s(&header, sizeof(header), elf, sizeof(header)) != EOK) {
            printf("[Error] failed to copy ELF header while checking program header.\n");
            return ELF_ERR_UNEXPECTED_PROG_HEADER;
        }
        if (header.e_phoff != 0) {
            printf("[Error] ELF contains an unexpected program header.\n");
            return ELF_ERR_UNEXPECTED_PROG_HEADER;
        }
    }
    return ELF_SUCCESS;
}

static bool SectionFits(const Elf_Shdr* section, size_t elfSize)
{
    return section->sh_offset <= elfSize && section->sh_size <= elfSize - section->sh_offset;
}

static bool FindKernelSection(const uint8_t* elf, size_t elfSize, Elf_Shdr* kernel)
{
    Elf_Ehdr eh;
    if (memcpy_s(&eh, sizeof(eh), elf, sizeof(eh)) != EOK) {
        printf("[Error] ElfAddSection: failed to copy ELF header.\n");
        return false;
    }
    if (eh.e_shentsize < sizeof(Elf_Shdr) || eh.e_shoff > elfSize ||
        eh.e_shnum > (elfSize - eh.e_shoff) / eh.e_shentsize || eh.e_shstrndx >= eh.e_shnum) {
        printf("[Error] ElfAddSection: ELF section header table is invalid.\n");
        return false;
    }

    const uint8_t* table = elf + eh.e_shoff;
    Elf_Shdr names;
    if (memcpy_s(&names, sizeof(names), table + (size_t)eh.e_shstrndx * eh.e_shentsize, sizeof(names)) != EOK) {
        printf("[Error] ElfAddSection: failed to read the ELF section-name header.\n");
        return false;
    }
    if (names.sh_type == SHT_NOBITS) {
        printf("[Error] ElfAddSection: ELF section-name table has no file data.\n");
        return false;
    }
    if (!SectionFits(&names, elfSize)) {
        printf("[Error] ElfAddSection: ELF section-name table exceeds the file boundary.\n");
        return false;
    }

    static const char prefix[] = ".ascend.kernel";
    for (size_t i = 0; i < eh.e_shnum; ++i) {
        Elf_Shdr section;
        if (memcpy_s(&section, sizeof(section), table + i * eh.e_shentsize, sizeof(section)) != EOK) {
            printf("[Error] ElfAddSection: failed to read ELF section header %zu.\n", i);
            return false;
        }
        if (section.sh_type == SHT_NOBITS) {
            continue;
        }
        if (section.sh_name >= names.sh_size) {
            printf("[Error] ElfAddSection: ELF section %zu has an invalid section name offset.\n", i);
            return false;
        }
        if (names.sh_size - section.sh_name >= sizeof(prefix) - 1 &&
            memcmp(elf + names.sh_offset + section.sh_name, prefix, sizeof(prefix) - 1) == 0) {
            if (!SectionFits(&section, elfSize)) {
                printf("[Error] ElfAddSection: .ascend.kernel section exceeds the file boundary.\n");
                return false;
            }
            if (section.sh_size < sizeof(struct AscendKernelHeader)) {
                printf("[Error] ElfAddSection: .ascend.kernel section is smaller than its header.\n");
                return false;
            }
            *kernel = section;
            return true;
        }
    }
    printf("[Error] ElfAddSection: .ascend.kernel section was not found.\n");
    return false;
}

size_t ElfAddSection(
    uint8_t* elf, size_t elfSize, uint8_t* jit, size_t jitSize, uint8_t* sec, size_t secSize, uint32_t type)
{
    if (ElfHeaderCheck(elf, elfSize, false) != ELF_SUCCESS) {
        return 0;
    }
    Elf_Shdr kernel;
    if (jit == NULL) {
        printf("[Error] ElfAddSection: output JIT buffer is NULL.\n");
        return 0;
    }
    if (sec == NULL) {
        printf("[Error] ElfAddSection: input section buffer is NULL.\n");
        return 0;
    }
    if (elfSize > jitSize) {
        printf("[Error] ElfAddSection: output JIT buffer size %zu is smaller than ELF size %zu.\n", jitSize, elfSize);
        return 0;
    }
    if (!FindKernelSection(elf, elfSize, &kernel)) {
        return 0;
    }

    const uint8_t* section = elf + kernel.sh_offset;
    struct AscendKernelHeader header;
    uint32_t record[ASCEND_KERNEL_HEADER_CNT];
    size_t offset = sizeof(header);
    if (memcpy_s(&header, sizeof(header), section, sizeof(header)) != EOK) {
        printf("[Error] ElfAddSection: failed to read the .ascend.kernel header.\n");
        return 0;
    }
    if (header.version != 1) {
        printf("[Error] ElfAddSection: .ascend.kernel version %u is invalid.\n", header.version);
        return 0;
    }
    if (header.typeCnt > (kernel.sh_size - offset) / sizeof(record)) {
        printf("[Error] ElfAddSection: .ascend.kernel type count exceeds the section boundary.\n");
        return 0;
    }

    // Validate all records before updating the first matching payload.
    size_t payloadOffset = 0;
    for (uint32_t i = 0; i < header.typeCnt; ++i) {
        if (offset > kernel.sh_size || kernel.sh_size - offset < sizeof(record)) {
            printf("[Error] ElfAddSection: .ascend.kernel record %u exceeds the section boundary.\n", i);
            return 0;
        }
        if (memcpy_s(record, sizeof(record), section + offset, sizeof(record)) != EOK) {
            printf("[Error] ElfAddSection: failed to read .ascend.kernel record %u.\n", i);
            return 0;
        }
        offset += sizeof(record);
        size_t secLen = record[ASCEND_KERNEL_SECTION_LEN_POS];
        if (secLen > kernel.sh_size - offset) {
            printf("[Error] ElfAddSection: .ascend.kernel record %u payload exceeds the section boundary.\n", i);
            return 0;
        }
        if (record[0] == type && payloadOffset == 0) {
            if (secSize > record[ASCEND_KERNEL_FILE_LEN_POS] || secSize > secLen) {
                printf(
                    "[Error] ElfAddSection: section type %u has insufficient payload capacity for %zu bytes.\n", type,
                    secSize);
                return 0;
            }
            payloadOffset = offset;
        }
        offset += secLen;
    }

    if (memcpy_s(jit, jitSize, elf, elfSize) != EOK) {
        printf("[Error] ElfAddSection: failed to copy ELF data to the output JIT buffer.\n");
        return 0;
    }
    if (payloadOffset != 0) {
        size_t capacity = kernel.sh_size - payloadOffset;
        if (memcpy_s(jit + kernel.sh_offset + payloadOffset, capacity, sec, secSize) != EOK) {
            printf("[Error] ElfAddSection: failed to copy the section payload into .ascend.kernel.\n");
            return 0;
        }
    }
    return elfSize;
}

int32_t ElfGetSymbolOffset(uint8_t* elf, size_t elfSize, const char* symbolName, size_t* offset, size_t* size)
{
    if (ElfHeaderCheck(elf, elfSize, true) != ELF_SUCCESS) {
        return ELF_NO_TABLE;
    }
    size_t symbolNameLen = strnlen(symbolName, MAX_SYMNAME_LEN);
    Elf_Ehdr* eh = (Elf_Ehdr*)elf;
    char* sec_header_tab = (char*)(elf + eh->e_shoff);
    Elf_Shdr* sh_sym_tab = NULL;
    Elf_Shdr* sh_str_tab = NULL;
    char* sh_strtbl = (char*)(((Elf_Shdr*)(sec_header_tab + eh->e_shentsize * eh->e_shstrndx))->sh_offset + elf);
    for (int i = 0; i < eh->e_shnum; i++) {
        Elf_Shdr* sh = (Elf_Shdr*)(sec_header_tab + eh->e_shentsize * i);
        char* sh_name = sh_strtbl + sh->sh_name;
        if (sh->sh_type == SHT_NOBITS) {
            continue;
        }
        if (strncmp(sh_name, ".symtab", 0x8) == 0) {
            sh_sym_tab = sh;
        } else if (strncmp(sh_name, ".strtab", 0x8) == 0) {
            sh_str_tab = sh;
        }
    }
    if (sh_sym_tab == NULL || sh_str_tab == NULL) {
        return ELF_NO_TABLE;
    }
    Elf64_Sym* sym_tab = (Elf64_Sym*)(elf + sh_sym_tab->sh_offset);
    char* str_tab_addr = (char*)(elf + sh_str_tab->sh_offset);
    int symbol_count = (int)(sh_sym_tab->sh_size / sizeof(Elf64_Sym));
    for (int i = 0; i < symbol_count; i++) {
        if (strncmp(sym_tab[i].st_name + str_tab_addr, symbolName, symbolNameLen + 1) == 0) {
            Elf_Shdr* sh = (Elf_Shdr*)(sec_header_tab + eh->e_shentsize * sym_tab[i].st_shndx);
            *offset = sym_tab[i].st_value - sh->sh_addr + sh->sh_offset;
            *size = sym_tab[i].st_size;
            return ELF_SUCCESS;
        }
    }
    return ELF_NO_SYMBOL;
}

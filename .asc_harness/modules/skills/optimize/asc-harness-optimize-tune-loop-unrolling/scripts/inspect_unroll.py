# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Summarize selected device symbols in a CANN llvm-objdump -d listing."""

import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import re


SECTION = re.compile(r"^Disassembly of section (.+):$")
HEADER = re.compile(r"^\s*([0-9a-fA-F]+)\s+<(.+)>:\s*$")
INSTRUCTION = re.compile(
    r"^\s*([0-9a-fA-F]+):\s+([0-9a-fA-F]{8}(?:[0-9a-fA-F]{8})?)\s+([a-zA-Z_][a-zA-Z0-9_.]*)(?:\s+(.*))?$"
)


def summarize(name, start, section, header_line, lines):
    counts = Counter()
    digest = hashlib.sha256()
    loops = []
    word_count = 0
    pc = start
    for line_num, line in lines:
        match = INSTRUCTION.fullmatch(line)
        if not match:
            raise ValueError(f"{name}, line {line_num}: expected a 32-bit or 64-bit instruction word and mnemonic")
        addr, word, mnemonic, operands = match.groups()
        if re.fullmatch(r"[0-9a-fA-F]{8}(?:[0-9a-fA-F]{8})?", mnemonic) or mnemonic.upper() == "UNKNOWN":
            raise ValueError(f"{name}, line {line_num}: unexpected second word or unknown opcode")
        if int(addr, 16) != pc:
            raise ValueError(f"{name}, line {line_num}: expected {pc:#x}, got 0x{addr}")
        digest.update(word.lower().encode("ascii"))
        opcode = mnemonic.split(".", 1)[0].upper()
        counts[opcode] += 1
        word_count += len(word) // 8
        if opcode.startswith("VLOOP"):
            loops.append({"pc": hex(pc), "opcode": mnemonic, "operands": (operands or "").strip()})
        pc += len(word) // 2
    if not counts:
        raise ValueError(f"{name}: no instructions")
    return {
        "symbol": name,
        "section": section,
        "header_line": header_line,
        "start": hex(start),
        "instructions": sum(counts.values()),
        "instruction_words": word_count,
        "words_sha256": digest.hexdigest(),
        "op_counts": dict(sorted(counts.items())),
        "loops": loops,
    }


def inspect_listing(lines, symbol, exact):
    if not symbol.strip():
        raise ValueError("empty symbol selector")
    section = None
    selected = None
    body = []
    results = []
    for line_num, text in enumerate(lines, 1):
        line = text.strip()
        if not line:
            continue
        header = HEADER.fullmatch(line)
        section_header = SECTION.fullmatch(line)
        if header or section_header:
            if selected is not None:
                results.append(summarize(*selected, body))
                selected, body = None, []
            if section_header:
                section = section_header.group(1)
            elif header:
                address, name = header.groups()
                matches = name == symbol if exact else symbol in name
                if matches:
                    selected = name, int(address, 16), section, line_num
        elif selected is not None:
            body.append((line_num, line))
    if selected is not None:
        results.append(summarize(*selected, body))
    if not results:
        raise ValueError(f"no matching device symbol for {symbol!r}")
    return {"symbols": results}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("asm", type=Path, help="device disassembly with 8-digit instruction words")
    parser.add_argument("--symbol", required=True, help="literal substring of a symbol name")
    parser.add_argument("--exact", action="store_true", help="match the full symbol name only")
    args = parser.parse_args()
    try:
        with args.asm.open(encoding="utf-8") as stream:
            report = inspect_listing(stream, args.symbol, args.exact)
    except (OSError, ValueError) as error:
        parser.error(str(error))
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()

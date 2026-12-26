# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2026 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------

"""Position-preserving lexical frontend for native Ascend C device functions."""

import re
from bisect import bisect_right
from dataclasses import dataclass

LEX = re.compile(
    r'R"(?P<delimiter>[^\s()\\]{0,16})\(.*?\)(?P=delimiter)"|'
    r'//[^\n]*(?:\\\n[^\n]*)*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
    re.DOTALL,
)
QUALIFIER = re.compile(
    r"\b(?:__global__|__aicore__|__simd_vf__|__vector__|__cube__)\b[^;{}]*?\b(\w+)\s*\(([^;{}()]*)\)\s*(?:const\s*)?\{"
)
CALL = re.compile(r"\b(\w+)\s*(?:<\s*([\w:]+)\s*>)?\s*\(")
CONTROL = re.compile(
    r"\b(?:if|else|switch|for|while|do|break|continue|return|goto|throw|"
    r"asm|decltype|sizeof|noexcept|requires)\b|[?]|&&|\|\||"
    r"\[[^\]]*\]\s*(?:\([^;{}]*\)\s*)?\{"
)
DIRECTIVE = re.compile(r"^\s*#\s*(?:if\w*|else|elif|define|undef|include)\b", re.MULTILINE)
SDK_INCLUDE = re.compile(r'^[ \t]*#[ \t]*include[ \t]+(?:"c_api/asc_simd\.h"|<c_api/asc_simd\.h>)[ \t]*$', re.MULTILINE)


@dataclass
class DeviceFunction:
    name: str
    params: list
    body: str
    start_line: int
    role: str
    kernel: bool
    vector_function: bool


def functions(source):
    text = LEX.sub(
        lambda match: re.sub(r"[^\n]", " ", match.group()),
        SDK_INCLUDE.sub(lambda match: " " * len(match.group()), source),
    )
    delimiters = {}
    stack = []
    for token in re.finditer(r"[{}()]", text):
        char = token.group()
        if char in "({":
            stack.append((char, token.start()))
        elif stack and stack[-1][0] == {")": "(", "}": "{"}[char]:
            delimiters[stack.pop()[1]] = token.start()
    newlines = [match.start() for match in re.finditer("\n", text)]
    result = []
    for match in QUALIFIER.finditer(text):
        end = delimiters.get(match.end() - 1)
        if end is None:
            continue
        header = match.group()
        role = "AIV" if "__vector__" in header else "AIC" if "__cube__" in header else "unknown"
        params = []
        for param in match[2].split(","):
            words = re.findall(r"\w+", param)
            if words:
                params.append(words[-1])
        body_start = match.end()
        result.append(
            DeviceFunction(
                match[1],
                params,
                text[body_start:end],
                bisect_right(newlines, body_start - 1) + 1,
                role,
                "__global__" in header,
                "__simd_vf__" in header,
            )
        )
    return result, text


def calls(function):
    body = function.body
    closing = {}
    stack = []
    for token in re.finditer(r"[()]", body):
        if token.group() == "(":
            stack.append(token.start())
        elif stack:
            closing[stack.pop()] = token.start()
    newlines = [match.start() for match in re.finditer("\n", body)]
    for match in CALL.finditer(body):
        end = closing.get(match.end() - 1)
        if end is None:
            continue
        args = []
        depth = 0
        start = match.end()
        for offset in range(start, end):
            char = body[offset]
            if char in "([{":
                depth += 1
            elif char in ")]}":
                depth -= 1
            elif char == "," and not depth:
                args.append(body[start:offset].strip())
                start = offset + 1
        if body[start:end].strip() or args:
            args.append(body[start:end].strip())
        yield match[1], match[2], args, function.start_line + bisect_right(newlines, match.start()), match.start()

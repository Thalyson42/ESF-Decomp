#!/usr/bin/env python3
"""Aponta possíveis divergências entre campos f_XXX e offsets no assembly."""

import argparse
from collections import defaultdict
from pathlib import Path
import re
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
SYMBOL = re.compile(r"^\s*[0-9a-fA-F]+ <([^>]+)>:$")
METHOD_SYMBOL = re.compile(r"^(\w+?)__(\d+)(\w+)")
MEMORY_OFFSET = re.compile(r"\[[^\]\n]*\+\s*0x([0-9a-f]+)\s*\]", re.I)
ADD_OFFSET = re.compile(r"^add\s+e[a-z]+,\s*0x([0-9a-f]+)$", re.I)
COMMENTS_AND_LITERALS = re.compile(
    r'//[^\n]*|/\*[\s\S]*?\*/'
    r'|R"(?P<delimiter>[^()\s\\]{0,16})\([\s\S]*?\)(?P=delimiter)"'
    r'|"(?:\\[\s\S]|[^"\\])*"'
    r"|'(?:\\[\s\S]|[^'\\])*'"
)
METHOD = re.compile(
    r"^[^\S\n]*[\w *&]+?[ *&](?P<cls>\w+)::(?P<name>\w+)"
    r"\s*\([^;{}]*\)\s*(?:const\s*)?\{",
    re.M,
)
BRACE = re.compile(r"[{}]")
FIELD = re.compile(r"\bf_([0-9a-f]{3})\b", re.I)


def assembly_offsets(disassembly):
    methods = defaultdict(list)
    offsets = None
    for line in disassembly.splitlines():
        header = SYMBOL.match(line)
        if header:
            offsets = None
            symbol = header[1]
            match = METHOD_SYMBOL.match(symbol)
            if match and not symbol.endswith("@plt"):
                name, length, suffix = match.groups()
                cls = suffix[:int(length)]
                offsets = set()
                methods[cls, name].append(offsets)
            continue
        if offsets is None or "\t" not in line:
            continue
        instruction = line.rsplit("\t", 1)[-1].split("#", 1)[0].strip()
        offsets.update(int(value, 16) for value in MEMORY_OFFSET.findall(instruction))
        immediate = ADD_OFFSET.match(instruction)
        if immediate:
            offsets.add(int(immediate[1], 16))
    return methods


def source_fields(source):
    code = COMMENTS_AND_LITERALS.sub(lambda m: re.sub(r"[^\n]", " ", m[0]), source)
    for method in METHOD.finditer(code):
        depth = 1
        for brace in BRACE.finditer(code, method.end()):
            depth += 1 if brace[0] == "{" else -1
            if depth == 0:
                body = code[method.end():brace.start()]
                yield method["cls"], method["name"], {int(value, 16) for value in FIELD.findall(body)}
                break


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    assembly = parser.add_mutually_exclusive_group()
    assembly.add_argument("--asm", type=Path, help="arquivo gerado com objdump -d -M intel")
    assembly.add_argument(
        "--binary", type=Path, default=ROOT / "original/linuxdlls/hl_i386.so",
        help="binário a desassemblar (padrão: original/linuxdlls/hl_i386.so)",
    )
    parser.add_argument("files", nargs="*", type=Path, help="fontes C++ (padrão: src/server/*.cpp)")
    args = parser.parse_args()
    try:
        if args.asm is None:
            disassembly = subprocess.run(
                ["objdump", "-d", "-M", "intel", "--", str(args.binary)],
                check=True, stdout=subprocess.PIPE, text=True, encoding="utf-8",
                errors="replace",
            ).stdout
        else:
            disassembly = args.asm.read_text(encoding="utf-8", errors="replace")
        methods = assembly_offsets(disassembly)
        if not methods:
            parser.error("nenhum símbolo GCC 2.x de método no assembly")
        files = args.files or sorted(ROOT.glob("src/server/*.cpp"))
        for path in files:
            label = path if args.files else path.relative_to(ROOT)
            source = path.read_text(encoding="utf-8", errors="replace")
            for cls, name, fields in source_fields(source):
                candidates = methods.get((cls, name), ())
                if not fields or not candidates:
                    continue
                if len(candidates) > 1:
                    print(f"{label}: {cls}::{name} ignorado: símbolo ambíguo", file=sys.stderr)
                    continue
                missing = sorted(fields - candidates[0])
                if missing:
                    print(f"{label}: {cls}::{name} usa offsets ausentes no asm: "
                          + ", ".join(hex(offset) for offset in missing))
    except (OSError, subprocess.CalledProcessError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()

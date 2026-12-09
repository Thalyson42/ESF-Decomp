#!/usr/bin/env python3
"""Lista bibliotecas e versões de símbolos exigidas diretamente por um ELF."""

import argparse
from collections import defaultdict
import os
from pathlib import Path
import re
import subprocess
import sys


NEEDED = re.compile(r"\(NEEDED\)\s+.*\[([^\]]+)\]")
PROVIDER = re.compile(r"\bFile:\s+(\S+)")
VERSION_NAME = re.compile(r"\bName:\s+(\S+)")
NUMERIC_VERSION = r"[0-9]+\.[0-9]+(?:\.[0-9]+)?"


def version_tuple(version):
    parts = tuple(map(int, version.split(".")))
    return parts + (0,) * (3 - len(parts))


def glibc_limit(value):
    if not re.fullmatch(NUMERIC_VERSION, value):
        raise argparse.ArgumentTypeError("use uma versão como 2.37 ou 2.3.4")
    return value


def read_requirements(path):
    with path.open("rb") as stream:
        if stream.read(4) != b"\x7fELF":
            raise ValueError(f"{path} não é um arquivo ELF")
    result = subprocess.run(
        ["readelf", "-W", "--dynamic", "--version-info", "--", str(path)],
        capture_output=True, text=True, encoding="utf-8", errors="replace",
        env={**os.environ, "LC_ALL": "C"},
    )
    if result.returncode:
        raise ValueError(result.stderr.strip() or f"readelf falhou para {path}")

    libraries = []
    versions = defaultdict(set)
    in_needs = False
    provider = None
    for line in result.stdout.splitlines():
        needed = NEEDED.search(line)
        if needed:
            libraries.append(needed[1])
        if line.startswith("Version "):
            in_needs = line.startswith("Version needs section ")
            provider = None
        if not in_needs:
            continue
        match = PROVIDER.search(line)
        if match:
            provider = match[1]
        match = VERSION_NAME.search(line)
        if match and provider:
            versions[provider].add(match[1])
    return libraries, versions


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("elf", type=Path, help="executável ou biblioteca ELF a inspecionar")
    parser.add_argument("--max-glibc", type=glibc_limit, metavar="VERSÃO",
                        help="retorna 1 se algum requisito numérico GLIBC superar o limite")
    args = parser.parse_args()
    try:
        libraries, versions = read_requirements(args.elf)
    except (OSError, ValueError) as error:
        parser.error(str(error))

    print(f"Bibliotecas diretas (DT_NEEDED): {', '.join(libraries) or 'nenhuma'}")
    for library, required in versions.items():
        print(f"{library}: {', '.join(sorted(required))}")

    glibc_versions = [
        name[len("GLIBC_"):]
        for required in versions.values()
        for name in required
        if re.fullmatch(rf"GLIBC_{NUMERIC_VERSION}", name)
    ]
    if glibc_versions:
        highest = max(glibc_versions, key=version_tuple)
        print(f"Maior GLIBC exigida diretamente: {highest}")
        if args.max_glibc and version_tuple(highest) > version_tuple(args.max_glibc):
            print(f"Requisito GLIBC_{highest} excede o limite {args.max_glibc}.", file=sys.stderr)
            return 1
    else:
        print("Sem requisitos numéricos GLIBC declarados no ELF.")
    return 0


if __name__ == "__main__":
    sys.exit(main())

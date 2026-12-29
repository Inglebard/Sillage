#!/usr/bin/env python3
"""Turn a language file into C string literals: embed.py lang-xx.txt output.inc"""
import sys


def literal(line: bytes) -> str:
    # Octal escapes keep the generated file ASCII and are safe before any following digit.
    return "".join(chr(c) if 32 <= c < 127 and c not in b'"\\?' else "\\%03o" % c for c in line)


lines = open(sys.argv[1], "rb").read().splitlines()
with open(sys.argv[2], "w") as out:
    for line in lines:
        if line.strip() and not line.startswith(b"#"):
            out.write('"%s\\n"\n' % literal(line))

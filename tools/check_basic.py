"""Sanity-check a GW-BASIC text listing.

Reports unbalanced quotes and parentheses, missing jump targets and lines
that are too long for the interpreter.

usage: check_basic.py LISTING.txt
"""
import re
import sys

MAX_LINE = 255
JUMP = re.compile(r"(?:GOTO|GOSUB|THEN|ELSE|RESUME|RETURN)\s*"
                  r"(\d+(?:\s*,\s*\d+)*)")


def main():
    lines = {}
    for text in open(sys.argv[1], encoding="utf-8").read().split("\n"):
        if text:
            number, body = text.split(" ", 1)
            lines[int(number)] = body
    problems = 0
    for number, body in lines.items():
        found = []
        if body.count('"') % 2:
            found.append("unbalanced quote")
        code = re.sub(r'"[^"]*("|$)', '""', body).split("'")[0]
        if code.count("(") != code.count(")"):
            found.append("unbalanced parenthesis")
        for match in JUMP.finditer(code):
            for target in match.group(1).split(","):
                if int(target) not in lines:
                    found.append("missing target " + target)
        size = len(("%d %s" % (number, body)).encode("cp949", "replace"))
        if size > MAX_LINE:
            found.append("too long: %d bytes" % size)
        for problem in found:
            print("%d: %s" % (number, problem))
        problems += len(found)
    print("%d lines, %d problems" % (len(lines), problems))


if __name__ == "__main__":
    main()

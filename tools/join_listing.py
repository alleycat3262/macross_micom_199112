"""Join the printed 44+36 column listing into logical BASIC lines.

The magazine printed each 80-column row as a 44-column part followed by a
36-column part, so every part that is not the last of its BASIC line must
fill its column. Deviations are reported because they hint at misreadings.

usage: join_listing.py PRINTED.txt OUTPUT.txt
"""
import re
import sys
import unicodedata


def width(text):
    return sum(2 if unicodedata.east_asian_width(c) in "WF" else 1
               for c in text)


def join(rows, warn):
    out = []
    for parts in rows:
        text = ""
        if parts[-1].startswith("<LF>"):
            # A line feed inside a remark restarts the 80-column row
            tail = parts.pop()
        else:
            tail = ""
        first = 0
        for i, part in enumerate(parts):
            if i == len(parts) - 1:
                limit = 44 if i % 2 == 0 else 80 - first
                if width(part) > limit:
                    warn(parts, i, "too wide", width(part) - limit)
                text += part
                break
            if i % 2 == 0:
                # A double-width character never straddles column 44
                wide = width(parts[i + 1][0]) == 2
                first = target = 43 if wide and width(part) < 44 else 44
            else:
                target = 80 - first
            pad = target - width(part)
            if pad not in (0, 1):
                warn(parts, i, "padding", pad)
            text += part + " " * max(pad, 0)
        out.append(text + tail)
    return out


def read_rows(path):
    rows = []
    last = 5
    for line in open(path, encoding="utf-8").read().split("\n"):
        if not line:
            continue
        m = re.match(r"(\d+) ", line)
        # Both listings start at line 10 and are numbered in steps of 5
        if m and int(m.group(1)) == last + 5:
            rows.append([line])
            last = int(m.group(1))
        else:
            rows[-1].append(line)
    return rows


def main():
    def warn(parts, i, kind, value):
        print("%s: %s %d: %r" % (parts[0].split()[0], kind, value, parts[i]))

    lines = join(read_rows(sys.argv[1]), warn)
    with open(sys.argv[2], "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")
    print(len(lines), "lines")


if __name__ == "__main__":
    main()

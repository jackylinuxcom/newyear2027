#!/usr/bin/env python3
"""wasm-max-memory.py MIB FILE...: lower the maximum of a program's imported shared memory.

meta-unkernel links every program with a maximum of 4 GiB. Browsers reserve that
much address space for each running program, which phones refuse: then /init does
not start and the kernel panics. The number is rewritten in place, at its length.
"""
import sys


def leb(b, i):
    r = s = 0
    while True:
        c = b[i]
        i += 1
        r |= (c & 127) << s
        s += 7
        if c < 128:
            return r, i


def patch(b, pages):
    i = 8
    while i < len(b):
        kind, (size, i) = b[i], leb(b, i + 1)
        if kind != 2:
            i += size
            continue
        n, j = leb(b, i)
        for _ in range(n):
            for _ in range(2):  # module and name
                length, j = leb(b, j)
                j += length
            what = b[j]
            j += 1
            if what == 0:  # function
                _, j = leb(b, j)
            elif what == 3:  # global
                j += 2
            elif what == 4:  # tag
                _, j = leb(b, j + 1)
            else:  # table or memory
                j += what == 1
                flags = b[j]
                initial, j = leb(b, j + 1)
                if flags & 1:
                    at = j
                    maximum, j = leb(b, j)
                    if what == 2 and flags & 2:
                        if initial > pages:
                            sys.exit(f"needs {initial} pages from the start, more than {pages}")
                        if maximum > pages:
                            for k in range(at, j):
                                b[k] = pages & 127 | (128 if k < j - 1 else 0)
                                pages >>= 7
                        return initial, maximum
        break
    sys.exit("no imported shared memory with a maximum")


for name in sys.argv[2:]:
    with open(name, "rb") as f:
        data = bytearray(f.read())
    initial, old = patch(data, int(sys.argv[1]) * 16)
    with open(name, "r+b") as f:
        f.write(data)
    print(f"{name}: {initial} pages, maximum {old} -> {patch(data, 65536)[1]}")

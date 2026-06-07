#!/usr/bin/env python3
import random, string, sys

output = sys.argv[1] if len(sys.argv) > 1 else "output.txt"
lines  = int(sys.argv[2]) if len(sys.argv) > 2 else 20

with open(output, "w") as f:
    for _ in range(lines):
        length = random.randint(5, 24)
        f.write("".join(random.choices(string.ascii_letters, k=length)) + "\n")

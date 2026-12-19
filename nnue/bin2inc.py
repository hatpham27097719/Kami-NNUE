#!/usr/bin/env python3
"""Doi mang KNN1 (.bin) thanh nnue_net.inc de nhung vao .so.  Dung: python3 nnue/bin2inc.py net.bin nnue_net.inc [mix=100] [on=1]"""
import sys
b = open(sys.argv[1], 'rb').read()
assert b[:4] == b'KNN1', "khong phai mang KNN1"
mix = int(sys.argv[3]) if len(sys.argv) > 3 else 100
on = int(sys.argv[4]) if len(sys.argv) > 4 else 1
with open(sys.argv[2], 'w') as f:
    f.write("// sinh boi nnue/bin2inc.py - mang NNUE nhung san (KNN1). Khong sua tay.\nstatic const unsigned char NNUE_DATA[] = {")
    for i, x in enumerate(b):
        f.write(("\n" if i % 32 == 0 else "") + str(x) + ",")
    f.write("\n};\n#define NNUE_DEFAULT_ON %d\n#define NNUE_DEFAULT_MIX %d\n" % (on, mix))
print("ghi", sys.argv[2], len(b), "byte")

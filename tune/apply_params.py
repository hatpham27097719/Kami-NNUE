#!/usr/bin/env python3
"""Tao tuned_params.h tu params_best.json (mac dinh) va dat vao: (1) thu muc tune/ (de tai ve) va (2) thu muc cha cua engine.cpp.
engine.cpp tu dong dung trong so da chinh khi thay tuned_params.h canh no. Xoa file nay = tro ve ban goc.
  python3 apply_params.py [params.json]"""
import json, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
p = json.load(open(sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "params_best.json")))["params"]
txt = "#define KAMI_BAKE_VALUES {" + ",".join("%.6f" % x for x in p) + "}\n"
for d in (HERE, os.path.dirname(HERE)):
    open(os.path.join(d, "tuned_params.h"), "w").write(txt)
print("da tao tuned_params.h (tune/ va thu muc engine)")

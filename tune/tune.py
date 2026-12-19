#!/usr/bin/env python3
"""Chinh trong so ham danh gia Kami bang SPSA qua tu dau. Chay trong thu muc tune/ cua du an kami-engine-v21
(dung chung engine.cpp/engine.h/tables.inc o thu muc cha).
  python3 tune.py build                      # bien dich bo dau
  python3 tune.py run --hours 5 --ms 50      # chinh (luu params_best.json sau moi vong)
  python3 tune.py validate --games 200 --ms 100 --params params_best.json   # dau ban goc vs ban da chinh
  python3 tune.py enginematch --games 400 --ms 200 [--weights params_start.json]   # dau engine match/base vs match/cand
"""
import argparse, json, math, os, random, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
HERE = os.path.dirname(os.path.abspath(__file__))
ENG = os.path.dirname(HERE)          # thu muc cha: engine.cpp, engine.h, tables.inc dung chung voi ban build .so
N = 21
NAMES = ["xe","ma","phao","tot","si","tuong","gia_tri_tan_cuoc","mob_xe","mob_ma","mob_phao","he_so_x_tong",
         "xe_cot_tot","ma_bi_chan","xe_phao_doi_vua","tan_cong_vua_yeu","cap_si_tuong","thu_quan","dem_quan_chenh","tot_qua_song","mat2_tan_cuoc","nuoc_di_truoc"]
LO, HI = 0.5, 1.8

def build(src_a=None, src_b=None):
    src = {"a": src_a or ENG, "b": src_b or ENG}      # a = ben A (mac dinh engine goc), b = ben B
    for d in ("a", "b"):
        os.makedirs(os.path.join(HERE, d), exist_ok=True)
        for f in ("engine.cpp", "engine.h", "tables.inc", "nnue.h", "nnue_net.inc"):
            sp, dp = os.path.join(src[d], f), os.path.join(HERE, d, f)
            if os.path.exists(sp): shutil.copy(sp, dp)
            elif os.path.exists(dp): os.remove(dp)   # nnue_net.inc la tuy chon: ben khong co mang = HCE thuan
    with open(os.path.join(HERE, "b", "engine.h"), "a") as f: f.write("\n// b\n")   # trinh bien coi 2 file giong het la 1
    flags = "-O3 -ffp-contract=off -std=c++17 -pthread -DKAMI_TT_BITS=20 -DKAMI_TUNE".split()
    def sh(cmd): subprocess.check_call(cmd, cwd=HERE)
    sh(["g++"] + flags + ["-c", "-Dkami=kamiA", "-I", "a", "a/engine.cpp", "-o", "a.o"])
    sh(["g++"] + flags + ["-c", "-Dkami=kamiB", "-I", "b", "b/engine.cpp", "-o", "b.o"])
    sh(["g++", "-O3", "-std=c++17", "-pthread", "-DKAMI_TUNE", "tgame.cpp", "a.o", "b.o", "-o", "tgame"])
    print("bien dich xong")

def wfile(path, th): open(path, "w").write(" ".join("%.6f" % x for x in th))

def play(th_a, th_b, games, ms, seed, tag):
    pa, pb = os.path.join(HERE, "pA_%s.txt" % tag), os.path.join(HERE, "pB_%s.txt" % tag)
    wfile(pa, th_a); wfile(pb, th_b)
    out = subprocess.check_output([os.path.join(HERE, "tgame"), str(games), str(ms), str(seed), pa, pb], cwd=HERE).decode()
    for line in out.splitlines():
        if line.startswith("RES"): _, w, d, l = line.split(); return int(w), int(d), int(l)
    raise RuntimeError(out)

def match(th_a, th_b, games, ms, seed):
    workers = max(1, os.cpu_count() or 1)
    per = max(2, 2 * math.ceil(games / (2 * workers)))
    with ThreadPoolExecutor(workers) as ex:
        fs = [ex.submit(play, th_a, th_b, per, ms, seed * 1000 + i, "w%d" % i) for i in range(workers)]
        r = [f.result() for f in fs]
    return sum(x[0] for x in r), sum(x[1] for x in r), sum(x[2] for x in r)

def run(a):
    rnd = random.Random(a.seed); th = [1.0] * N
    if a.start and os.path.exists(a.start): th = json.load(open(a.start))["params"]
    t0 = time.time(); hist = []; it = 0
    while it < a.iters and time.time() - t0 < a.hours * 3600:
        ck = a.c0 / (1 + it) ** 0.101; ak = a.a0 / (1 + it / 50.0) ** 0.602
        delta = [rnd.choice((-1, 1)) for _ in range(N)]
        tp = [min(HI, max(LO, th[i] + ck * delta[i])) for i in range(N)]
        tm = [min(HI, max(LO, th[i] - ck * delta[i])) for i in range(N)]
        w, d, l = match(tp, tm, a.games, a.ms, it + 1)
        n = w + d + l; s = (w + 0.5 * d) / n if n else 0.5
        for i in range(N):
            th[i] = min(HI, max(LO, th[i] + ak * (2 * s - 1) * delta[i] / (2 * ck)))
        it += 1
        hist.append(list(th)); tail = hist[len(hist) // 2:]          # trung binh nua sau cac vong: giam nhieu
        avg = [sum(h[i] for h in tail) / len(tail) for i in range(N)]
        json.dump({"names": NAMES, "params": th, "iter": it}, open(os.path.join(HERE, "params_last.json"), "w"), indent=1)
        json.dump({"names": NAMES, "params": avg, "iter": it}, open(os.path.join(HERE, "params_best.json"), "w"), indent=1)
        print("vong %d: +%d =%d -%d  (diem %.2f)  %.0f phut" % (it, w, d, l, s, (time.time() - t0) / 60), flush=True)
        if it % 10 == 0: print("  tham so:", " ".join("%s=%.2f" % (NAMES[i], th[i]) for i in range(N)), flush=True)

def report(w, d, l):
    """w/d/l tu goc nhin ben A. Tra ve (diem_B, elo_B_hon_A, sai_so)."""
    n = w + d + l; sb = (l + 0.5 * d) / n                   # sb = diem cua ben B
    var = (l * (1 - sb) ** 2 + d * (0.5 - sb) ** 2 + w * sb ** 2) / n   # phuong sai moi van (tu ket qua that)
    elo = 0 if sb <= 0 or sb >= 1 else 400 * math.log10(sb / (1 - sb))
    se = 0 if sb <= 0 or sb >= 1 else (400 / math.log(10)) * math.sqrt(var / n) / (sb * (1 - sb))
    return sb, elo, se

def validate(a):
    th = json.load(open(a.params))["params"]
    w, d, l = match([1.0] * N, th, a.games, a.ms, 777)      # A = ban goc, B = ban da chinh
    sb, elo, se = report(w, d, l)
    msg = "Ban goc %d - hoa %d - ban da chinh %d | diem ban chinh %.3f => Elo(chinh - goc) = %+.0f (sai so ~ +-%.0f)" % (w, d, l, sb, elo, se)
    print(msg); open(os.path.join(HERE, "validate_result.txt"), "w").write(msg + "\n")

def enginematch(a):
    """Dau 2 ban ENGINE (code khac nhau): A = thu muc --base, B = thu muc --cand, cung 1 bo trong so (--weights)."""
    th = json.load(open(a.weights))["params"] if os.path.exists(a.weights) else [1.0] * N
    w, d, l = match(th, th, a.games, a.ms, 777)
    sb, elo, se = report(w, d, l)
    msg = "Base %d - hoa %d - cand %d | diem cand %.3f => Elo(cand - base) = %+.0f (sai so ~ +-%.0f)" % (w, d, l, sb, elo, se)
    print(msg); open(os.path.join(HERE, "match_result.txt"), "w").write(msg + "\n")

if __name__ == "__main__":
    p = argparse.ArgumentParser(); p.add_argument("cmd", choices=["build", "run", "validate", "enginematch"])
    p.add_argument("--hours", type=float, default=5); p.add_argument("--iters", type=int, default=100000)
    p.add_argument("--games", type=int, default=32); p.add_argument("--ms", type=int, default=50)
    p.add_argument("--c0", type=float, default=0.10); p.add_argument("--a0", type=float, default=0.03)
    p.add_argument("--seed", type=int, default=1); p.add_argument("--start", default=""); p.add_argument("--params", default="params_best.json")
    p.add_argument("--base", default=os.path.join(ENG, "match", "base")); p.add_argument("--cand", default=os.path.join(ENG, "match", "cand")); p.add_argument("--weights", default="params_start.json")
    a = p.parse_args()
    {"build": lambda: build(), "run": lambda: (build(), run(a)), "validate": lambda: (build(), validate(a)),
     "enginematch": lambda: (build(os.path.abspath(a.base), os.path.abspath(a.cand)), enginematch(a))}[a.cmd]()

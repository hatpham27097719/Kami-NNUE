// train.cpp - Huan luyen NNUE cho KamiEngine bang C++ (khong can torch).
//   train <out.bin> [-H 256] [-nb 8] [-epochs 30] [-lr 1e-3] [-lambda 0.7] [-mode 0|1] [-batch 16384]
//         [-threads 2] [-K 0(tu dong)] [-init net.bin] [-inc nnue_net.inc] [-mix 100] [-on 1] [-seed 1] data1.knd data2.knd ...
// Du lieu .knd sinh boi gen_data (tu choi tu danh / ngan nhan ban van theo dinh dang Book Tool). Xem knd.h.
#include "knd.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <thread>
#include <random>
#include <algorithm>
#include <chrono>
using std::vector;
static const int NIN = 1260, QA = 255, QB = 64, SC = 400, NBMAX = 16;
struct Cfg { int H = 256, nb = 8, epochs = 30, batch = 16384, threads = 2, mode = 0, seed = 1, mix = 100, on = 1; double lr = 1e-3, lambda = 0.7, K = 0; std::string out, init, inc; vector<std::string> files; };
static int fidx(int persp, int pc, int sq, bool mir) {
  int s = pc >> 3, t = (pc & 7) - 1, rt = (s == persp ? 0 : 7) + t; int r = sq / 9, c = sq % 9; if (mir) c = 8 - c;
  int q = persp ? (9 - r) * 9 + c : r * 9 + c; return rt * 90 + q;
}
static int bucketOf(int att, int nb) { int a = att > 12 ? 12 : att; int b = (a * nb) / 13; return b >= nb ? nb - 1 : b; }
struct Net {
  int H, nb; vector<float> W, b, Wo, bo;   // W[NIN*H], b[H], Wo[nb*2H], bo[nb]
  void init(int H_, int nb_, std::mt19937& g) {
    H = H_; nb = nb_; W.assign((size_t)NIN * H, 0); b.assign(H, 0); Wo.assign((size_t)nb * 2 * H, 0); bo.assign(nb, 0);
    std::normal_distribution<float> n1(0.f, 0.08f), n2(0.f, 0.06f);
    for (auto& x : W) x = n1(g); for (auto& x : Wo) x = n2(g);
  }
};
struct Sample { int nf[2]; int16_t f[2][32]; int stm, bk; float hce; float scoreT, res; };
static void makeSample(const knd::Rec& r, bool mir, int nb, Sample& s) {
  uint8_t bd[90]; knd::unpackCodes(r.pk, bd); s.nf[0] = s.nf[1] = 0; int att = 0;
  for (int sq = 0; sq < 90; sq++) { int pc = bd[sq]; if (!pc) continue; int t = pc & 7; if (t == 1 || t == 2 || t == 6) att++;
    for (int p = 0; p < 2; p++) if (s.nf[p] < 32) s.f[p][s.nf[p]++] = (int16_t)fidx(p, pc, sq, mir); }
  s.stm = (r.flags & 1) ? 0 : 1; s.bk = bucketOf(att, nb); s.hce = r.hce; s.scoreT = r.score; s.res = r.result;
}
static inline float sig(float x) { return 1.f / (1.f + std::exp(-x)); }
// pred theo he STM: y*SC/K (+ hce neu phan du)
struct Fwd { float acc[2][256], y; };
static float forward(const Net& N, const Sample& s, Fwd& f) {
  int H = N.H;
  for (int p = 0; p < 2; p++) { float* a = f.acc[p]; memcpy(a, N.b.data(), H * 4); for (int k = 0; k < s.nf[p]; k++) { const float* w = &N.W[(size_t)s.f[p][k] * H]; for (int i = 0; i < H; i++) a[i] += w[i]; } }
  const float* wo = &N.Wo[(size_t)s.bk * 2 * H]; const float* us = f.acc[s.stm]; const float* th = f.acc[s.stm ^ 1]; float y = N.bo[s.bk];
  for (int i = 0; i < H; i++) { float c = std::min(1.f, std::max(0.f, us[i])); y += wo[i] * c * c; }
  for (int i = 0; i < H; i++) { float c = std::min(1.f, std::max(0.f, th[i])); y += wo[H + i] * c * c; }
  f.y = y; return y;
}
struct Grad { vector<float> W, b, Wo, bo; double loss = 0; long n = 0;
  void init(int H, int nb) { W.assign((size_t)NIN * H, 0); b.assign(H, 0); Wo.assign((size_t)nb * 2 * H, 0); bo.assign(nb, 0); loss = 0; n = 0; }
  void zero() { std::fill(W.begin(), W.end(), 0.f); std::fill(b.begin(), b.end(), 0.f); std::fill(Wo.begin(), Wo.end(), 0.f); std::fill(bo.begin(), bo.end(), 0.f); loss = 0; n = 0; } };
static double targetOf(const Sample& s, double K, double lam) { return lam * sig((float)(s.scoreT / K)) + (1 - lam) * (0.5 * (s.res + 1)); }
static void backSample(const Net& N, const Sample& s, const Fwd& f, double K, double lam, int mode, Grad& g) {
  int H = N.H; float cpNet = f.y * SC; float cp = mode ? s.hce + cpNet : cpNet; float p = sig(cp / (float)K); float t = (float)targetOf(s, K, lam);
  g.loss += (p - t) * (p - t); g.n++;
  float dy = 2 * (p - t) * p * (1 - p) * SC / (float)K;
  const float* wo = &N.Wo[(size_t)s.bk * 2 * H]; float* gwo = &g.Wo[(size_t)s.bk * 2 * H]; g.bo[s.bk] += dy;
  float da[2][256];
  for (int side = 0; side < 2; side++) { int p2 = side == 0 ? s.stm : (s.stm ^ 1); const float* a = f.acc[p2]; const float* w = wo + side * H; float* gw = gwo + side * H;
    for (int i = 0; i < H; i++) { float x = a[i]; if (x <= 0.f || x >= 1.f) { da[p2][i] = 0; if (x >= 1.f) gw[i] += dy * 1.f; continue; } gw[i] += dy * x * x; da[p2][i] = dy * w[i] * 2 * x; }
  }
  for (int p2 = 0; p2 < 2; p2++) { for (int i = 0; i < H; i++) g.b[i] += da[p2][i];
    for (int k = 0; k < s.nf[p2]; k++) { float* gw = &g.W[(size_t)s.f[p2][k] * H]; for (int i = 0; i < H; i++) gw[i] += da[p2][i]; } }
}
struct Adam { vector<float> m, v; void init(size_t n) { m.assign(n, 0); v.assign(n, 0); }
  void step(vector<float>& w, const vector<float>& g, double lr, long t, float lo, float hi, float scale) {
    const float b1 = 0.9f, b2 = 0.999f, eps = 1e-8f; float c1 = 1 - std::pow(b1, (float)t), c2 = 1 - std::pow(b2, (float)t);
    for (size_t i = 0; i < w.size(); i++) { float gr = g[i] * scale; m[i] = b1 * m[i] + (1 - b1) * gr; v[i] = b2 * v[i] + (1 - b2) * gr * gr;
      float u = (m[i] / c1) / (std::sqrt(v[i] / c2) + eps); w[i] -= (float)lr * u; if (w[i] < lo) w[i] = lo; if (w[i] > hi) w[i] = hi; } } };
static void put32(vector<uint8_t>& o, int32_t v) { uint8_t b[4]; memcpy(b, &v, 4); o.insert(o.end(), b, b + 4); }
static void put16(vector<uint8_t>& o, int16_t v) { uint8_t b[2]; memcpy(b, &v, 2); o.insert(o.end(), b, b + 2); }
static vector<uint8_t> quantize(const Net& N, int mode) {
  vector<uint8_t> o; o.insert(o.end(), {'K', 'N', 'N', '1'}); int hdr[7] = {N.H, N.nb, NIN, mode, SC, QA, QB}; for (int v : hdr) put32(o, v); put32(o, 0);
  auto q = [](float x, float sc, int lim) { int v = (int)std::lround(x * sc); return (int16_t)std::max(-lim, std::min(lim, v)); };
  for (float x : N.W) put16(o, q(x, QA, 504)); for (float x : N.b) put16(o, q(x, QA, 504)); for (float x : N.Wo) put16(o, q(x, QB, 127));
  for (float x : N.bo) put32(o, (int32_t)std::lround((double)x * QB * QA * QA)); return o;
}
static bool dequant(const vector<uint8_t>& d, Net& N, int& mode) {
  if (d.size() < 36 || memcmp(d.data(), "KNN1", 4)) return false; int32_t h[7]; memcpy(h, d.data() + 4, 28); N.H = h[0]; N.nb = h[1]; mode = h[3];
  const uint8_t* p = d.data() + 36; N.W.resize((size_t)NIN * N.H); N.b.resize(N.H); N.Wo.resize((size_t)N.nb * 2 * N.H); N.bo.resize(N.nb);
  auto r16 = [&]() { int16_t v; memcpy(&v, p, 2); p += 2; return v; };
  for (auto& x : N.W) x = r16() / (float)QA; for (auto& x : N.b) x = r16() / (float)QA; for (auto& x : N.Wo) x = r16() / (float)QB;
  for (auto& x : N.bo) { int32_t v; memcpy(&v, p, 4); p += 4; x = (float)((double)v / (QB * QA * QA)); } return true;
}
int main(int argc, char** argv) {
  Cfg C; if (argc < 3) { fprintf(stderr, "dung: train <out.bin> [tuy chon] data.knd ...\n"); return 2; }
  C.out = argv[1];
  for (int i = 2; i < argc; i++) { std::string a = argv[i]; auto nx = [&]() { return i + 1 < argc ? argv[++i] : (char*)"0"; };
    if (a == "-H") C.H = atoi(nx()); else if (a == "-nb") C.nb = atoi(nx()); else if (a == "-epochs") C.epochs = atoi(nx()); else if (a == "-lr") C.lr = atof(nx());
    else if (a == "-lambda") C.lambda = atof(nx()); else if (a == "-mode") C.mode = atoi(nx()); else if (a == "-batch") C.batch = atoi(nx()); else if (a == "-threads") C.threads = atoi(nx());
    else if (a == "-K") C.K = atof(nx()); else if (a == "-init") C.init = nx(); else if (a == "-inc") C.inc = nx(); else if (a == "-mix") C.mix = atoi(nx()); else if (a == "-on") C.on = atoi(nx());
    else if (a == "-seed") C.seed = atoi(nx()); else C.files.push_back(a); }
  if (C.H % 8 || C.H > 256 || C.nb > NBMAX) { fprintf(stderr, "H phai chia het 8 va <=256, nb<=16\n"); return 2; }
  vector<knd::Rec> train, val;
  for (auto& fn : C.files) { FILE* f = fopen(fn.c_str(), "rb"); if (!f) { perror(fn.c_str()); return 1; } vector<knd::Rec> v; knd::Rec r; while (fread(&r, sizeof r, 1, f) == 1) v.push_back(r); fclose(f);
    size_t nv = v.size() / 33; for (size_t i = 0; i < v.size(); i++) (i + nv >= v.size() ? val : train).push_back(v[i]); }
  printf("du lieu: train %zu, val %zu\n", train.size(), val.size()); if (train.size() < 1000) { fprintf(stderr, "qua it du lieu\n"); return 1; }
  std::mt19937 rng(C.seed);
  // K: khop sigmoid(score/K) voi ket qua
  if (C.K <= 0) { double bestE = 1e18, bestK = 400; size_t st = std::max<size_t>(1, train.size() / 60000);
    for (double K = 100; K <= 900; K += 25) { double e = 0; long n = 0; for (size_t i = 0; i < train.size(); i += st) { double d = sig((float)(train[i].score / K)) - 0.5 * (train[i].result + 1); e += d * d; n++; } e /= n; if (e < bestE) { bestE = e; bestK = K; } }
    C.K = bestK; printf("K tu dong = %.0f\n", C.K); }
  Net N; int mode = C.mode;
  if (!C.init.empty()) { FILE* f = fopen(C.init.c_str(), "rb"); if (!f) { perror("init"); return 1; } vector<uint8_t> d; uint8_t b[65536]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) d.insert(d.end(), b, b + n); fclose(f);
    if (!dequant(d, N, mode)) { fprintf(stderr, "init sai\n"); return 1; } C.H = N.H; C.nb = N.nb; printf("tiep tuc tu %s (H=%d nb=%d mode=%d)\n", C.init.c_str(), N.H, N.nb, mode); }
  else N.init(C.H, C.nb, rng);
  Adam aW, ab, aWo, abo; aW.init(N.W.size()); ab.init(N.b.size()); aWo.init(N.Wo.size()); abo.init(N.bo.size());
  int T = std::max(1, C.threads); vector<Grad> G(T); for (auto& g : G) g.init(N.H, N.nb);
  auto evalSet = [&](const vector<knd::Rec>& S, double& lossNet, double& lossHce) {
    lossNet = lossHce = 0; long n = 0; size_t st = std::max<size_t>(1, S.size() / 40000); Sample s; Fwd f;
    for (size_t i = 0; i < S.size(); i += st) { makeSample(S[i], false, N.nb, s); forward(N, s, f); float cpn = f.y * SC; float cp = mode ? s.hce + cpn : cpn;
      double t = targetOf(s, C.K, C.lambda); double a = sig(cp / (float)C.K) - t, b = sig(s.hce / (float)C.K) - t; lossNet += a * a; lossHce += b * b; n++; }
    lossNet /= n; lossHce /= n; };
  { double a, b; evalSet(val, a, b); printf("ban dau: val loss net %.5f | HCE %.5f\n", a, b); }
  size_t nTr = train.size(); vector<uint32_t> perm(nTr); for (size_t i = 0; i < nTr; i++) perm[i] = (uint32_t)i;
  long totalSteps = (long)C.epochs * ((nTr + C.batch - 1) / C.batch), step = 0; auto t0 = std::chrono::steady_clock::now();
  for (int ep = 0; ep < C.epochs; ep++) {
    std::shuffle(perm.begin(), perm.end(), rng); double eloss = 0; long en = 0;
    for (size_t b0 = 0; b0 < nTr; b0 += C.batch) {
      size_t b1 = std::min(nTr, b0 + (size_t)C.batch); step++;
      double prog = (double)step / totalSteps, lr = C.lr * (0.02 + 0.98 * 0.5 * (1 + std::cos(M_PI * prog)));
      if (step < 30) lr *= step / 30.0;
      vector<std::thread> th; uint32_t seedb = (uint32_t)rng();
      for (int t = 0; t < T; t++) { G[t].zero(); th.emplace_back([&, t]() {
        std::mt19937 r2(seedb + t * 7919); Sample s; Fwd f;
        for (size_t i = b0 + t; i < b1; i += T) { bool mir = r2() & 1; makeSample(train[perm[i]], mir, N.nb, s); forward(N, s, f); backSample(N, s, f, C.K, C.lambda, mode, G[t]); } }); }
      for (auto& x : th) x.join();
      for (int t = 1; t < T; t++) { for (size_t i = 0; i < G[0].W.size(); i++) G[0].W[i] += G[t].W[i]; for (size_t i = 0; i < G[0].b.size(); i++) G[0].b[i] += G[t].b[i];
        for (size_t i = 0; i < G[0].Wo.size(); i++) G[0].Wo[i] += G[t].Wo[i]; for (size_t i = 0; i < G[0].bo.size(); i++) G[0].bo[i] += G[t].bo[i]; G[0].loss += G[t].loss; G[0].n += G[t].n; }
      float sc = 1.f / (float)G[0].n; eloss += G[0].loss; en += G[0].n;
      aW.step(N.W, G[0].W, lr, step, -1.98f, 1.98f, sc); ab.step(N.b, G[0].b, lr, step, -1.98f, 1.98f, sc);
      aWo.step(N.Wo, G[0].Wo, lr, step, -1.98f, 1.98f, sc); abo.step(N.bo, G[0].bo, lr, step, -8.f, 8.f, sc);
    }
    double a, b; evalSet(val, a, b); double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    printf("epoch %2d/%d  train %.5f  val net %.5f (HCE %.5f)  lr %.2e  %.0fs\n", ep + 1, C.epochs, eloss / en, a, b, C.lr * (0.02 + 0.98 * 0.5 * (1 + std::cos(M_PI * (double)step / totalSteps))), el); fflush(stdout);
  }
  vector<uint8_t> q = quantize(N, mode); FILE* fo = fopen(C.out.c_str(), "wb"); fwrite(q.data(), 1, q.size(), fo); fclose(fo);
  printf("ghi %s (%zu byte), mode=%d K=%.0f\n", C.out.c_str(), q.size(), mode, C.K);
  if (!C.inc.empty()) { FILE* fi = fopen(C.inc.c_str(), "w"); fprintf(fi, "// sinh boi nnue/train.cpp - mang NNUE nhung san (KNN1). Khong sua tay.\nstatic const unsigned char NNUE_DATA[] = {");
    for (size_t i = 0; i < q.size(); i++) fprintf(fi, "%s%u,", i % 32 == 0 ? "\n" : "", q[i]); fprintf(fi, "\n};\n#define NNUE_DEFAULT_ON %d\n#define NNUE_DEFAULT_MIX %d\n", C.on, C.mix); fclose(fi); printf("ghi %s\n", C.inc.c_str()); }
  return 0;
}

// nnue.h - Loi NNUE cho KamiEngine (bao ham trong engine.cpp, ben trong namespace kami::{anon}).
// Mang: 1260 dac trung (2 goc nhin x 14 loai quan tuong doi x 90 o) -> H (int16, tich luy tang dan)
//       -> SCReLU -> noi [ben di, ben kia] (2H) -> 1 dau ra, chon theo 1 trong NB "bucket" (so quan Xe/Ma/Phao con lai).
// Luong tu: acc = round(QA*(b + sum w)) ; a = clamp(acc,0,QA)^2 ; y = sum(Wo*a)/(QB*QA^2) + bo ; cp = y*SC.
// Dinh dang tep mang "KNN1" (little-endian): xem nn::load(). Khong co mang hoac tat => engine giong het ban v23.
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
#include <string>
#include <cstdio>
namespace nn {
static const int NIN = 1260, QA = 255, QB = 64, SC = 400, HMAX = 256, NBMAX = 16;
struct Net {
  bool ok = false; int H = 0, nb = 0, mode = 0;          // mode 0: tuyet doi (thay HCE), 1: phan du (cong vao HCE)
  std::vector<int16_t> fw, fb, ow; std::vector<int32_t> ob;
  uint32_t sum = 0;
};
static Net G; static int G_ON = 0, G_MIX = 100;
static inline int fidx(int persp, int pc, int sq) {
  int s = pc >> 3, t = (pc & 7) - 1, rt = (s == persp ? 0 : 7) + t;
  int q = persp ? (9 - sq / 9) * 9 + sq % 9 : sq;
  return rt * 90 + q;
}
static inline int bucket(int att, int nb) { int a = att > 12 ? 12 : att; int b = (a * nb) / 13; return b >= nb ? nb - 1 : b; }
static inline int32_t rd32(const uint8_t* p) { int32_t v; memcpy(&v, p, 4); return v; }
// header: "KNN1", int32 H, nb, nin, mode, SC, QA, QB, 0 ; roi fw[NIN*H] fb[H] ow[nb*2H] (int16) ob[nb] (int32)
static bool load(const uint8_t* d, int n) {
  if (n < 36 || memcmp(d, "KNN1", 4)) return false;
  int H = rd32(d + 4), nb = rd32(d + 8), nin = rd32(d + 12), mode = rd32(d + 16), sc = rd32(d + 20), qa = rd32(d + 24), qb = rd32(d + 28);
  if (H < 8 || H > HMAX || (H & 7) || nb < 1 || nb > NBMAX || nin != NIN || sc != SC || qa != QA || qb != QB || mode < 0 || mode > 1) return false;
  size_t need = 36 + (size_t)NIN * H * 2 + (size_t)H * 2 + (size_t)nb * 2 * H * 2 + (size_t)nb * 4;
  if ((size_t)n != need) return false;
  Net t; t.H = H; t.nb = nb; t.mode = mode; const uint8_t* p = d + 36;
  t.fw.resize((size_t)NIN * H); memcpy(t.fw.data(), p, t.fw.size() * 2); p += t.fw.size() * 2;
  t.fb.resize(H); memcpy(t.fb.data(), p, (size_t)H * 2); p += (size_t)H * 2;
  t.ow.resize((size_t)nb * 2 * H); memcpy(t.ow.data(), p, t.ow.size() * 2); p += t.ow.size() * 2;
  t.ob.resize(nb); memcpy(t.ob.data(), p, (size_t)nb * 4);
  uint32_t s = 2166136261u; for (int i = 0; i < n; i++) { s ^= d[i]; s *= 16777619u; } t.sum = s;
  t.ok = true; G = std::move(t); return true;
}
static std::string info() {
  char b[200];
  if (!G.ok) { snprintf(b, sizeof b, "NNUE: khong co mang"); return b; }
  snprintf(b, sizeof b, "NNUE: %s H=%d nb=%d %s mix=%d%% id=%08x", G_ON ? "BAT" : "tat", G.H, G.nb, G.mode ? "phan-du" : "tuyet-doi", G_MIX, G.sum);
  return b;
}
}  // namespace nn

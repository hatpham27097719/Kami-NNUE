// gamefmt.h - Port C++ cua bo doc van trong Book_Tool.html (module CT: parseMoves / resolve / playGame /
// detectFirst / detectResult / splitGames). Cung dinh dang: Viet (Xe 2 tien 1), gon (X2.4), toa do (H2-E2),
// dai so (Pc5, Nhg8), WXF/clubxiangqi (C2.5 h2+3), tieng Trung (炮二平五). Kiem thu doi chieu voi JS: nnue/test_gamefmt.js
#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <cstring>
#include <cstdlib>
namespace gamefmt {
typedef std::u32string S;
enum { R_NONE = 0, R_RED = 1, R_BLACK = -1 };  // R_NONE: hoa hoac khong ro (xem Game::draw)

struct Game {
  bool error = false;        // van loi giua chung (moves van giu phan doc duoc)
  std::string errMsg;
  std::vector<int> moves;    // from | (to<<7), o = hang*9+cot, hang 0 = hau Den (cung quy uoc engine)
  int result = R_NONE;
  bool draw = false;         // ket qua ghi ro la hoa
  bool firstRed = true;
  bool resultKnown = false;
  int errPly = 0;
};

#include "gamefmt_tables.inc"

// ---------- UTF-8 / chuan hoa ----------
inline S u8dec(const std::string& s) {
  S o; size_t i = 0, n = s.size();
  while (i < n) {
    unsigned char c = s[i]; uint32_t cp; int l;
    if (c < 0x80) { cp = c; l = 1; }
    else if ((c >> 5) == 6) { cp = c & 31; l = 2; }
    else if ((c >> 4) == 14) { cp = c & 15; l = 3; }
    else if ((c >> 3) == 30) { cp = c & 7; l = 4; }
    else { cp = 0xFFFD; l = 1; }
    for (int k = 1; k < l && i + k < n; k++) cp = (cp << 6) | (s[i + k] & 63);
    i += l; o.push_back(cp);
  }
  return o;
}
inline std::string u8enc(const S& s) {
  std::string o;
  for (uint32_t c : s) {
    if (c < 0x80) o += (char)c;
    else if (c < 0x800) { o += (char)(0xC0 | (c >> 6)); o += (char)(0x80 | (c & 63)); }
    else if (c < 0x10000) { o += (char)(0xE0 | (c >> 12)); o += (char)(0x80 | ((c >> 6) & 63)); o += (char)(0x80 | (c & 63)); }
    else { o += (char)(0xF0 | (c >> 18)); o += (char)(0x80 | ((c >> 12) & 63)); o += (char)(0x80 | ((c >> 6) & 63)); o += (char)(0x80 | (c & 63)); }
  }
  return o;
}
inline bool isWs(uint32_t c) {
  return c == 32 || (c >= 9 && c <= 13) || c == 0xA0 || c == 0x1680 || (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 ||
         c == 0x202F || c == 0x205F || c == 0x3000 || c == 0xFEFF;
}
inline bool isDig(uint32_t c) { return c >= '0' && c <= '9'; }
inline uint32_t lowerCp(uint32_t c) {
  if (c < 0x80) return (c >= 'A' && c <= 'Z') ? c + 32 : c;
  size_t lo = 0, hi = sizeof(LOWER_T) / sizeof(LOWER_T[0]);
  while (lo < hi) { size_t m = (lo + hi) / 2; if (LOWER_T[m][0] < c) lo = m + 1; else hi = m; }
  if (lo < sizeof(LOWER_T) / sizeof(LOWER_T[0]) && LOWER_T[lo][0] == c) return LOWER_T[lo][1];
  return c;
}
inline S toLower(S s) { for (auto& c : s) c = lowerCp(c); return s; }
inline uint32_t compose(uint32_t a, uint32_t b) {
  size_t n = sizeof(COMP_T) / sizeof(COMP_T[0]), lo = 0, hi = n;
  while (lo < hi) {
    size_t m = (lo + hi) / 2;
    if (COMP_T[m][0] < a || (COMP_T[m][0] == a && COMP_T[m][1] < b)) lo = m + 1; else hi = m;
  }
  if (lo < n && COMP_T[lo][0] == a && COMP_T[lo][1] == b) return COMP_T[lo][2];
  return 0;
}
inline S nfc(const S& s) {
  S o; o.reserve(s.size());
  for (uint32_t c : s) {
    if (c >= 0x300 && c <= 0x34F && !o.empty()) { uint32_t r = compose(o.back(), c); if (r) { o.back() = r; continue; } }
    o.push_back(c);
  }
  return o;
}
inline std::vector<S> splitWs(const S& s) {
  std::vector<S> r; S cur;
  for (uint32_t c : s) { if (isWs(c)) { if (!cur.empty()) { r.push_back(cur); cur.clear(); } } else cur.push_back(c); }
  if (!cur.empty()) r.push_back(cur);
  return r;
}
inline S A(const char* p) { S o; while (*p) o.push_back((unsigned char)*p++); return o; }

// ---------- ban co / luat (port pseudo, inCheck, legalMoves) ----------
struct Board { char b[10][9]; };
inline Board newBoard() {
  static const char* r[10] = {"rnbakabnr", "         ", " c     c ", "p p p p p", "         ", "         ", "P P P P P", " C     C ", "         ", "RNBAKABNR"};
  Board B; for (int i = 0; i < 10; i++) for (int j = 0; j < 9; j++) B.b[i][j] = r[i][j]; return B;
}
inline bool isRed(char c) { return c >= 'A' && c <= 'Z'; }
inline bool inb(int r, int c) { return r >= 0 && r < 10 && c >= 0 && c < 9; }
struct Mv { int r1, c1, r2, c2; };
static const int KN[8][4] = {{2,1,1,0},{2,-1,1,0},{-2,1,-1,0},{-2,-1,-1,0},{1,2,0,1},{-1,2,0,1},{1,-2,0,-1},{-1,-2,0,-1}};
inline void pseudo(const Board& B, int r, int c, std::vector<std::pair<int,int>>& out) {
  const auto& bd = B.b; char ch = bd[r][c]; bool red = isRed(ch); char t = red ? ch : ch - 32;
  auto add = [&](int a, int b) { char q = bd[a][b]; if (q == ' ' || isRed(q) != red) out.push_back({a, b}); };
  static const int D4[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
  if (t == 'R') {
    for (int d = 0; d < 4; d++) { int nr = r + D4[d][0], nc = c + D4[d][1];
      while (inb(nr, nc)) { char p = bd[nr][nc]; if (p == ' ') out.push_back({nr, nc}); else { if (isRed(p) != red) out.push_back({nr, nc}); break; } nr += D4[d][0]; nc += D4[d][1]; } }
  } else if (t == 'C') {
    for (int d = 0; d < 4; d++) { int nr = r + D4[d][0], nc = c + D4[d][1]; bool j = false;
      while (inb(nr, nc)) { char p = bd[nr][nc];
        if (!j) { if (p == ' ') out.push_back({nr, nc}); else j = true; }
        else if (p != ' ') { if (isRed(p) != red) out.push_back({nr, nc}); break; }
        nr += D4[d][0]; nc += D4[d][1]; } }
  } else if (t == 'N') {
    for (int i = 0; i < 8; i++) { const int* q = KN[i]; int nr = r + q[0], nc = c + q[1]; if (!inb(nr, nc)) continue; if (bd[r + q[2]][c + q[3]] != ' ') continue; add(nr, nc); }
  } else if (t == 'B') {
    static const int E[4][2] = {{2,2},{2,-2},{-2,2},{-2,-2}};
    for (int i = 0; i < 4; i++) { int nr = r + E[i][0], nc = c + E[i][1]; if (!inb(nr, nc)) continue; if (red ? nr < 5 : nr > 4) continue; if (bd[r + E[i][0] / 2][c + E[i][1] / 2] != ' ') continue; add(nr, nc); }
  } else if (t == 'A') {
    static const int Q[4][2] = {{1,1},{1,-1},{-1,1},{-1,-1}};
    for (int i = 0; i < 4; i++) { int nr = r + Q[i][0], nc = c + Q[i][1]; if (!inb(nr, nc) || nc < 3 || nc > 5) continue; if (red ? nr < 7 : nr > 2) continue; add(nr, nc); }
  } else if (t == 'K') {
    for (int i = 0; i < 4; i++) { int nr = r + D4[i][0], nc = c + D4[i][1]; if (!inb(nr, nc) || nc < 3 || nc > 5) continue; if (red ? nr < 7 : nr > 2) continue; add(nr, nc); }
  } else if (t == 'P') {
    int f = red ? -1 : 1; int nr = r + f; if (inb(nr, c)) add(nr, c);
    if (red ? r <= 4 : r >= 5) { if (inb(r, c - 1)) add(r, c - 1); if (inb(r, c + 1)) add(r, c + 1); }
  }
}
inline bool inCheck(const Board& B, bool red) {
  const auto& bd = B.b; int kr = -1, kc = -1;
  for (int r = 0; r < 10; r++) for (int c = 0; c < 9; c++) if (bd[r][c] == (red ? 'K' : 'k')) { kr = r; kc = c; }
  if (kr < 0) return true;
  char eR = red ? 'r' : 'R', eC = red ? 'c' : 'C', eN = red ? 'n' : 'N', eP = red ? 'p' : 'P', eK = red ? 'k' : 'K';
  static const int D[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
  for (int d = 0; d < 4; d++) { int nr = kr + D[d][0], nc = kc + D[d][1]; bool scr = false;
    while (inb(nr, nc)) { char p = bd[nr][nc];
      if (p != ' ') { if (!scr) { if (p == eR || (D[d][1] == 0 && p == eK)) return true; scr = true; } else { if (p == eC) return true; break; } }
      nr += D[d][0]; nc += D[d][1]; } }
  for (int i = 0; i < 8; i++) { int a = KN[i][0], b = KN[i][1], hr = kr + a, hc = kc + b;
    if (!inb(hr, hc) || bd[hr][hc] != eN) continue;
    bool tall = (a == 2 || a == -2); int lr = tall ? hr - a / 2 : hr, lc = tall ? hc : hc - b / 2;
    if (bd[lr][lc] == ' ') return true; }
  int pr = red ? kr - 1 : kr + 1;
  if (inb(pr, kc) && bd[pr][kc] == eP) return true;
  if (kc > 0 && bd[kr][kc - 1] == eP) return true;
  if (kc < 8 && bd[kr][kc + 1] == eP) return true;
  return false;
}
inline char applyMove(Board& B, const Mv& m) { char cp = B.b[m.r2][m.c2]; B.b[m.r2][m.c2] = B.b[m.r1][m.c1]; B.b[m.r1][m.c1] = ' '; return cp; }
inline std::vector<Mv> legalMoves(Board& B, bool red) {
  std::vector<Mv> out; std::vector<std::pair<int,int>> ps;
  for (int r = 0; r < 10; r++) for (int c = 0; c < 9; c++) {
    char ch = B.b[r][c]; if (ch == ' ' || isRed(ch) != red) continue;
    ps.clear(); pseudo(B, r, c, ps);
    for (auto& p : ps) { Mv m{r, c, p.first, p.second}; char cp = applyMove(B, m); bool bad = inCheck(B, red);
      B.b[m.r1][m.c1] = B.b[m.r2][m.c2]; B.b[m.r2][m.c2] = cp; if (!bad) out.push_back(m); }
  }
  return out;
}
inline int fileOf(bool red, int c) { return red ? 9 - c : c + 1; }
inline std::vector<int> sameTypeOnFile(const Board& B, char ch, int c) { std::vector<int> rows; for (int r = 0; r < 10; r++) if (B.b[r][c] == ch) rows.push_back(r); return rows; }

// ---------- nuoc di da parse ----------
struct PM {
  S text;
  int kind = 0;                     // 0 thuong, 1 toa do, 2 dai so
  std::string pieces;               // tap quan (R N B A C P K)
  char prefix = 0;                  // F L M hoac 0
  int file = 0; char verb = 0; int arg = 0;
  bool check = false;
  int fr = 0, fc = 0, tr = 0, tc = 0;       // toa do / dai so (dich)
  int ffile = -1, frow = -1; bool cap = false;  // dai so
  int ordAlt = 0, ordPos = 0;       // tieng Trung
};

// --- tieng Viet ---
inline bool pieceTok(const S& t) {
  static const S P[] = {A("xe"), A("xa"), U"m\u00e3", A("ma"), U"ph\u00e1o", A("phao"), U"t\u1ed1t", A("tot"), U"ch\u1ed1t", A("chot"),
                        U"s\u0129", U"s\u1ef9", A("si"), A("sy"), U"t\u01b0\u1ee3ng", U"t\u01b0\u01a1ng", A("tuong"), U"t\u01b0\u1edbng"};
  for (auto& p : P) if (t == p) return true; return false;
}
inline std::string pieceSet(const S& t) {
  if (t == A("xe") || t == A("xa")) return "R";
  if (t == U"m\u00e3" || t == A("ma")) return "N";
  if (t == U"ph\u00e1o" || t == A("phao")) return "C";
  if (t == U"t\u1ed1t" || t == A("tot") || t == U"ch\u1ed1t" || t == A("chot")) return "P";
  if (t == U"s\u0129" || t == U"s\u1ef9" || t == A("si") || t == A("sy")) return "A";
  if (t == U"t\u01b0\u1ee3ng") return "B";
  if (t == U"t\u01b0\u1edbng") return "K";
  return "KB";
}
inline char verbOf(const S& t) {
  if (t == U"ti\u1ebfn" || t == A("tien") || t == U"t\u1edbi" || t == A("toi")) return 'f';
  if (t == U"tho\u00e1i" || t == A("thoai") || t == A("lui")) return 'b';
  if (t == U"b\u00ecnh" || t == A("binh") || t == A("ngang")) return 'h';
  return 0;
}
inline char prefixOf(const S& t) {
  if (t == U"tr\u01b0\u1edbc" || t == A("truoc")) return 'F';
  if (t == A("sau")) return 'L';
  if (t == U"gi\u1eefa" || t == A("giua")) return 'M';
  return 0;
}
inline int numOf(const S& t) {
  if (t.size() == 1) { uint32_t c = t[0]; if (c >= '1' && c <= '9') return c - '0'; if (c == 'l' || c == 'I' || c == '|' || c == '!' || c == 'i') return 1; }
  return 0;
}
inline std::vector<S> tokenize(const S& text) {
  S s = nfc(text), a;
  for (uint32_t c : s) {
    if (c == 0xB7 || c == 0x2022 || c == '.' || c == ',' || c == ';' || c == ':' || c == '(' || c == ')' || c == '[' || c == ']' || c == '{' || c == '}' ||
        c == 0x2014 || c == 0x2013 || c == '-' || c == '_' || c == '*') c = ' ';
    a.push_back(c);
  }
  S b;  // ([^\s\d])(\d) -> '$1 $2'
  for (size_t i = 0; i < a.size(); i++) { b.push_back(a[i]); if (!isWs(a[i]) && !isDig(a[i]) && i + 1 < a.size() && isDig(a[i + 1])) b.push_back(' '); }
  S c2;  // (\d)([^\s\d]) -> '$1 $2'
  for (size_t i = 0; i < b.size(); i++) { c2.push_back(b[i]); if (isDig(b[i]) && i + 1 < b.size() && !isWs(b[i + 1]) && !isDig(b[i + 1])) c2.push_back(' '); }
  std::vector<S> raw = splitWs(c2), out;
  for (auto& w : raw) {
    bool keep = w.size() == 1 && (w[0] == 'l' || w[0] == 'I' || w[0] == '|' || w[0] == '!');
    out.push_back(keep ? w : toLower(w));
  }
  return out;
}
inline void parseMovesVn(const S& text, std::vector<PM>& res) {
  std::vector<S> tk = tokenize(text); size_t i = 0;
  while (i < tk.size()) {
    if (!pieceTok(tk[i])) { i++; continue; }
    size_t j = i + 1; char prefix = 0; int file = 0;
    char pf = j < tk.size() ? prefixOf(tk[j]) : 0; if (pf) { prefix = pf; j++; }
    int f = j < tk.size() ? numOf(tk[j]) : 0; if (f) { file = f; j++; }
    char v = j < tk.size() ? verbOf(tk[j]) : 0;
    if (!v || (!file && !prefix)) { i++; continue; }
    j++;
    int a = j < tk.size() ? numOf(tk[j]) : 0; if (!a) { i++; continue; }
    j++;
    PM p; for (size_t k = i; k < j; k++) { if (k > i) p.text.push_back(' '); p.text += tk[k]; }
    p.pieces = pieceSet(tk[i]); p.prefix = prefix; p.file = file; p.verb = v; p.arg = a; res.push_back(p);
    i = j;
  }
}
// --- gon: X2.4  Tg.5  Pt-5  M8.7+ ---
inline bool compactMove(const S& t, PM& out) {
  static const char* PCS[] = {"Tg", "X", "M", "P", "C", "B", "T", "S"};
  for (const char* pc : PCS) {
    S ps = A(pc); if (t.size() < ps.size() || S(t.begin(), t.begin() + ps.size()) != ps) continue;
    size_t i = ps.size(); uint32_t pre = 0;
    if (i < t.size() && (t[i] == 't' || t[i] == 's' || t[i] == 'g' || t[i] == 'T' || t[i] == 'S' || t[i] == 'G')) { pre = t[i]; i++; }
    int file = 0; if (i < t.size() && t[i] >= '1' && t[i] <= '9') { file = t[i] - '0'; i++; }
    if (i >= t.size()) continue;
    uint32_t sep = t[i]; if (!(sep == '.' || sep == '-' || sep == '/' || sep == '\\')) continue; i++;
    if (i >= t.size() || t[i] < '1' || t[i] > '9') continue; int arg = t[i] - '0'; i++;
    bool chk = false; if (i < t.size() && t[i] == '+') { chk = true; i++; }
    if (i != t.size()) continue;
    // khop regex; ap dung cac kiem tra sau regex cua JS
    if (!strcmp(pc, "Tg") && pre) return false;
    std::string pcs; char c0 = pc[0];
    if (!strcmp(pc, "Tg")) pcs = "K"; else if (c0 == 'X') pcs = "R"; else if (c0 == 'M') pcs = "N"; else if (c0 == 'P') pcs = "C";
    else if (c0 == 'C') pcs = "P"; else if (c0 == 'B') pcs = "P"; else if (c0 == 'T') pcs = "B"; else pcs = "A";
    char prefix = 0;
    if (pre) { uint32_t l = lowerCp(pre); prefix = l == 't' ? 'F' : (l == 's' ? 'L' : 'M'); }
    if (!file && !prefix) return false;
    out = PM(); out.text = t; out.pieces = pcs; out.prefix = prefix; out.file = file;
    out.verb = sep == '.' ? 'f' : (sep == '-' ? 'h' : 'b'); out.arg = arg; out.check = chk; return true;
  }
  return false;
}
// --- toa do: H2-E2 ---
inline bool coordMove(const S& t0, PM& out) {
  S t = t0; size_t i = 0;
  { size_t k = 0; while (k < t.size() && isDig(t[k])) k++; if (k > 0) { size_t d = k; while (d < t.size() && t[d] == '.') d++; if (d > k) i = d; } }
  auto isAI = [](uint32_t c) { return (c >= 'A' && c <= 'I') || (c >= 'a' && c <= 'i'); };
  if (i >= t.size() || !isAI(t[i])) return false; uint32_t f1 = t[i++];
  if (i >= t.size() || !isDig(t[i])) return false; uint32_t r1 = t[i++];
  if (i < t.size() && (t[i] == '-' || t[i] == 0x2013 || t[i] == 0x2014 || t[i] == 'x' || t[i] == 0xD7 || t[i] == ':')) i++;
  if (i >= t.size() || !isAI(t[i])) return false; uint32_t f2 = t[i++];
  if (i >= t.size() || !isDig(t[i])) return false; uint32_t r2 = t[i++];
  bool chk = false; if (i < t.size() && t[i] == '+') { chk = true; i++; }
  if (i != t.size()) return false;
  int fc = (int)((f1 >= 'a' ? f1 - 32 : f1) - 'A'), tc = (int)((f2 >= 'a' ? f2 - 32 : f2) - 'A'), fr = 9 - (int)(r1 - '0'), tr = 9 - (int)(r2 - '0');
  if (fr == tr && fc == tc) return false;
  out = PM(); out.kind = 1; out.fr = fr; out.fc = fc; out.tr = tr; out.tc = tc; out.check = chk;
  out.text.push_back(f1 >= 'a' ? f1 - 32 : f1); out.text.push_back(r1); out.text.push_back('-'); out.text.push_back(f2 >= 'a' ? f2 - 32 : f2); out.text.push_back(r2);
  return true;
}
// --- dai so: Pc5 Nhg8 Cgxc7 Rab10 ---
inline bool algMove(const S& t0, PM& out) {
  size_t i0 = 0;
  { size_t k = 0; while (k < t0.size() && isDig(t0[k])) k++; if (k > 0) { size_t d = k; while (d < t0.size() && t0[d] == '.') d++; if (d > k) i0 = d; } }
  size_t n = t0.size();
  if (i0 >= n) return false; uint32_t pc = t0[i0];
  if (!(pc == 'R' || pc == 'N' || pc == 'B' || pc == 'A' || pc == 'C' || pc == 'P' || pc == 'K')) return false;
  size_t p1 = i0 + 1;
  auto isAi = [](uint32_t c) { return c >= 'a' && c <= 'i'; };
  // thu cac phuong an cho nhom 2 (dis) theo thu tu cua regex: [a-i] | 10 | [1-9] | rong
  struct Dis { int len; int ff, fr; };
  std::vector<Dis> dopt;
  if (p1 < n && isAi(t0[p1])) dopt.push_back({1, (int)t0[p1] - 'a', -1});
  if (p1 + 1 < n && t0[p1] == '1' && t0[p1 + 1] == '0') dopt.push_back({2, -1, 10 - 10});
  if (p1 < n && t0[p1] >= '1' && t0[p1] <= '9') dopt.push_back({1, -1, 10 - (int)(t0[p1] - '0')});
  dopt.push_back({0, -1, -1});
  for (auto& d : dopt) {
    size_t i = p1 + d.len; bool cap = false;
    // nhom 3: [x× :-]? (tham lam, co quay lui)
    for (int takeCap = 1; takeCap >= 0; takeCap--) {
      size_t j = i; bool cp = false;
      if (takeCap) { if (j < n && (t0[j] == 'x' || t0[j] == 0xD7 || t0[j] == ':' || t0[j] == '-')) { cp = (t0[j] != '-'); j++; } else continue; }
      if (j >= n || !isAi(t0[j])) continue; int tc = (int)t0[j] - 'a'; j++;
      for (int tenRow = 1; tenRow >= 0; tenRow--) {
        size_t k = j; int row;
        if (tenRow) { if (k + 1 < n && t0[k] == '1' && t0[k + 1] == '0') { row = 10; k += 2; } else continue; }
        else { if (k < n && t0[k] >= '1' && t0[k] <= '9') { row = t0[k] - '0'; k++; } else continue; }
        bool chk = false; if (k < n && t0[k] == '+') { chk = true; k++; }
        while (k < n && (t0[k] == '#' || t0[k] == '!' || t0[k] == '?')) k++;
        if (k != n) continue;
        out = PM(); out.kind = 2; out.text = S(t0.begin() + i0, t0.end());
        out.pieces = std::string(1, (char)pc); out.ffile = d.ff; out.frow = d.fr; out.cap = cp; out.tr = 10 - row; out.tc = tc; out.check = chk;
        (void)cap; return true;
      }
    }
  }
  return false;
}
// --- WXF / clubxiangqi ---
inline bool siteLetter(uint32_t c) { return c && std::string("RHCPEABKrhcpeabk").find((char)c) != std::string::npos && c < 128; }
inline std::string sitePc(uint32_t c) {
  char u = (char)(c >= 'a' ? c - 32 : c);
  switch (u) { case 'R': return "R"; case 'H': return "N"; case 'C': return "C"; case 'P': return "P"; case 'E': return "B"; case 'B': return "B"; case 'A': return "A"; default: return "K"; }
}
inline bool siteMove(const S& t, PM& out) {
  if (t.size() == 4 && siteLetter(t[0])) {
    // A: L d [.+-] d
    if (t[1] >= '1' && t[1] <= '9' && (t[2] == '.' || t[2] == '+' || t[2] == '-') && t[3] >= '1' && t[3] <= '9') {
      out = PM(); out.text = t; out.pieces = sitePc(t[0]); out.file = t[1] - '0'; out.verb = t[2] == '.' ? 'h' : (t[2] == '+' ? 'f' : 'b'); out.arg = t[3] - '0'; return true; }
    // B: L [+-] [.+-] d
    if ((t[1] == '+' || t[1] == '-') && (t[2] == '.' || t[2] == '+' || t[2] == '-') && t[3] >= '1' && t[3] <= '9') {
      out = PM(); out.text = t; out.pieces = sitePc(t[0]); out.prefix = t[1] == '+' ? 'F' : 'L'; out.verb = t[2] == '.' ? 'h' : (t[2] == '+' ? 'f' : 'b'); out.arg = t[3] - '0'; return true; }
  }
  if (t.size() == 5 && (t[0] == 'P' || t[0] == 'p') && (t[1] == '+' || t[1] == '-' || t[1] == '.') && t[2] >= '1' && t[2] <= '9' &&
      (t[3] == '.' || t[3] == '+' || t[3] == '-') && t[4] >= '1' && t[4] <= '9') {
    out = PM(); out.text = t; out.pieces = "P"; out.prefix = t[1] == '+' ? 'F' : (t[1] == '-' ? 'L' : 'M'); out.file = t[2] - '0';
    out.verb = t[3] == '.' ? 'h' : (t[3] == '+' ? 'f' : 'b'); out.arg = t[4] - '0'; return true; }
  return false;
}
inline bool siteDetect(const S& s) {
  size_t n = s.size();
  for (size_t i = 0; i <= n; i++) {
    if (!(i == 0 || (i > 0 && isWs(s[i - 1])))) continue;
    // phuong an co tien to \d+\.+\s* roi khong tien to
    for (int pre = 1; pre >= 0; pre--) {
      size_t j = i;
      if (pre) {
        size_t k = j; while (k < n && isDig(s[k])) k++; if (k == j) continue;
        size_t d = k; while (d < n && s[d] == '.') d++; if (d == k) continue;
        while (d < n && isWs(s[d])) d++; j = d;
      }
      if (j + 4 > n) continue;
      uint32_t a = s[j], b = s[j + 1], c = s[j + 2], d = s[j + 3];
      if (!(a < 128 && std::string("RHEAKrheak").find((char)a) != std::string::npos)) continue;
      if (!((b >= '1' && b <= '9') || b == '+' || b == '-')) continue;
      if (!(c == '.' || c == '+' || c == '-')) continue;
      if (!(d >= '1' && d <= '9')) continue;
      if (j + 4 == n || isWs(s[j + 4])) return true;
    }
  }
  return false;
}
inline void parseSite(const S& text, std::vector<PM>& res) {
  for (auto& r : splitWs(text)) {
    S t = r; size_t k = 0; while (k < t.size() && isDig(t[k])) k++;
    if (k > 0) { size_t d = k; while (d < t.size() && t[d] == '.') d++;
      if (d > k) { if (d == t.size()) continue; if ((t[d] >= 'A' && t[d] <= 'Z') || (t[d] >= 'a' && t[d] <= 'z')) t = S(t.begin() + d, t.end()); } }
    PM p; if (siteMove(t, p)) res.push_back(p);
  }
}
// --- tieng Trung ---
inline char cnPiece(uint32_t c) {
  switch (c) {
    case 0x8eca: case 0x8f66: case 0x4fe5: return 'R';
    case 0x99ac: case 0x9a6c: case 0x508c: return 'N';
    case 0x8c61: case 0x76f8: return 'B';
    case 0x58eb: case 0x4ed5: return 'A';
    case 0x5c07: case 0x5c06: case 0x5e25: case 0x5e05: return 'K';
    case 0x70ae: case 0x7832: case 0x5305: return 'C';
    case 0x5352: case 0x5175: return 'P';
  } return 0;
}
inline int cnNum(uint32_t c) {
  switch (c) { case 0x4e00: return 1; case 0x4e8c: return 2; case 0x4e09: return 3; case 0x56db: return 4; case 0x4e94: return 5; case 0x516d: return 6; case 0x4e03: return 7; case 0x516b: return 8; case 0x4e5d: return 9; }
  if (c >= 0xff11 && c <= 0xff19) return c - 0xff10;
  if (c >= '1' && c <= '9') return c - '0';
  return 0;
}
inline bool cnNumCh(uint32_t c) { return cnNum(c) != 0; }
inline void parseChinese(const S& t, std::vector<PM>& res) {
  size_t i = 0, n = t.size();
  while (i < n) {
    size_t j = i; uint32_t g1 = 0;
    auto isG1 = [](uint32_t c) { return c == 0x524d || c == 0x5f8c || c == 0x540e || c == 0x4e2d || c == 0x4e8c || c == 0x4e09 || c == 0x56db || c == 0x4e94; };
    if (j < n && isG1(t[j]) && j + 1 < n && cnPiece(t[j + 1])) { g1 = t[j]; j++; }
    if (j >= n || !cnPiece(t[j])) { i++; continue; }
    uint32_t pcc = t[j++]; uint32_t g3 = 0;
    if (j < n && cnNumCh(t[j]) && j + 1 < n && (t[j + 1] == 0x9032 || t[j + 1] == 0x8fdb || t[j + 1] == 0x9000 || t[j + 1] == 0x5e73)) { g3 = t[j]; j++; }
    if (j >= n || !(t[j] == 0x9032 || t[j] == 0x8fdb || t[j] == 0x9000 || t[j] == 0x5e73)) { i++; continue; }
    uint32_t vb = t[j++];
    if (j >= n || !cnNumCh(t[j])) { i++; continue; }
    uint32_t g5 = t[j++];
    size_t endpos = j;
    char piece = cnPiece(pcc);
    int ord = g1 ? cnNum(g1) : 0;
    char pre = 0; if (g1 && !ord) pre = g1 == 0x524d ? 'F' : (g1 == 0x4e2d ? 'M' : 'L');
    int file = g3 ? cnNum(g3) : 0, arg = cnNum(g5);
    char verb = vb == 0x5e73 ? 'h' : (vb == 0x9000 ? 'b' : 'f');
    PM p; p.text = S(t.begin() + i, t.begin() + endpos);
    bool skip = false;
    if (ord) { if (file || piece != 'P') skip = true; else { p.ordPos = ord; p.pieces = "P"; p.verb = verb; p.arg = arg; } }
    else {
      if (!arg || (pre && file) || (!pre && !file)) skip = true;
      else { p.ordAlt = (piece == 'P' && file >= 2 && file <= 5 && !pre) ? file : 0; p.pieces = std::string(1, piece); p.prefix = pre; p.file = file; p.verb = verb; p.arg = arg; }
    }
    if (!skip) res.push_back(p);
    i = endpos;
  }
}
inline bool hasHan(const S& s) { for (uint32_t c : s) if (c >= 0x4e00 && c <= 0x9fff) return true; return false; }
inline std::vector<PM> parseMoves(const S& text) {
  std::vector<PM> res;
  if (hasHan(text)) { parseChinese(text, res); return res; }
  if (siteDetect(text)) { parseSite(text, res); return res; }
  std::vector<S> raw = splitWs(text), buf; (void)buf;
  S seg; bool have = false;
  auto flush = [&]() { if (have) { parseMovesVn(seg, res); seg.clear(); have = false; } };
  for (auto& r : raw) {
    S t = r; size_t a = 0; while (a < t.size() && (t[a] == '(' || t[a] == '[')) a++; t = S(t.begin() + a, t.end());
    while (!t.empty() && (t.back() == ',' || t.back() == ';' || t.back() == ':' || t.back() == ')' || t.back() == ']')) t.pop_back();
    PM p;
    if (compactMove(t, p) || coordMove(t, p) || algMove(t, p)) { flush(); res.push_back(p); }
    else { if (have) seg.push_back(' '); seg += r; have = true; }
  }
  flush();
  return res;
}

// ---------- resolve / playGame ----------
struct Res { bool err = false; Mv mv{0,0,0,0}; std::vector<Mv> alts; std::string msg; };
inline Res resolve(Board& bd, bool red, const PM& pm) {
  std::vector<Mv> legal = legalMoves(bd, red); Res R; int fw = red ? -1 : 1; std::vector<Mv> cand;
  if (pm.kind == 1) {
    for (auto& L : legal) if (L.r1 == pm.fr && L.c1 == pm.fc && L.r2 == pm.tr && L.c2 == pm.tc) { R.mv = L; return R; }
    R.err = true; R.msg = "nuoc toa do khong hop le"; return R;
  }
  if (pm.kind == 2) {
    std::vector<Mv> ac;
    for (auto& L : legal) { char cz = bd.b[L.r1][L.c1]; char up = isRed(cz) ? cz : cz - 32;
      if (pm.pieces[0] != up) continue;
      if (L.r2 != pm.tr || L.c2 != pm.tc) continue;
      if (pm.ffile >= 0 && L.c1 != pm.ffile) continue;
      if (pm.frow >= 0 && L.r1 != pm.frow) continue;
      if (pm.cap && bd.b[L.r2][L.c2] == ' ') continue;
      ac.push_back(L); }
    if (ac.size() > 1 && pm.ffile < 0 && pm.frow < 0) { std::vector<Mv> av; for (auto& q : ac) if (q.c1 == pm.tc) av.push_back(q); if (av.size() == 1) ac = av; }
    if (ac.size() == 1) { R.mv = ac[0]; return R; }
    R.err = true; R.msg = ac.empty() ? "khong co nuoc khop (dai so)" : "nuoc mo ho (dai so)"; if (ac.size() > 1) R.alts = ac; return R;
  }
  for (auto& m : legal) {
    char ch = bd.b[m.r1][m.c1]; char t = isRed(ch) ? ch : ch - 32;
    if (pm.ordPos) continue;
    if (pm.pieces.find(t) == std::string::npos) continue;
    int dr = m.r2 - m.r1, dc = m.c2 - m.c1;
    if (pm.verb == 'h') { if (dr != 0) continue; if (fileOf(red, m.c2) != pm.arg) continue; }
    else {
      if (dr == 0) continue;
      if (pm.verb == 'f' && dr * fw < 0) continue; if (pm.verb == 'b' && dr * fw > 0) continue;
      if (t == 'N' || t == 'B' || t == 'A') { if (fileOf(red, m.c2) != pm.arg) continue; }
      else { if (std::abs(dr) != pm.arg) continue; if (dc != 0) continue; }
    }
    if (pm.file && fileOf(red, m.c1) != pm.file) continue;
    if (pm.prefix) {
      std::vector<int> rows = sameTypeOnFile(bd, ch, m.c1); if (rows.size() < 2) continue;
      std::sort(rows.begin(), rows.end(), [&](int a, int b) { return red ? a < b : b < a; });
      size_t idx = std::find(rows.begin(), rows.end(), m.r1) - rows.begin();
      char lab = idx == 0 ? 'F' : (idx == rows.size() - 1 ? 'L' : 'M'); if (lab != pm.prefix) continue;
    }
    cand.push_back(m);
  }
  if (cand.size() == 1) { R.mv = cand[0]; return R; }
  if (cand.empty() && (pm.ordAlt || pm.ordPos)) {
    int ordN = pm.ordAlt ? pm.ordAlt : pm.ordPos;
    for (auto& om : legal) { char oc = bd.b[om.r1][om.c1]; if ((isRed(oc) ? oc : oc - 32) != 'P') continue;
      int odr = om.r2 - om.r1;
      if (pm.verb == 'h') { if (odr != 0 || fileOf(red, om.c2) != pm.arg) continue; }
      else { if (odr == 0 || (pm.verb == 'f' && odr * fw < 0) || (pm.verb == 'b' && odr * fw > 0) || std::abs(odr) != pm.arg || om.c2 != om.c1) continue; }
      std::vector<int> orows = sameTypeOnFile(bd, oc, om.c1); if (orows.size() < 3) continue;
      std::sort(orows.begin(), orows.end(), [&](int x, int y) { return red ? x < y : y < x; });
      if ((int)(std::find(orows.begin(), orows.end(), om.r1) - orows.begin()) + 1 != ordN) continue;
      cand.push_back(om); }
    if (cand.size() == 1) { R.mv = cand[0]; return R; }
  }
  R.err = true; R.msg = cand.empty() ? "khong co nuoc khop" : "nuoc mo ho (can them truoc/sau)"; return R;
}
struct PlayOut { std::vector<int> moves; bool error = false; bool amb = false; int ply = 0; std::string msg; };
inline int packMv(const Mv& m) { return (m.r1 * 9 + m.c1) | ((m.r2 * 9 + m.c2) << 7); }
struct Player {
  std::vector<PM> pms; int budget = 4000;
  PlayOut run(size_t i, Board bd, bool red, std::vector<int> out) {
    for (; i < pms.size(); i++) {
      Res r = resolve(bd, red, pms[i]);
      if (r.err) {
        if (r.alts.size() > 1 && budget > 0) {
          std::vector<PlayOut> ok; size_t a;
          for (a = 0; a < r.alts.size() && budget > 0; a++) {
            budget--;
            Mv m2 = r.alts[a]; Board b2 = bd; std::vector<int> o2 = out; o2.push_back(packMv(m2));
            applyMove(b2, m2);
            if (pms[i].check && !inCheck(b2, !red)) continue;
            PlayOut res = run(i + 1, b2, !red, o2);
            if (!res.error || res.amb) ok.push_back(res);
          }
          PlayOut e; e.moves = out; e.error = true; e.amb = true; e.ply = (int)i + 1;
          if (a < r.alts.size()) { e.msg = r.msg + " (qua nhieu kha nang can thu)"; return e; }
          if (ok.size() == 1) return ok[0];
          e.msg = r.msg; return e;
        }
        PlayOut e; e.moves = out; e.error = true; e.amb = r.alts.size() > 1; e.ply = (int)i + 1; e.msg = r.msg; return e;
      }
      Mv m = r.mv; out.push_back(packMv(m)); applyMove(bd, m);
      if (pms[i].check && !inCheck(bd, !red)) { out.pop_back(); PlayOut e; e.moves = out; e.error = true; e.ply = (int)i + 1; e.msg = "co dau + (chieu) nhung nuoc nay khong chieu"; return e; }
      red = !red;
    }
    PlayOut o; o.moves = out; return o;
  }
};

// ---------- phat hien ben di truoc / ket qua ----------
inline bool matchWord(const S& t, size_t i, const S& w) { if (i + w.size() > t.size()) return false; for (size_t k = 0; k < w.size(); k++) if (t[i + k] != w[k]) return false; return true; }
// tra ve do dai neu khop mot trong cac tu, ghi isRedWord
inline size_t matchSide(const S& t, size_t i, bool& red) {
  static const S RW[] = {U"\u0111\u1ecf", A("do")}, BW[] = {U"\u0111en", A("den")};
  for (auto& w : RW) if (matchWord(t, i, w)) { red = true; return w.size(); }
  for (auto& w : BW) if (matchWord(t, i, w)) { red = false; return w.size(); }
  return 0;
}
inline size_t skipWs1(const S& t, size_t i) { size_t j = i; while (j < t.size() && isWs(t[j])) j++; return j == i ? 0 : j - i; }
// -1 chua ro, 1 do, 0 den
inline int detectFirst(const std::string& text8) {
  S t = toLower(nfc(u8dec(text8))); int last = -1; size_t i = 0;
  while (i < t.size()) {
    bool red; size_t l = matchSide(t, i, red);
    if (l) { size_t j = i + l, w = skipWs1(t, j);
      if (w) { j += w; size_t l2 = 0; if (matchWord(t, j, A("di"))) l2 = 2; else if (matchWord(t, j, U"\u0111i")) l2 = 2;
        if (l2) { j += l2; size_t w2 = skipWs1(t, j);
          if (w2) { j += w2; size_t l3 = 0; if (matchWord(t, j, U"tr\u01b0\u1edbc")) l3 = 5; else if (matchWord(t, j, A("truoc"))) l3 = 5;
            if (l3) { last = red ? 1 : 0; i = j + l3; continue; } } } } }
    i++;
  }
  return last;
}
// 'R','B' (mau) , 'F','S' (thu tu), 'D' hoa, 0 khong ro
inline char detectResult(const std::string& text8) {
  S orig = u8dec(text8), t = toLower(nfc(orig)); char last = 0; long at = -1; size_t i = 0;
  while (i < t.size()) {
    bool red; size_t l = matchSide(t, i, red);
    if (l) { size_t j = i + l, w = skipWs1(t, j);
      if (w) { j += w; size_t l2 = 0; if (matchWord(t, j, U"th\u1eafng")) l2 = 5; else if (matchWord(t, j, A("thang"))) l2 = 5;
        if (l2) { last = red ? 'R' : 'B'; at = (long)i; i = j + l2; continue; } } }
    i++;
  }
  // (?:^|\s)(1/2-1/2|1-0|0-1)(?=\s|$)
  i = 0;
  while (i <= t.size()) {
    size_t starts[2]; int ns = 0; if (i == 0) starts[ns++] = 0; if (i < t.size() && isWs(t[i])) starts[ns++] = i + 1;
    bool hit = false;
    for (int q = 0; q < ns && !hit; q++) { size_t j = starts[q];
      const S* ws[3] = {nullptr, nullptr, nullptr}; static const S W0 = A("1/2-1/2"), W1 = A("1-0"), W2 = A("0-1"); ws[0] = &W0; ws[1] = &W1; ws[2] = &W2;
      for (int k = 0; k < 3; k++) if (matchWord(t, j, *ws[k])) { size_t e = j + ws[k]->size();
        if (e == t.size() || isWs(t[e])) { if ((long)i >= at) { last = k == 1 ? 'F' : (k == 2 ? 'S' : 'D'); at = (long)i; } i = e; hit = true; break; } }
    }
    if (!hit) i++;
  }
  // chu Han
  i = 0;
  while (i < orig.size()) {
    size_t l = 0; char kind = 0; uint32_t c = orig[i];
    auto win = [&](uint32_t x) { return x == 0x52dd || x == 0x80dc; };
    if (c == 0x7d05 || c == 0x7ea2 || c == 0x9ed1) {
      size_t j = i + 1; if (j < orig.size() && orig[j] == 0x65b9) j++;
      if (j < orig.size() && win(orig[j])) { l = j + 1 - i; kind = (c == 0x9ed1) ? 'B' : 'R'; }
    } else if (c == 0x548c && i + 1 < orig.size() && (orig[i + 1] == 0x68cb || orig[i + 1] == 0x5c40)) { l = 2; kind = 'D'; }
    if (l) { if ((long)i >= at) { last = kind; at = (long)i; } i += l; } else i++;
  }
  return last;
}
inline std::vector<std::string> splitGames(const std::string& t) {
  std::vector<std::string> out; std::string cur; size_t i = 0, n = t.size();
  auto trim = [](std::string s) { size_t a = 0, b = s.size(); auto sp = [](unsigned char c) { return c == ' ' || (c >= 9 && c <= 13); };
    while (a < b && sp(s[a])) a++; while (b > a && sp(s[b - 1])) b--; return s.substr(a, b - a); };
  auto push = [&]() { std::string x = trim(cur); if (!x.empty()) out.push_back(x); cur.clear(); };
  while (i <= n) {
    size_t e = t.find('\n', i); if (e == std::string::npos) e = n;
    std::string line = trim(t.substr(i, e - i)); bool sep = false;
    if (line == "\xE2\x80\xA6") sep = true;
    else if (line.size() >= 3) { sep = true; for (char c : line) if (c != '.') { sep = false; break; } }
    if (sep) push(); else { cur += t.substr(i, e - i); cur += '\n'; }
    i = e + 1;
  }
  push(); return out;
}
// Doc 1 van: firstRed=true => lay tu detectFirst, mac dinh Do di truoc (nhu Book Tool)
inline Game readGame(const std::string& text8, bool defFirstRed = true) {
  Game G; int fr = detectFirst(text8); G.firstRed = fr < 0 ? defFirstRed : (fr == 1);
  Player P; P.pms = parseMoves(u8dec(text8));
  PlayOut o = P.run(0, newBoard(), G.firstRed, {});
  G.moves = o.moves; G.error = o.error; G.errMsg = o.msg; G.errPly = o.ply;
  char r = detectResult(text8);
  if (r) {
    G.resultKnown = true;
    bool wf = false; int w = 0;  // w: 1 do, -1 den, 0 hoa
    if (r == 'D') w = 0; else if (r == 'R') w = 1; else if (r == 'B') w = -1;
    else if (r == 'F') w = G.firstRed ? 1 : -1; else w = G.firstRed ? -1 : 1;
    (void)wf; G.result = w == 1 ? R_RED : (w == -1 ? R_BLACK : R_NONE); G.draw = (w == 0);
  }
  return G;
}
}  // namespace gamefmt

// KamiEngine – C++ port of the CoTuongKami JS engine (MAINACTIVITY 9_10 / fixed20 "DemNguoc").
// Board: 90 chars, row-major (r*9+c), row0 = Black back rank. Chars: RNBAKCP (red) rnbakcp (black), ' ' or '.' = empty.
// Move: packed int  from | (to<<7), square = r*9+c.
#pragma once
#include <stdint.h>
namespace kami {
struct Rep {                 // lich su lap nuoc (tuong ung _RH/_RH2/_RCH/_RCP/_REPN cua ban JS)
  int n;                     // chi so vi tri hien tai (= so nuoc da di); n<0 => tat luat lap
  const int32_t *h1, *h2;    // zobrist 2x32 cua tung vi tri 0..n
  const uint8_t *ch, *cp;    // ch: ben vua di dang chieu; cp: nuoc di vao la an quan
};
struct Result { int mv; int d; double sc; double nodes; bool only; };

void   init();
void   setFlags(int nd, int x, int open, int xs);      // -1 = giu nguyen
void   ttClear();
bool   setHashMB(int mb);   // doi kich thuoc bang bam (MB, lam tron xuong luy thua 2); false neu dang tim kiem
int    getHashMB();
void   clearHeur();
void   stop();
void   setPredict(int on);  // 1 = (mac dinh) khong bat dau do sau moi neu du doan khong kip CAP*0.9; 0 = chi dung quy tac 0.85
void   setThreads(int n);   // so luong tim kiem (Lazy SMP). Mac dinh 1 (khop tung nut voi ban JS)
int    getThreads();
void   setTrace(void (*cb)(int depth,double score,double ms,double nodes)); // goi sau moi do sau hoan tat (luong chinh)                                         // goi tu thread khac de dung search
Result search(const char* b90, bool red, const int* moves, const int* pen, int n,
              int maxD, int capMs, int d0, int hmv, double hsc, int ply, const Rep* rep);
void   resetStop();                                    // xoa co stop (truoc khi chay searchW)
Result searchW(int wid, const char* b90, bool red, const int* moves, int n, int maxD, int capMs, int ply); // 1 luong, worker rieng wid=1..16
bool   moveSafe(const char* b90, bool red, int mv, int capMs, int ply, const Rep* rep);
int    ponderMove(const char* b90, bool red, int mv);  // 0 = khong co
int    legalMoves(const char* b90, bool red, int* out);
uint64_t perft(const char* b90, bool red, int d);
double evalPos(const char* b90, bool red, int ply, int chk /*-1 = tu tinh*/);
double evalRedAt(const char* b90, int ply);
#ifdef KAMI_TUNE
void setTune(const double* p, int n);
int tuneCount();
#endif
double evalRedUtil(const char* b90, int ply);   // nhu evalRedAt nhung dung worker + khoa rieng: goi duoc luc dang tim kiem
void   posInfo(const char* b90, bool red, int32_t* h1, int32_t* h2, int* chk); // hash + ben di dang bi chieu
double evalBase(const char* b90, bool red, int ply, int chk);
// ---- NNUE (nnue.h). Mang nhung san trong nnue_net.inc; co the nap them tu tep qua nnueLoad (goi khi khong tim kiem).
bool nnueLoad(const uint8_t* data, int len);          // false neu tep sai dinh dang (giu mang cu) hoac dang tim kiem
bool nnueSet(int on, int mixPct);                      // false neu dang tim kiem/ponder (khong doi).  on: 0/1 (-1 giu); mixPct 0..200 (-1 giu): tuyet doi = tron voi HCE, phan du = he so
int  nnueInfo(char* buf, int cap);                     // mo ta ngan (UTF-8), tra ve do dai
}

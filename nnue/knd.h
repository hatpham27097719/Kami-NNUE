// KND = "Kami Net Data": tep nhi phan cac vi tri huan luyen NNUE (moi ban ghi 56 byte, little-endian).
// Ban co dung ma quan cua engine (0 trong, 1..7 Do R N B A K C P, 9..15 Den r n b a k c p), 2 o / byte, o 0 = hang 0 cot 0.
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdio.h>
namespace knd {
struct Rec {
  uint8_t  pk[45];   // 90 o x 4 bit
  uint8_t  flags;    // bit0: ben di la DO; bit1: ben di dang bi chieu; bit2: nuoc tot nhat la an quan
  uint8_t  ply;      // so nuoc da di (>=255 => 255)
  uint8_t  pad0;
  int16_t  score;    // diem tim kiem (cp, goc nhin ben di), da cat +-3000
  int16_t  hce;      // diem ham danh gia tay (cp, goc nhin ben di)
  uint16_t mv;       // nuoc tot nhat from|to<<7 (0 neu khong co)
  int8_t   result;   // ket qua van (goc nhin ben di): +1 thang, 0 hoa, -1 thua
  uint8_t  pad1;
};
static_assert(sizeof(Rec)==56,"Rec 56 byte");
inline int codeOf(char ch){switch(ch){case 'R':return 1;case 'N':return 2;case 'B':return 3;case 'A':return 4;case 'K':return 5;case 'C':return 6;case 'P':return 7;
  case 'r':return 9;case 'n':return 10;case 'b':return 11;case 'a':return 12;case 'k':return 13;case 'c':return 14;case 'p':return 15;default:return 0;}}
inline char charOf(int c){static const char*T=".RNBAKCP.rnbakcp";return T[c&15];}
inline void packBoard(const char*b90,uint8_t*pk){for(int i=0;i<45;i++){pk[i]=(uint8_t)(codeOf(b90[2*i])|(codeOf(b90[2*i+1])<<4));}}
inline void unpackBoard(const uint8_t*pk,char*b90){for(int i=0;i<45;i++){b90[2*i]=charOf(pk[i]&15);b90[2*i+1]=charOf(pk[i]>>4);}b90[90]=0;}
inline void unpackCodes(const uint8_t*pk,uint8_t*c90){for(int i=0;i<45;i++){c90[2*i]=pk[i]&15;c90[2*i+1]=pk[i]>>4;}}
}

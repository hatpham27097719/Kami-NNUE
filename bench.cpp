#include "engine.h"
#include <cstdio>
#include <initializer_list>
using namespace kami;
int main(){init();const char*S="rnbakabnr..........c.....c.p.p.p.p.p..................P.P.P.P.P.C.....C..........RNBAKABNR";
 int mv[200];int n=legalMoves(S,true,mv);for(int cap:{1000,5000}){ttClear();clearHeur();Result r=search(S,true,mv,nullptr,n,30,cap,0,0,0,0,nullptr);
 printf("cap %d ms: depth %d, nodes %.0f, %.0f knps, score %.1f\n",cap,r.d,r.nodes,r.nodes/cap,r.sc);}}

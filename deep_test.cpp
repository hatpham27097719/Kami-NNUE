// Kiem tra an toan khi tran depth cao (maxD=48): chay duoi ASAN/UBSAN
#include "engine.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
using namespace kami;
int main(int argc,char**argv){init();std::ifstream in(argv[1]);std::string line;int idx=0;double maxd=0;
 while(std::getline(in,line)){std::istringstream ss(line);std::string b;int red,ply;ss>>b>>red>>ply;int mv[200];int n=legalMoves(b.c_str(),red,mv);if(n<2)continue;
  ttClear();clearHeur();setFlags(0,-1,-1,-1);Result r=search(b.c_str(),red,mv,nullptr,n,48,700,0,0,0,ply,nullptr);
  printf("pos %2d ply %3d: depth %d nodes %.0f sc %.1f\n",idx++,ply,r.d,r.nodes,r.sc);if(r.d>maxd)maxd=r.d;}
 printf("max depth reached %.0f\n",maxd);}

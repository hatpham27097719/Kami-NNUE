// Host test: perft + so khop voi ket qua cua engine JS (ref.txt) + toc do.
#include "engine.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <fstream>
#include <sstream>
#include <vector>
#include <cmath>
#include <chrono>
using namespace kami;
static const char* START="rnbakabnr..........c.....c.p.p.p.p.p..................P.P.P.P.P.C.....C..........RNBAKABNR";
int main(int argc,char**argv){
  init();
  uint64_t exp[]={0,44,1920,79666,3290240,133312995};int fails=0;
  for(int d=1;d<=5;d++){auto t=std::chrono::steady_clock::now();uint64_t n=perft(START,true,d);double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
    printf("perft %d = %llu %s  (%.0f ms, %.1f Mn/s)\n",d,(unsigned long long)n,n==exp[d]?"OK":"SAI",ms,n/ms/1000);if(n!=exp[d])fails++;}
  if(argc>1){std::ifstream in(argv[1]);std::string line;int idx=0,bad=0;
    while(std::getline(in,line)){std::istringstream ss(line);std::string b;int red,ply,maxD,mp,d;double sc,nodes,ev;ss>>b>>red>>ply>>maxD>>mp>>d>>sc>>nodes>>ev;
      int rn=-1;std::vector<int32_t> rh1,rh2;std::vector<uint8_t> rch,rcp;bool hasRep=false;
      if(ss>>rn){for(int j=0;j<=rn;j++){std::string tok;ss>>tok;int a,b2,c,e2;sscanf(tok.c_str(),"%d,%d,%d,%d",&a,&b2,&c,&e2);rh1.push_back(a);rh2.push_back(b2);rch.push_back(c);rcp.push_back(e2);}hasRep=true;}
      Rep rp;rp.n=rn;rp.h1=rh1.data();rp.h2=rh2.data();rp.ch=rch.data();rp.cp=rcp.data();
      int mv[200];int n=legalMoves(b.c_str(),red,mv);
      ttClear();clearHeur();setFlags(0,-1,-1,-1);
      Result r=search(b.c_str(),red,mv,nullptr,n,maxD,1000000000,0,0,0,ply,hasRep?&rp:nullptr);
      double e=evalPos(b.c_str(),red,ply,-1);
      bool ok=r.mv==mp&&r.d==d&&r.nodes==nodes&&std::fabs(r.sc-sc)<1e-9&&(hasRep||std::fabs(e-ev)<1e-9);
      if(!hasRep&&std::fabs(e-ev)>1e-9)printf("   EVAL C++=%.6f JS=%.6f\n",e,ev);printf("pos %2d ply %3d: move %s d=%d sc=%.3f nodes=%.0f | JS: d=%d sc=%.3f nodes=%.0f  %s\n",idx,ply,r.mv==mp?"=":"!=",r.d,r.sc,r.nodes,d,sc,nodes,ok?"OK":"KHAC");
      if(!ok)bad++;idx++;}
    printf("%d vi tri, %d khac\n",idx,bad);fails+=bad;}
  return fails?1:0;}

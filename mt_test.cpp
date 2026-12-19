// Kiem thu da luong (Lazy SMP): nuoc tra ve hop le, dung (stop) kip thoi, khong dua du lieu (chay duoi TSAN/ASAN).
#include "engine.h"
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <chrono>
#include <vector>
using namespace kami;
static int fails=0;
static void check(bool ok,const char*m){printf("%s %s\n",ok?"OK  ":"FAIL",m);if(!ok)fails++;}
int main(int argc,char**argv){
  init();std::ifstream in(argv[1]);std::string line;int capMs=argc>2?atoi(argv[2]):600;
  struct P{std::string b;int red,ply;};std::vector<P> ps;
  while(std::getline(in,line)){std::istringstream ss(line);P p;ss>>p.b>>p.red>>p.ply;int mv[200];if(legalMoves(p.b.c_str(),p.red,mv)>=2)ps.push_back(p);if(ps.size()>=8)break;}
  for(int T:{1,2,3,4}){
    setThreads(T);int illegal=0;double sumd=0,sumn=0;
    for(size_t i=0;i<ps.size();i++){const P&p=ps[i];int mv[200];int n=legalMoves(p.b.c_str(),p.red,mv);
      ttClear();clearHeur();setFlags(0,-1,-1,-1);
      Result r=search(p.b.c_str(),p.red,mv,nullptr,n,40,capMs,0,0,0,p.ply,nullptr);
      bool legal=false;for(int k=0;k<n;k++)if(mv[k]==r.mv)legal=true;if(!legal)illegal++;
      sumd+=r.d;sumn+=r.nodes;}
    printf("  threads=%d: do sau TB %.1f, nut TB %.2fM, nuoc khong hop le: %d\n",T,sumd/ps.size(),sumn/ps.size()/1e6,illegal);
    check(illegal==0,"moi nuoc tra ve deu hop le");}
  // stop() tu luong khac phai ngat ca luong phu
  setThreads(4);
  {const P&p=ps[2];int mv[200];int n=legalMoves(p.b.c_str(),p.red,mv);ttClear();clearHeur();
   std::thread t([&]{std::this_thread::sleep_for(std::chrono::milliseconds(300));stop();});
   auto t0=std::chrono::steady_clock::now();Result r=search(p.b.c_str(),p.red,mv,nullptr,n,40,20000,0,0,0,p.ply,nullptr);
   double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();t.join();
   printf("  stop() sau 300ms -> ket thuc sau %.0f ms, nuoc %d\n",ms,r.mv);
   check(ms<1200,"stop() ngat tim kiem da luong kip thoi");}
  // lap lai nhieu lan de bat loi tranh chap
  setThreads(3);bool allok=true;
  for(int rep=0;rep<30;rep++){const P&p=ps[rep%ps.size()];int mv[200];int n=legalMoves(p.b.c_str(),p.red,mv);
    Result r=search(p.b.c_str(),p.red,mv,nullptr,n,40,80,0,0,0,p.ply,nullptr);bool legal=false;for(int k=0;k<n;k++)if(mv[k]==r.mv)legal=true;if(!legal)allok=false;}
  check(allok,"30 lan tim kiem ngan lien tiep deu hop le");
  // 1 luong van khop JS (kiem tra nhanh): mac dinh setThreads(1) => tai lap ket qua
  setThreads(1);{const P&p=ps[3];int mv[200];int n=legalMoves(p.b.c_str(),p.red,mv);
    ttClear();clearHeur();setFlags(0,-1,-1,-1);Result a=search(p.b.c_str(),p.red,mv,nullptr,n,6,100000,0,0,0,p.ply,nullptr);
    ttClear();clearHeur();setFlags(0,-1,-1,-1);Result b=search(p.b.c_str(),p.red,mv,nullptr,n,6,100000,0,0,0,p.ply,nullptr);
    check(a.mv==b.mv&&a.nodes==b.nodes&&a.sc==b.sc,"1 luong: ket qua tai lap duoc");}
  // ponder song song: 4 worker tim 4 the co khac nhau cung luc (chia se TT)
  {setFlags(1,-1,-1,-1);ttClear();bool allok2=true;int W=4;std::vector<std::thread> th;std::vector<Result> rs(W);std::vector<std::vector<int>> mvs(W);
   for(int round=0;round<12;round++){resetStop();th.clear();
     for(int w=0;w<W;w++){const P&p=ps[(round+w)%ps.size()];int mv[200];int n=legalMoves(p.b.c_str(),p.red,mv);mvs[w].assign(mv,mv+n);}
     for(int w=0;w<W;w++){th.emplace_back([&,w]{const P&p=ps[(round+w)%ps.size()];rs[w]=searchW(w+1,p.b.c_str(),p.red,mvs[w].data(),(int)mvs[w].size(),40,100,p.ply+1);});}
     for(auto&x:th)x.join();
     for(int w=0;w<W;w++){bool legal=false;for(int mvv:mvs[w])if(mvv==rs[w].mv)legal=true;if(!legal)allok2=false;}}
   setFlags(0,-1,-1,-1);check(allok2,"ponder song song 4 worker: moi nuoc deu hop le");}
  printf(fails?"CO LOI %d\n":"TAT CA OK\n",fails);return fails?1:0;}

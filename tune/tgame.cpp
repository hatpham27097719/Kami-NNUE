// Worker chinh trong so: engine A (thuoc tinh pA) dau engine B (thuoc tinh pB), cung 1 ma nguon.
// dung: tgame <so_van> <ms_moi_nuoc> <seed> <pA.txt> <pB.txt>   -> in dong cuoi "RES thang hoa thua" (goc nhin A)
#define kami kamiA
#include "a/engine.h"
#undef kami
#define kami kamiB
#include "b/engine.h"
#undef kami
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <map>
#include <random>
using std::string; using std::vector;
static const char* START="rnbakabnr..........c.....c.p.p.p.p.p..................P.P.P.P.P.C.....C..........RNBAKABNR";
#define MAKE(NSN) \
struct E_##NSN { \
  static void init(const char*pf){NSN::init();NSN::setThreads(1);double p[64];int n=0;FILE*f=fopen(pf,"r");if(f){while(n<64&&fscanf(f,"%lf",&p[n])==1)n++;fclose(f);}NSN::setTune(p,n);} \
  static void newGame(){NSN::ttClear();NSN::clearHeur();} \
  static int legal(const char*b,bool r,int*o){return NSN::legalMoves(b,r,o);} \
  static void info(const char*b,bool r,int32_t*h1,int32_t*h2,int*c){NSN::posInfo(b,r,h1,h2,c);} \
  static int go(const char*b,bool r,int*mv,int n,int cap,int ply,int hn,const int32_t*H1,const int32_t*H2,const uint8_t*CH,const uint8_t*CP,double&sc){ \
    NSN::Rep rp{hn-1,H1,H2,CH,CP}; NSN::Result q=NSN::search(b,r,mv,nullptr,n,30,cap,0,0,0,ply,&rp); sc=q.sc; return q.mv;} };
MAKE(kamiA) MAKE(kamiB)
static void apply(string&b,int m){int f=m&127,t=m>>7;b[t]=b[f];b[f]='.';}
int main(int argc,char**argv){
  if(argc<6){fprintf(stderr,"dung: tgame so_van ms seed pA pB\n");return 2;}
  int games=atoi(argv[1]),cap=atoi(argv[2]),seed=atoi(argv[3]),rnd=6;
  E_kamiA::init(argv[4]);E_kamiB::init(argv[5]);
  std::mt19937 rng(seed);int W=0,D=0,L=0;string opB;bool opRed=true;
  for(int g=0;g<games;g++){
    if(g%2==0){opB=START;bool red=true;int mv[200];for(int k=0;k<rnd;k++){int n=E_kamiA::legal(opB.c_str(),red,mv);if(!n)break;apply(opB,mv[rng()%n]);red=!red;}opRed=red;}
    bool aRed=(g%2==0);string b=opB;bool red=opRed;int ply=rnd;E_kamiA::newGame();E_kamiB::newGame();
    vector<int32_t> H1,H2;vector<uint8_t> CH,CP;
    auto push=[&](bool cp_,bool r){int32_t a,c;int ck;E_kamiA::info(b.c_str(),r,&a,&c,&ck);H1.push_back(a);H2.push_back(c);CH.push_back(ck);CP.push_back(cp_);};
    push(false,red);std::map<string,int> seen;int res=0,stA=0,stB=0;
    for(int p=0;p<220;p++){
      int mv[200];int n=E_kamiA::legal(b.c_str(),red,mv);bool aMoves=(red==aRed);
      if(!n){res=aMoves?-1:1;break;}
      double sc=0;int m=aMoves?E_kamiA::go(b.c_str(),red,mv,n,cap,ply,(int)H1.size(),H1.data(),H2.data(),CH.data(),CP.data(),sc)
                              :E_kamiB::go(b.c_str(),red,mv,n,cap,ply,(int)H1.size(),H1.data(),H2.data(),CH.data(),CP.data(),sc);
      if(!m){res=aMoves?-1:1;break;}
      int&st=aMoves?stA:stB; st=(sc>=700)?st+1:0; if(st>=4){res=aMoves?1:-1;break;}   // xu thang: 4 nuoc lien tiep tu thay hon >= 7 tot
      bool cp=b[m>>7]!='.';apply(b,m);red=!red;ply++;push(cp,red);
      if(++seen[b+(red?"r":"b")]>=3){res=0;break;}
    }
    if(res==1)W++;else if(res==-1)L++;else D++;
  }
  printf("RES %d %d %d\n",W,D,L);return 0;}

// gen_data: sinh du lieu huan luyen NNUE.
//   gen_data selfplay <so_van> <ms_moi_nuoc> <do_sau_toi_da> <seed> <ra.knd> [so_nuoc_ngau_nhien_toi_da=8]
//   gen_data games    <van.txt> <ms_moi_vi_tri> <do_sau> <ra.knd>        (doc van theo dinh dang Book Tool, gan nhan bang tim kiem)
#include "../engine.h"
#include "knd.h"
#ifndef NO_GAMEFMT
#include "gamefmt.h"
#endif
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <string>
#include <vector>
#include <map>
#include <random>
#include <chrono>
using std::string; using std::vector;
static const char* START="rnbakabnr..........c.....c.p.p.p.p.p..................P.P.P.P.P.C.....C..........RNBAKABNR";
static void applyMv(string&b,int m){int f=m&127,t=m>>7;b[t]=b[f];b[f]='.';}
static int16_t clip16(double v,int lim){if(v>lim)v=lim;if(v<-lim)v=-lim;return (int16_t)std::lround(v);}
struct Hist{vector<int32_t> h1,h2;vector<uint8_t> ch,cp;
  void push(const string&b,bool red,bool cap){int32_t a,c;int ck;kami::posInfo(b.c_str(),red,&a,&c,&ck);h1.push_back(a);h2.push_back(c);ch.push_back((uint8_t)ck);cp.push_back(cap);}
  void clear(){h1.clear();h2.clear();ch.clear();cp.clear();}};
struct Pending{knd::Rec r;};
static bool isCap(const string&b,int m){return b[m>>7]!='.';}
// ghi cac vi tri cua mot van voi ket qua (goc nhin DO: +1 Do thang, -1 Den thang, 0 hoa)
static void flush(FILE*out,vector<knd::Rec>&v,int resRed,long&cnt){
  for(auto&r:v){int rr=(r.flags&1)?resRed:-resRed;r.result=(int8_t)rr;fwrite(&r,sizeof r,1,out);cnt++;}
  v.clear();}
static bool makeRec(knd::Rec&r,const string&b,bool red,int ply,int bestMv,double sc,bool onlyMove,bool wantQuiet){
  int32_t a,c;int chk;kami::posInfo(b.c_str(),red,&a,&c,&chk);
  memset(&r,0,sizeof r);knd::packBoard(b.c_str(),r.pk);
  bool cap=bestMv&&isCap(b,bestMv);
  r.flags=(red?1:0)|(chk?2:0)|(cap?4:0);r.ply=(uint8_t)(ply>255?255:ply);
  r.score=clip16(sc,3000);r.mv=(uint16_t)bestMv;
  double h=kami::evalPos(b.c_str(),red,ply,chk);   // goc nhin ben di, da gom -80 neu bi chieu
  if(chk)h+=0;  // giu nguyen nhu engine dung
  r.hce=clip16(h,3000);
  if(onlyMove)return false;
  if(wantQuiet&&(chk||cap))return false;
  if(std::fabs(sc)>=48000-1500)return false;      // diem chieu bi
  return true;}

static int selfplay(int argc,char**argv){
  if(argc<7){fprintf(stderr,"selfplay <so_van> <ms> <depth> <seed> <out> [rand]\n");return 2;}
  int games=atoi(argv[2]),cap=atoi(argv[3]),maxD=atoi(argv[4]),seed=atoi(argv[5]);const char*outp=argv[6];int randMax=argc>7?atoi(argv[7]):8;
  kami::init();kami::setThreads(1);kami::setHashMB(16);
  FILE*out=fopen(outp,"ab");if(!out){perror("out");return 1;}
  std::mt19937 rng(seed);long cnt=0;int W=0,D=0,L=0;auto t0=std::chrono::steady_clock::now();
  for(int g=0;g<games;g++){
    kami::ttClear();kami::clearHeur();
    string b=START;bool red=true;int ply=0;Hist H;H.push(b,red,false);
    int nr=2+(int)(rng()%(randMax>2?randMax-1:1));
    // mo dau ngau nhien: moi nuoc ngau nhien phai giu |hce| < 250
    for(int k=0;k<nr;k++){int mv[200];int n=kami::legalMoves(b.c_str(),red,mv);if(!n)break;int pick=-1;
      for(int tr=0;tr<12;tr++){int m=mv[rng()%n];string nb=b;applyMv(nb,m);double e=kami::evalPos(nb.c_str(),!red,ply+1,-1);if(std::fabs(e)<250){pick=m;break;}}
      if(pick<0)break;bool cp=isCap(b,pick);applyMv(b,pick);red=!red;ply++;H.push(b,red,cp);}
    vector<knd::Rec> pend;int resRed=0;int stR=0,stB=0;int noCap=0;std::map<string,int> seen;seen[b+(red?"r":"b")]=1;
    for(int p=0;p<260;p++){
      int mv[200],pn[200];int n=kami::legalMoves(b.c_str(),red,mv);
      if(!n){resRed=red?-1:1;break;}
      bool noisy=ply<40;for(int i=0;i<n;i++)pn[i]=noisy?(int)(rng()%21):0;
      kami::Rep rp{(int)H.h1.size()-1,H.h1.data(),H.h2.data(),H.ch.data(),H.cp.data()};
      kami::Result q=kami::search(b.c_str(),red,mv,pn,n,maxD,cap,0,0,0,ply,&rp);
      if(!q.mv){resRed=red?-1:1;break;}
      double sc=q.sc;for(int i=0;i<n;i++)if(mv[i]==q.mv){sc+=pn[i];break;}
      knd::Rec r;if(!q.only&&makeRec(r,b,red,ply,q.mv,sc,false,true))pend.push_back(r);
      int&st=red?stR:stB;st=(sc>=800)?st+1:0;if(st>=4){resRed=red?1:-1;break;}
      if(sc<=-800){}  // xu thua do ben kia xu thang
      bool cpm=isCap(b,q.mv);applyMv(b,q.mv);red=!red;ply++;H.push(b,red,cpm);
      noCap=cpm?0:noCap+1;if(noCap>=100){resRed=0;break;}
      if(++seen[b+(red?"r":"b")]>=3){resRed=0;break;}
    }
    if(resRed==1)W++;else if(resRed==-1)L++;else D++;
    flush(out,pend,resRed,cnt);fflush(out);
    if((g+1)%10==0){double s=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
      fprintf(stderr,"[seed %d] van %d/%d  Do %d hoa %d Den %d  vi tri %ld  %.0fs\n",seed,g+1,games,W,D,L,cnt,s);}
  }
  fclose(out);printf("xong: %d van, %ld vi tri\n",games,cnt);return 0;}

#ifndef NO_GAMEFMT
// ---- gan nhan cho van (Book Tool) bang tim kiem
static int fromGames(int argc,char**argv){
  if(argc<6){fprintf(stderr,"games <van.txt> <ms> <depth> <out.knd>\n");return 2;}
  const char*path=argv[2];int cap=atoi(argv[3]),maxD=atoi(argv[4]);const char*outp=argv[5];
  FILE*f=fopen(path,"rb");if(!f){perror(path);return 1;}string txt;char buf[65536];size_t n;while((n=fread(buf,1,sizeof buf,f))>0)txt.append(buf,n);fclose(f);
  kami::init();kami::setThreads(1);kami::setHashMB(16);
  FILE*out=fopen(outp,"ab");if(!out){perror("out");return 1;}
  auto games=gamefmt::splitGames(txt);long cnt=0;int used=0,bad=0,nores=0;
  for(size_t gi=0;gi<games.size();gi++){
    gamefmt::Game G=gamefmt::readGame(games[gi],true);
    if(G.error||G.moves.empty()){bad++;fprintf(stderr,"van %zu bo qua: %s\n",gi+1,G.errMsg.c_str());continue;}
    if(G.result==gamefmt::R_NONE){nores++;fprintf(stderr,"van %zu: khong ro ket qua, chi dung diem tim kiem (ket qua = hoa)\n",gi+1);}
    int resRed=G.result==gamefmt::R_RED?1:(G.result==gamefmt::R_BLACK?-1:0);
    kami::ttClear();kami::clearHeur();
    string b=START;bool red=G.firstRed;Hist H;H.push(b,red,false);vector<knd::Rec> pend;int ply=0;
    if(!G.firstRed){/* van Den di truoc: ban co khoi dau giong nhau, chi doi ben di */}
    for(size_t i=0;i<G.moves.size();i++){
      int m=G.moves[i];int mv[200];int nn=kami::legalMoves(b.c_str(),red,mv);
      kami::Rep rp{(int)H.h1.size()-1,H.h1.data(),H.h2.data(),H.ch.data(),H.cp.data()};
      kami::Result q=kami::search(b.c_str(),red,mv,nullptr,nn,maxD,cap,0,0,0,ply,&rp);
      knd::Rec r;if(nn>1&&q.mv&&makeRec(r,b,red,ply,q.mv,q.sc,false,true))pend.push_back(r);
      bool cpm=isCap(b,m);applyMv(b,m);red=!red;ply++;H.push(b,red,cpm);}
    flush(out,pend,resRed,cnt);used++;}
  fclose(out);printf("doc %zu van: dung %d, loi %d, khong ket qua %d, %ld vi tri\n",games.size(),used,bad,nores,cnt);return 0;}
#endif

// Neu dat bien moi truong KAMI_NET=<net.bin> [KAMI_MIX=100]: dung mang NNUE khi tao du lieu (vong huan luyen thu 2 tro di)
static void maybeNet(){const char*np=getenv("KAMI_NET");if(!np)return;FILE*f=fopen(np,"rb");if(!f){perror(np);exit(1);}vector<uint8_t> d;uint8_t b[65536];size_t n;while((n=fread(b,1,sizeof b,f))>0)d.insert(d.end(),b,b+n);fclose(f);
  if(!kami::nnueLoad(d.data(),(int)d.size())){fprintf(stderr,"mang sai\n");exit(1);}const char*m=getenv("KAMI_MIX");kami::nnueSet(1,m?atoi(m):100);char t[256];kami::nnueInfo(t,sizeof t);fprintf(stderr,"%s\n",t);}
int main(int argc,char**argv){
  if(argc<2){fprintf(stderr,"gen_data selfplay|games ...\n");return 2;}
  kami::init();maybeNet();
  if(!strcmp(argv[1],"selfplay"))return selfplay(argc,argv);
#ifndef NO_GAMEFMT
  if(!strcmp(argv[1],"games"))return fromGames(argc,argv);
#endif
  return 2;}

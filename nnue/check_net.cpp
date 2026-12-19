// check_net: kiem tra (1) suy luan so nguyen trong engine == suy luan float tu cung trong so luong tu hoa, tren vi tri .knd;
//            (2) tich luy tang dan khop tinh lai (bien dich voi -DKAMI_NN_VERIFY) khi tim kiem that.
// dung: check_net net.bin data.knd [so_vi_tri]
#include "../engine.h"
#include "knd.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
using namespace std;
static const int NIN=1260,QA=255,QB=64,SC=400;
int main(int argc,char**argv){
  if(argc<3){fprintf(stderr,"dung: check_net net.bin data.knd [n]\n");return 2;}
  FILE*f=fopen(argv[1],"rb");if(!f){perror("net");return 1;}vector<uint8_t> d;uint8_t b[65536];size_t n;while((n=fread(b,1,sizeof b,f))>0)d.insert(d.end(),b,b+n);fclose(f);
  int H,nb,mode;{int32_t h[7];memcpy(h,d.data()+4,28);H=h[0];nb=h[1];mode=h[3];}
  const uint8_t*p=d.data()+36;vector<float> W(NIN*H),fb(H),Wo(nb*2*H),bo(nb);
  auto r16=[&](){int16_t v;memcpy(&v,p,2);p+=2;return v;};
  for(auto&x:W)x=r16();for(auto&x:fb)x=r16();for(auto&x:Wo)x=r16();for(auto&x:bo){int32_t v;memcpy(&v,p,4);p+=4;x=(float)v;}
  kami::init();kami::setThreads(1);if(!kami::nnueLoad(d.data(),(int)d.size())){fprintf(stderr,"nap mang that bai\n");return 1;}kami::nnueSet(1,100);
  char info[256];kami::nnueInfo(info,sizeof info);printf("%s\n",info);
  FILE*g=fopen(argv[2],"rb");if(!g){perror("data");return 1;}knd::Rec r;int lim=argc>3?atoi(argv[3]):2000,cnt=0;double maxd=0,sumd=0;
  while(cnt<lim&&fread(&r,sizeof r,1,g)==1){
    char bd[91];knd::unpackBoard(r.pk,bd);bool red=r.flags&1;int stm=red?0:1;
    // float tham chieu (don vi nguyen: acc, w, ob da la so nguyen -> chia cho he so luong tu)
    double acc[2][256];int att=0;for(int q=0;q<2;q++)for(int i=0;i<H;i++)acc[q][i]=fb[i];
    uint8_t cd[90];knd::unpackCodes(r.pk,cd);
    for(int sq=0;sq<90;sq++){int pc=cd[sq];if(!pc)continue;int t=pc&7;if(t==1||t==2||t==6)att++;
      for(int q=0;q<2;q++){int s=pc>>3,rt=(s==q?0:7)+t-1;int qq=q?(9-sq/9)*9+sq%9:sq;const float*w=&W[(size_t)(rt*90+qq)*H];for(int i=0;i<H;i++)acc[q][i]+=w[i];}}
    int bk=(min(att,12)*nb)/13;if(bk>=nb)bk=nb-1;double raw=0;
    for(int i=0;i<H;i++){double c=min<double>(QA,max<double>(0,acc[stm][i]));raw+=Wo[bk*2*H+i]*c*c;}
    for(int i=0;i<H;i++){double c=min<double>(QA,max<double>(0,acc[stm^1][i]));raw+=Wo[bk*2*H+H+i]*c*c;}
    double y=(raw+bo[bk])*SC/((double)QB*QA*QA);   // goc nhin ben di
    double yr=y;                                    // goc nhin ben di (evalPos tra ve goc nhin ben di)
    double e=kami::evalPos(bd,red,r.ply,0);
    if(mode==1){kami::nnueSet(0,-1);double hce=kami::evalPos(bd,red,r.ply,0);kami::nnueSet(1,-1);yr=hce+yr;}
    double dd=fabs(e-yr);maxd=max(maxd,dd);sumd+=dd;cnt++;
    if(dd>1e-6&&cnt<6)printf("  lech: engine=%.6f ref=%.6f\n",e,yr);
  }
  fclose(g);printf("so sanh %d vi tri: lech toi da %.3g cp, trung binh %.3g cp\n",cnt,maxd,sumd/max(1,cnt));
  // tim kiem that voi kiem tra tich luy (chi co tac dung khi bien dich -DKAMI_NN_VERIFY)
  const char*S="rnbakabnr..........c.....c.p.p.p.p.p..................P.P.P.P.P.C.....C..........RNBAKABNR";int mv[200];int nm=kami::legalMoves(S,true,mv);
  kami::Result q=kami::search(S,true,mv,nullptr,nm,10,1500,0,0,0,0,nullptr);printf("search NNUE d=%d sc=%.1f nodes=%.0f mv=%d\n",q.d,q.sc,q.nodes,q.mv);
  return maxd<1e-3?0:3;}

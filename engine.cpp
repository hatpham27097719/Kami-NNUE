#include "engine.h"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <vector>
#include <thread>
#include <memory>
#include <mutex>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <cstdint>
#include "tables.inc"
// bang tia (ray) lien tuc: tranh chuoi tai phu thuoc NXT[] khi quet duong di (ket qua giong het)
static int8_t RSQ[90*4*10]; static int8_t RLN[360];
static uint8_t REL[90*90];   // REL[k*90+q]=1 neu doi o q co the lam doi tinh trang "tuong o k bi chieu"
static void buildRays(){for(int f=0;f<90;f++)for(int d=0;d<4;d++){int n=0,q=NXT[f*4+d];while(q>=0){RSQ[f*40+d*10+n]=(int8_t)q;n++;q=NXT[q*4+d];}RLN[f*4+d]=(int8_t)n;}
  for(int k=0;k<90;k++){for(int q=0;q<90;q++)if(q/9==k/9||q%9==k%9)REL[k*90+q]=1;if(k+9<90)REL[k*90+k+9]=1;if(k-9>=0)REL[k*90+k-9]=1;if(k%9>0)REL[k*90+k-1]=1;if(k%9<8)REL[k*90+k+1]=1;for(int i=0,c=RKC[k];i<c;i++){REL[k*90+RKN[k*16+i*2]]=1;REL[k*90+RKN[k*16+i*2+1]]=1;}}}

// ---- tham so chinh duoc (chi bat khi bien dich voi -DKAMI_TUNE; ban that khong dung, hieu nang va ket qua khong doi)
#if defined(__has_include)
#if __has_include("tuned_params.h") && !defined(KAMI_TUNE)
#define KAMI_TUNE      // co tuned_params.h canh engine.cpp => tu bat trong so da chinh
#define KAMI_BAKED
#endif
#endif
#ifdef KAMI_TUNE
#define KT_N 21
static double TP[KT_N];
static double EVEx[16],EVDx[16];
static void tuneRebuild(){const int idx[8]={-1,0,1,5,4,-1,2,3};for(int c=0;c<16;c++){int t=c&7;EVEx[c]=EVEv[c];EVDx[c]=EVDv[c];if(t>=1&&t<=7&&idx[t]>=0){EVEx[c]=EVEv[c]*TP[idx[t]];EVDx[c]=EVDv[c]*TP[6];}}}
#ifdef KAMI_BAKED
#include "tuned_params.h"   // #define KAMI_BAKE_VALUES {21 so}
static struct TuneInit{TuneInit(){const double b[KT_N]=KAMI_BAKE_VALUES;for(int i=0;i<KT_N;i++)TP[i]=b[i];tuneRebuild();}} tuneInit_;
#else
static struct TuneInit{TuneInit(){for(int i=0;i<KT_N;i++)TP[i]=1.0;tuneRebuild();}} tuneInit_;
#endif
#define TPV(i) (TP[i])
#else
#define EVEx EVEv
#define EVDx EVDv
#define TPV(i) 1.0
#endif

namespace kami {
namespace {
const int MV=49000, INF=50000, MS=160, MAXP=100, MAXSPLY=64;
const int16_t* const BIT_[2]={BIT0,BIT1}; const uint8_t* const BIC_[2]={BIC0,BIC1};
const int16_t* const ADT_[2]={ADT0,ADT1}; const uint8_t* const ADC_[2]={ADC0,ADC1};
const int16_t* const KGT_[2]={KGT0,KGT1}; const uint8_t* const KGC_[2]={KGC0,KGC1};
const int16_t* const PWT_[2]={PWT0,PWT1}; const uint8_t* const PWC_[2]={PWC0,PWC1};


inline int32_t i32(double v){ return (int32_t)v; }   // = JS ToInt32 cho gia tri trong khoang
inline uint32_t U(int32_t x){return (uint32_t)x;}
const int ECS=1<<17,ECM=ECS-1;
const double LZM=200;
const int FUTM[4]={0,80,150,220},LMPT[4]={0,10,16,24};
const int QMAXD=12,QRECD=5,QCHKD=6; const double QDELTA=120;
#define SELSORT(o,n,i) {int bi=i,bs=SCS[o+i];for(int j=i+1;j<n;j++)if(SCS[o+j]>bs){bs=SCS[o+j];bi=j;} \
  if(bi!=i){int tm=MVS[o+bi],ts=SCS[o+bi];MVS[o+bi]=MVS[o+i];SCS[o+bi]=SCS[o+i];MVS[o+i]=tm;SCS[o+i]=ts;}}

// ---- trang thai dung chung giua cac luong
std::atomic<bool> g_stop(false);    // dung tu ben ngoai (Java stop())
std::atomic<bool> g_hstop(false);   // luong chinh xong => ra lenh dung cac luong phu
// ---- (v22) noi them thoi gian khi diem tut dot ngot: luong chinh dat g_capBonus (ms) toi da 1 lan moi nuoc di.
//      Chi search() dung (khong ponder/moveSafe); ve 0 truoc va sau moi search(). Moi luong cong vao tran CAP cua minh.
std::atomic<int64_t> g_capBonus(0);
#ifndef KAMI_EXT_DROP
#define KAMI_EXT_DROP 30.0    // diem tut giua 2 do sau lien tiep (centipawn) de kich hoat
#endif
#ifndef KAMI_EXT_FRAC_PCT
#define KAMI_EXT_FRAC_PCT 50  // muc noi them = 50% cua CAP (toi da CAP x 1.5)
#endif
int ND=0; int XON=1,OPEN_ON=1,XS=1; int PRED=1; int8_t CODE[128];
int age=0;
int g_threads=1;
void (*g_trace)(int,double,double,double)=nullptr;
inline int64_t nowMs(){return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();}

// ---- transposition table dung chung, khong khoa (lock-less):
// moi muc 4 so nguyen: [0]=h1^mv^dat (kiem tra toan ven), [1]=h2, [2]=nuoc, [3]=du lieu.
// Muc bi ghi do dang (luong khac ghi) se khong qua duoc kiem tra => coi nhu khong co.
#ifndef KAMI_TT_BITS
#define KAMI_TT_BITS 21   // 2^21 muc x 16 byte = 32MB (ban JS goc: 20 bit = 16MB)
#endif
// TT cap phat luc chay, can theo cache line 64 byte (moi cap muc 32 byte nam tron trong 1 dong cache); kich thuoc doi duoc bang setHashMB().
int TTM=(1<<KAMI_TT_BITS)-1;
std::atomic<int32_t>* TT=nullptr;
std::atomic<int> g_active(0);        // so tim kiem dang chay (khong doi kich thuoc TT khi >0)
bool ttAllocEntries(size_t E){
  size_t bytes=E*16;void*p=nullptr;
  if(posix_memalign(&p,64,bytes)!=0||!p)return false;
  memset(p,0,bytes);
  std::atomic<int32_t>*old=TT;TT=(std::atomic<int32_t>*)p;TTM=(int)(E-1);
  if(old)free(old);
  return true;}
bool ttAllocMB(int mb){size_t E=1;size_t want=(size_t)(mb<1?1:mb)*65536;while(E*2<=want)E*=2;return ttAllocEntries(E);}
inline int32_t TL(int i){return TT[i].load(std::memory_order_relaxed);}
inline void TS(int i,int32_t v){TT[i].store(v,std::memory_order_relaxed);}
bool ttProbe(int32_t h1,int32_t h2,int32_t&mv,int32_t&dat){
  int i=(h1&TTM&~1)<<2;
  for(int w=0;w<2;w++,i+=4){int32_t d=TL(i+3);if(d==0)continue;int32_t m=TL(i+2);if((TL(i)^m^d)==h1&&TL(i+1)==h2){mv=m;dat=d;return true;}}
  return false;}
void ttStore(int32_t h1,int32_t h2,int d,int flag,double v,int mv){
  int i=(h1&TTM&~1)<<2,j=i+4,k=-1;bool same=false;
  int32_t di=TL(i+3),mi=TL(i+2),dj=TL(j+3),mj=TL(j+2);
  if(di!=0&&(TL(i)^mi^di)==h1&&TL(i+1)==h2){k=i;same=true;}
  else if(dj!=0&&(TL(j)^mj^dj)==h1&&TL(j+1)==h2){k=j;same=true;}
  else{int si=di==0?-9999:(int)((U(di)>>17)&127)-((((age-(int)(U(di)>>27))&31))<<2),sj=dj==0?-9999:(int)((U(dj)>>17)&127)-((((age-(int)(U(dj)>>27))&31))<<2);k=si<=sj?i:j;}
  int32_t mo=TL(k+3),oldmv=TL(k+2);
  if(same&&(int)((U(mo)>>17)&127)>d&&flag!=0&&((age-(int)(U(mo)>>27))&31)==0){if(mv&&!oldmv){TS(k+2,mv);TS(k,h1^mv^mo);}return;}
  uint32_t dd=d<0?0:d>127?127:d;
  int32_t dat=(int32_t)((uint32_t)(i32(v)+50000)|(dd<<17)|((uint32_t)((flag+1)&7)<<24)|((uint32_t)age<<27));
  int32_t mvw=(mv||!same)?mv:oldmv;
  TS(k+2,mvw);TS(k+3,dat);TS(k+1,h2);TS(k,h1^mvw^dat);}
void ttWipe(){if(TT)memset((void*)TT,0,(size_t)(TTM+1)*16);}

// Ky nang bo qua do sau cho luong phu (Lazy SMP kieu Stockfish)
const int SKS[20]={1,1,2,2,2,2,3,3,3,3,3,3,4,4,4,4,4,4,4,4},SKP[20]={0,1,0,1,2,3,0,1,2,3,4,5,0,1,2,3,4,5,6,7};

// ---- moi luong tim kiem co mot Worker rieng (ban co, lich su, heuristic, cache danh gia)
#include "nnue.h"
#if defined(__has_include)
#if __has_include("nnue_net.inc")
#include "nnue_net.inc"   // static const unsigned char NNUE_DATA[]; NNUE_DEFAULT_ON
#define KAMI_HAVE_NNUE_DATA
#endif
#endif
struct Worker {
  int8_t B[90], PL[32], PI[90], PN[2], PCN[16], kingSq[2], PCOL[18];
  int32_t H1=0,H2=0; double mat=0,matD=0,mat2=0; int att=0, STM=0;
  int8_t uCap[MAXP]; int32_t uH1[MAXP],uH2[MAXP]; double uMat[MAXP],uMat2[MAXP],uMatD[MAXP]; int8_t uAtt[MAXP];
  int32_t MVS[MAXP*MS], SCS[MAXP*MS], HT[16*90], KL[MAXP*2], QL[MAXP*64];
  int KL0=0,KL1=0;
  double OPA=0,OPB=0;
  // ---- NNUE: tich luy tang dan, tinh luoi (chi tinh khi can danh gia). nnN = so delta dang ap dung tu goc.
  static const int NNP=MAXP+12;
  int nnN=0; bool nnOn=false; bool nnV[NNP]; struct NDl{int8_t f,t,pc,cp;} nnD[NNP];
  int16_t nnA[NNP*2*nn::HMAX];
  inline void nnPush(int f,int t,int pc,int cp){nnD[nnN].f=(int8_t)f;nnD[nnN].t=(int8_t)t;nnD[nnN].pc=(int8_t)pc;nnD[nnN].cp=(int8_t)cp;nnN++;nnV[nnN]=false;}
  void nnFull(){const nn::Net&N=nn::G;int H=N.H;int16_t*a=nnA;for(int p=0;p<2;p++){int16_t*q=a+p*H;memcpy(q,N.fb.data(),H*2);
      for(int sq=0;sq<90;sq++){int pc=B[sq];if(!pc)continue;const int16_t*w=&N.fw[(size_t)nn::fidx(p,pc,sq)*H];for(int i=0;i<H;i++)q[i]+=w[i];}}nnV[0]=true;nnN=0;}
  void nnMat(){const nn::Net&N=nn::G;int H=N.H,k=nnN;while(!nnV[k])k--;
    for(;k<nnN;k++){const int16_t*src=nnA+(size_t)k*2*H;int16_t*dst=nnA+(size_t)(k+1)*2*H;memcpy(dst,src,(size_t)2*H*2);const NDl&d=nnD[k];if(d.pc){
        for(int p=0;p<2;p++){int16_t*q=dst+p*H;const int16_t*wa=&N.fw[(size_t)nn::fidx(p,d.pc,d.f)*H];const int16_t*wb=&N.fw[(size_t)nn::fidx(p,d.pc,d.t)*H];
          for(int i=0;i<H;i++)q[i]+=wb[i]-wa[i];
          if(d.cp){const int16_t*wc=&N.fw[(size_t)nn::fidx(p,d.cp,d.t)*H];for(int i=0;i<H;i++)q[i]-=wc[i];}}}
      nnV[k+1]=true;}}
  // diem NNUE (cp) theo goc nhin ben Do
  double nnRed(){nnMat();const nn::Net&N=nn::G;int H=N.H;const int16_t*A=nnA+(size_t)nnN*2*H;const int16_t*us=A+STM*H,*th=A+(STM^1)*H;
#ifdef KAMI_NN_VERIFY   // kiem thu: tich luy tang dan phai bang tinh lai tu dau
    {int16_t t[2*nn::HMAX];for(int p=0;p<2;p++){int16_t*q=t+p*H;memcpy(q,N.fb.data(),H*2);for(int sq=0;sq<90;sq++){int pc=B[sq];if(!pc)continue;const int16_t*w=&N.fw[(size_t)nn::fidx(p,pc,sq)*H];for(int i=0;i<H;i++)q[i]+=w[i];}}
     if(memcmp(t,A,(size_t)2*H*2)){fprintf(stderr,"NN: tich luy lech so voi tinh lai (nnN=%d)\n",nnN);abort();}}
#endif
    const int16_t*w=&N.ow[(size_t)nn::bucket(att,N.nb)*2*H];int64_t raw=0;
    // moi so hang <= 127*255^2 ~ 8.3e6: cong int32 theo khoi 64 (<= 5.3e8 < 2^31) roi doi sang int64 => bat buoc voi H=256: 2H*127*255^2 co the vuot 2^31 neu cong thang int32
    for(int side=0;side<2;side++){const int16_t*a=side?th:us;const int16_t*ww=w+side*H;
      for(int i0=0;i0<H;i0+=64){int n=H-i0<64?H-i0:64;int32_t s=0;for(int i=0;i<n;i++){int c=a[i0+i];c=c<0?0:c>nn::QA?nn::QA:c;s+=ww[i0+i]*(c*c);}raw+=s;}}
    double y=((double)raw+(double)N.ob[nn::bucket(att,N.nb)])*(double)nn::SC/((double)nn::QB*nn::QA*nn::QA);return STM==0?y:-y;}
void mk(int m,int ply){
  int f=m&127,t=m>>7,pc=B[f],cp=B[t],s=pc>>3,pk=pc*90; double sg=s?-1:1;
  if(nnOn)nnPush(f,t,pc,cp);
  uCap[ply]=cp;uH1[ply]=H1;uH2[ply]=H2;uMat[ply]=mat;uMatD[ply]=matD;uAtt[ply]=att;uMat2[ply]=mat2;
  H1^=Z1[pk+f]^Z1[pk+t]^ZS1;H2^=Z2[pk+f]^Z2[pk+t]^ZS2;
  mat+=sg*(PSTv[pk+t]-PSTv[pk+f]);mat2+=sg*(DPT[pk+t]-DPT[pk+f]);
  if(cp!=0){int o=s^1,ck=cp*90,ct=cp&7;H1^=Z1[ck+t];H2^=Z2[ck+t];mat+=sg*(EVEx[cp]+PSTv[ck+t]);mat2+=sg*DPT[ck+t];matD+=sg*EVDx[cp];if(ct==1||ct==2||ct==6)att--;
    int n=PN[o]-1,j=PI[t],last=PL[o*16+n];PL[o*16+j]=last;PI[last]=j;PN[o]=n;PCN[cp]--;if(ct==7)PCOL[o*9+t%9]--;}
  B[t]=pc;B[f]=0;int i=PI[f];PL[s*16+i]=t;PI[t]=i;
  if((pc&7)==7){int fc=f%9,tc=t%9;if(fc!=tc){PCOL[s*9+fc]--;PCOL[s*9+tc]++;}}
  if((pc&7)==5)kingSq[s]=t;
  STM^=1;
  __builtin_prefetch((const void*)&TT[(H1&TTM&~1)<<2]);}
void um(int m,int ply){
  int f=m&127,t=m>>7,pc=B[t],cp=uCap[ply],s=pc>>3;
  if(nnOn)nnN--;
  B[f]=pc;B[t]=cp;
  int i=PI[t];PL[s*16+i]=f;PI[f]=i;
  if((pc&7)==7){int fc=f%9,tc=t%9;if(fc!=tc){PCOL[s*9+tc]--;PCOL[s*9+fc]++;}}
  if(cp!=0){int o=s^1,n=PN[o];PL[o*16+n]=t;PI[t]=n;PN[o]=n+1;PCN[cp]++;if((cp&7)==7)PCOL[o*9+t%9]++;}
  if((pc&7)==5)kingSq[s]=f;
  H1=uH1[ply];H2=uH2[ply];mat=uMat[ply];mat2=uMat2[ply];matD=uMatD[ply];att=uAtt[ply];STM^=1;}
bool inChk(int s){
  int k=kingSq[s];if(k<0)return true;
  int eb=(s^1)<<3,eR=eb+1,eN=eb+2,eC=eb+6,eP=eb+7,eK=eb+5;
  for(int d=0;d<4;d++){const int8_t*rp=RSQ+k*40+d*10;int len=RLN[k*4+d],i=0;
    for(;i<len;i++){int p=B[rp[i]];if(p!=0){if(p==eR||(d>=2&&p==eK))return true;i++;break;}}
    for(;i<len;i++){int p=B[rp[i]];if(p!=0){if(p==eC)return true;break;}}}
  int b=k*16;for(int i=0,c=RKC[k];i<c;i++){if(B[RKN[b+i*2]]==eN&&B[RKN[b+i*2+1]]==0)return true;}
  int pv=s?k+9:k-9;if(pv>=0&&pv<90&&B[pv]==eP)return true;
  int cc=k%9;if(cc>0&&B[k-1]==eP)return true;if(cc<8&&B[k+1]==eP)return true;
  return false;}
// Sau mk(): "ben vua di co bi chieu" (khong an toan) / "co chieu doi phuong". Chi goi inChk day du khi nuoc di co the doi tinh trang chieu
// (nut ben trong cay: truoc nuoc di tuong ben nao cung khong bi chieu neu wasChk=false) => ket qua giong het goi thang inChk.
inline bool ownChk(int s,int f,int t,int pc,bool wasChk){int k=kingSq[s];if(wasChk||k<0||(pc&7)==5||REL[k*90+f]||REL[k*90+t])return inChk(s);return false;}
inline bool givesChk(int s,int f,int t){int k=kingSq[s^1];if(k<0||REL[k*90+f]||REL[k*90+t])return inChk(s^1);return false;}
inline void aq(int o,int n,int f,int q,int pk){int m=f|(q<<7);MVS[o+n]=m;SCS[o+n]=i32((double)HT[pk+q]+PSTv[pk+q]-PSTv[pk+f]+(double)(m==KL0?90000:(m==KL1?89000:0)));}
inline void ac(int o,int n,int f,int q,int pc,int cp){MVS[o+n]=f|(q<<7);SCS[o+n]=100000+VALN[cp&7]*10-VALN[pc&7];}
int gen(int ply,bool co){
  int o=ply*MS,s=STM,base=s*16,cnt=PN[s],n=0;KL0=KL[ply*2];KL1=KL[ply*2+1];
  for(int i=0;i<cnt;i++){int f=PL[base+i],pc=B[f],ty=pc&7,pk=pc*90;
    if(ty==1){for(int d=0;d<4;d++){const int8_t*rp=RSQ+f*40+d*10;int len=RLN[f*4+d];for(int i2=0;i2<len;i2++){int q=rp[i2],p=B[q];if(p==0){if(!co){aq(o,n,f,q,pk);n++;}}else{if((p>>3)!=s){ac(o,n,f,q,pc,p);n++;}break;}}}}
    else if(ty==6){for(int d=0;d<4;d++){const int8_t*rp=RSQ+f*40+d*10;int len=RLN[f*4+d],i2=0;
      for(;i2<len;i2++){int q=rp[i2],p=B[q];if(p!=0){i2++;break;}if(!co){aq(o,n,f,q,pk);n++;}}
      for(;i2<len;i2++){int q=rp[i2],p=B[q];if(p!=0){if((p>>3)!=s){ac(o,n,f,q,pc,p);n++;}break;}}}}
    else if(ty==2){int b=f*16;for(int j=0,c=KNC[f];j<c;j++){if(B[KNT[b+j*2+1]]!=0)continue;int q=KNT[b+j*2],p=B[q];if(p==0){if(!co){aq(o,n,f,q,pk);n++;}}else if((p>>3)!=s){ac(o,n,f,q,pc,p);n++;}}}
    else if(ty==7){int b=f*3;for(int j=0,c=PWC_[s][f];j<c;j++){int q=PWT_[s][b+j],p=B[q];if(p==0){if(!co){aq(o,n,f,q,pk);n++;}}else if((p>>3)!=s){ac(o,n,f,q,pc,p);n++;}}}
    else if(ty==3){int b=f*8;const int16_t*T=BIT_[s];for(int j=0,c=BIC_[s][f];j<c;j++){if(B[T[b+j*2+1]]!=0)continue;int q=T[b+j*2],p=B[q];if(p==0){if(!co){aq(o,n,f,q,pk);n++;}}else if((p>>3)!=s){ac(o,n,f,q,pc,p);n++;}}}
    else{const int16_t*T=ty==4?ADT_[s]:KGT_[s];int b=f*4,c=ty==4?ADC_[s][f]:KGC_[s][f];for(int j=0;j<c;j++){int q=T[b+j],p=B[q];if(p==0){if(!co){aq(o,n,f,q,pk);n++;}}else if((p>>3)!=s){ac(o,n,f,q,pc,p);n++;}}}}
  return n;}
int mobR(int f,int s){int n=0;for(int d=0;d<4;d++){const int8_t*rp=RSQ+f*40+d*10;int len=RLN[f*4+d];for(int i=0;i<len;i++){int p=B[rp[i]];if(p==0)n++;else{if((p>>3)!=s)n++;break;}}}return n;}
int mobN(int f,int s){int n=0;int b=f*16;for(int i=0,c=KNC[f];i<c;i++){if(B[KNT[b+i*2+1]]!=0)continue;int p=B[KNT[b+i*2]];if(p!=0&&(p>>3)==s)continue;n++;}return n;}
int mobC(int f,int s){int n=0;for(int d=0;d<4;d++){const int8_t*rp=RSQ+f*40+d*10;int len=RLN[f*4+d],i=0;for(;i<len;i++){if(B[rp[i]]!=0){i++;break;}n++;}for(;i<len;i++){int p=B[rp[i]];if(p!=0){if((p>>3)!=s)n++;break;}}}return n;}
double openTerms(){
  int rN=(B[82]==2?1:0)+(B[88]==2?1:0),bN=(B[1]==10?1:0)+(B[7]==10?1:0),rR=(B[81]==1?1:0)+(B[89]==1?1:0),bR=(B[0]==9?1:0)+(B[8]==9?1:0),rC=(B[64]==6?1:0)+(B[70]==6?1:0),bC=(B[19]==14?1:0)+(B[25]==14?1:0);
  double v=0;
  if(OPA>0){double rP=(2-rC)*(12+rN*7+rR*3),bP=(2-bC)*(12+bN*7+bR*3);double rDev=(2-rN)*18+(2-rR)*10-rP,bDev=(2-bN)*18+(2-bR)*10-bP;v+=(rDev-bDev)*OPA;}
  if(OPB>0){v+=(double)(-(rN*16+rR*8)-(-bN*16-bR*8))*OPB;}
  return v;}
double evalRed(){
  if(nnOn){double n=nnRed();if(nn::G.mode){return evalRedH()+n*nn::G_MIX/100.0;}if(nn::G_MIX>=100)return n;double h=evalRedH();return h+(n-h)*nn::G_MIX/100.0;}
  return evalRedH();}
double evalRedH(){
  double tt=att>=12?1:att/12.0,sc=mat+matD*tt,mob=0,x=0;
  bool LATE=OPA==0&&OPB==0;
  double cOpen=OPA>0?(0.20+0.80*(1-OPA)):1;
  double mR=0,mN=0,mC=0; int nA0=0,nA1=0,ro=0,rsv=0,n0=0,n1=0,r0=0,r1=0,c1=0,c2=0,pr=0,p18=0,p19=0;
  for(int s=0;s<2;s++){int sg=s?-1:1,base=s*16,cnt=PN[s];
    for(int i=0;i<cnt;i++){int f=PL[base+i],t=B[f]&7;
      if(t==1){int mr=mobR(f,s);mob+=sg*mr*TPV(7);mR+=sg*mr;
        if(XON){int col=f%9;bool any=(PCOL[col]+PCOL[9+col])>0,own=PCOL[s*9+col]>0;x+=sg*(!any?(((s==0?f/9==9:f/9==0))?10:14):(!own?6:0))*TPV(11);if(!any)ro+=sg;else if(!own)rsv+=sg;
          int rr=f/9;if(s==0?rr<=3:rr>=6){int cc=col;if(cc>=2&&cc<=6){if(s==0)nA0++;else nA1++;}}}}
      else if(t==2){int m=mobN(f,s);mob+=sg*m*TPV(8);mN+=sg*m;
        if(XON){if(m<=1){x-=sg*(m==0?22:12)*TPV(12);if(m==0)n0-=sg;else n1-=sg;}int rr=f/9,cc=f%9;if(s==0?rr<=3:rr>=6){if(cc>=2&&cc<=6){if(s==0)nA0++;else nA1++;}}}}
      else if(t==6){double mc=mobC(f,s)*cOpen;mob+=sg*mc*TPV(9);mC+=sg*mc;
        if(XON){int rr=f/9,cc=f%9;if(s==0?rr<=3:rr>=6){if(cc>=2&&cc<=6){if(s==0)nA0++;else nA1++;}}}}
      else if(t==7){int rr=f/9,cc=f%9;if(s==0?rr<=4:rr>=5){p18+=sg;if(cc>=3&&cc<=5)p19+=sg;}}}}
  sc+=TPV(16)*((PCN[4]*25+PCN[3]*12)-(PCN[12]*25+PCN[11]*12));
  if(XON){
    for(int k=0;k<2;k++){int ks=kingSq[k];if(ks<0)continue;int sg=k?1:-1,eb=(k^1)<<3,rk=eb+1,cn=eb+6,dd=k?2:3;const int8_t*rp=RSQ+ks*40+dd*10;int rl=RLN[ks*4+dd],bl=0;
      for(int ri=0;ri<rl;ri++){int p=B[rp[ri]];if(p!=0){if(p==rk){if(bl==0){x+=sg*45*TPV(13);r0+=sg;}else if(bl==1){x+=sg*18*TPV(13);r1+=sg;}break;}else if(p==cn){if(bl==1){x+=sg*26*TPV(13);c1+=sg;}else if(bl==2){x+=sg*10*TPV(13);c2+=sg;}break;}bl++;if(bl>2)break;}}}
    int wkB=(2-PCN[12])*10+(2-PCN[11])*4,wkR=(2-PCN[4])*10+(2-PCN[3])*4;
    x+=TPV(14)*((nA0>=2?std::min(nA0,4)*wkB*0.6:nA0*wkB*0.25)-(nA1>=2?std::min(nA1,4)*wkR*0.6:nA1*wkR*0.25));
    if(PCN[4]==2&&PCN[3]==2){x+=15*TPV(15);pr+=1;}if(PCN[12]==2&&PCN[11]==2){x-=15*TPV(15);pr-=1;}
    sc+=x*XS*TPV(10);}
  if(LATE){sc+=mat2*TPV(19)+(STM==0?0.81:-0.81)+0.11*(PCN[1]-PCN[9])+0.22*(PCN[2]-PCN[10])+0.43*(PCN[6]-PCN[14])+2.29*(PCN[7]-PCN[15])+(-1.24)*(PCN[4]-PCN[12])+(-1.78)*(PCN[3]-PCN[11])+2.88*mR+3.44*mN+1.81*mC+0.18*ro+(-0.19)*rsv+(-0.02)*n0+0.2*n1+0*r0+(-0.03)*r1+0*c1+0.21*c2+(-0.91)*pr+0.69*p18+0.14*p19;}
  if(OPEN_ON&&(OPA>0||OPB>0))sc+=openTerms();
  sc+=TPV(17)*(-120*(PCN[1]-PCN[9])+-80*(PCN[2]-PCN[10])+-40*(PCN[6]-PCN[14])+-30*(PCN[3]-PCN[11])+-40*(PCN[4]-PCN[12])+-30*(PCN[7]-PCN[15]))+10*p18*TPV(18)+5*(STM==0?1:-1)*TPV(20);
  double fin=sc+mob*(0.22+0.28*(1-OPA));
  if(OPA==0&&OPB==0){int ra=PCN[1]+PCN[2]+PCN[6],ba=PCN[9]+PCN[10]+PCN[14];if(fin>0&&ra==0)fin*=0.3;else if(fin<0&&ba==0)fin*=0.3;}
  return fin;}
int32_t EC1[ECS],EC2[ECS]; double ECV[ECS];
void ecClear(){memset(EC1,0,sizeof EC1);memset(EC2,0,sizeof EC2);}
double evC(){int i=H1&ECM;if(EC1[i]==H1&&EC2[i]==H2&&H2!=0)return ECV[i];double v=evalRed();EC1[i]=H1;EC2[i]=H2;ECV[i]=v;return v;}
double evS(bool chk){double e=XON?evC():evalRed();if(STM==0){if(chk)e-=80;return e;}if(chk)e+=80;return -e;}
double fastS(){double tt=att>=12?1:att/12.0,e=mat+matD*tt;return STM==0?e:-e;}
double evL(double al,double be){if(OPA==0&&OPB==0){double tt=att>=12?1:att/12.0,e=mat+matD*tt,s0=STM==0?e:-e;if(s0-LZM>=be||s0+LZM<=al)return s0;}return evS(false);}
int64_t NC=0,T0=0,CAP=5000; bool ABORT=false; int capf=0,RN0=0; bool REPON=false;
int32_t RCL[1200];
// rep arrays (copy of caller's)
int32_t _RH[1100],_RH2[1100]; uint8_t _RCH[1100],_RCP[1100]; int _REPN=0; bool _REPON=false;
int g_ply=0;
bool repChk(int ix,int32_t h1,int32_t h2,bool chk,double&out){
  if(RCL[ix]==ix)return false;
  int kmin=RCL[ix];if(ix-64>kmin)kmin=ix-64;if(kmin<0)kmin=0;
  for(int k=ix-2;k>=kmin;k-=2){
    if(_RH[k]==h1&&_RH2[k]==h2){bool xIn=true,yIn=true;
      for(int x=k+1;x<=ix;x++){int ck=(x==ix)?(chk?1:0):_RCH[x];if(((ix-x)&1)==0){if(!ck)xIn=false;}else{if(!ck)yIn=false;}}
      if(xIn&&!yIn){out=MV-(ix-RN0)-1;return true;}if(yIn&&!xIn){out=-(double)(MV-(ix-RN0));return true;}out=0;return true;}}
  return false;}
bool isHelper=false;
inline bool tick(){ if((++NC&1023)==0&&(nowMs()-T0>CAP+g_capBonus.load(std::memory_order_relaxed)||g_stop.load(std::memory_order_relaxed)||(isHelper&&g_hstop.load(std::memory_order_relaxed)))){ABORT=true;return true;}return false;}
double qs(double al,double be,int ply,int qd,bool chk,int lt){
  if(ABORT)return 0; if(tick())return 0;
  if(ply>=MAXP-2)return evS(chk);
  int s=STM,o=ply*MS,n;double a=al,best=-INF,st=0;
  if(chk){
    if(qd>=QCHKD)return evS(true);
    n=gen(ply,false);best=-INF;bool any=false;
    for(int i=0;i<n;i++){SELSORT(o,n,i)
      int m=MVS[o+i],f=m&127,t=m>>7,cp=B[t],pc=B[f];mk(m,ply);
      if(ownChk(s,f,t,pc,true)){um(m,ply);continue;}
      any=true;bool gc=givesChk(s,f,t);
      double v=-qs(-be,-a,ply+1,qd+1,gc,cp?t:-1);
      um(m,ply);if(ABORT)return 0;
      if(v>best){best=v;if(v>a){a=v;if(a>=be)return v;}}}
    if(!any)return-(MV-ply);
    return best;}
  st=evL(al,be);
  if(st>=be)return st;
  if(qd>=QMAXD)return st;
  if(st>a)a=st;best=st;
  n=gen(ply,true);
  for(int i=0;i<n;i++){SELSORT(o,n,i)
    int m=MVS[o+i],f=m&127,t=m>>7,cp=B[t],vv=VALN[cp&7];
    if(st+vv+QDELTA<=a)continue;
    if(qd>=QRECD&&t!=lt&&vv<VALN[B[f]&7])continue;
    int pc0=B[f];mk(m,ply);
    if(ownChk(s,f,t,pc0,false)){um(m,ply);continue;}
    bool gc=givesChk(s,f,t);
    double v=-qs(-be,-a,ply+1,qd+1,gc,t);
    um(m,ply);if(ABORT)return 0;
    if(v>best){best=v;if(v>a){a=v;if(a>=be)return v;}}}
  return best;}
inline int attM(int s){int b=s*8;return PCN[b+1]+PCN[b+2]+PCN[b+6];}
double ns(int d,double al,double be,int ply,bool nok,bool chk,int ext){
  if(ABORT)return 0; if(tick())return 0;
  int32_t h1=H1,h2=H2;int s=STM;bool pv=(be-al)>1;int cf=capf;
  if(_REPON&&ply>0){int ix=RN0+ply;_RH[ix]=h1;_RH2[ix]=h2;_RCP[ix]=cf;_RCH[ix]=chk?1:0;RCL[ix]=cf?ix:RCL[ix-1];double rs;if(repChk(ix,h1,h2,chk,rs))return rs;}
  int32_t ttm=0,tdat=0;
  if(ttProbe(h1,h2,ttm,tdat)){uint32_t mm=U(tdat);if((int)((mm>>17)&127)>=d){int f=(int)((mm>>24)&7)-1;double v=(int)(mm&131071)-50000;if(f==0)return v;if(f==1&&v>=be)return v;if(f==2&&v<=al)return v;}}
  if(al<-(MV-ply))al=-(MV-ply);if(be>MV-ply-1)be=MV-ply-1;if(al>=be)return al;
  if(ply>=MAXSPLY)return evS(chk);
  if(chk&&ext<4){d++;ext++;}
  if(d<=0)return qs(al,be,ply,0,chk,-1);
  double sEv=-99999;
  if(!chk&&d<3&&std::fabs(be-1)<MV-100){sEv=evS(false);double em=30*d;if(sEv-em>=be)return sEv-em;}
  if(nok&&d>=3&&!chk&&attM(s)>=1&&fastS()+150>=be){
    if(sEv==-99999)sEv=evS(false);
    if(sEv>=be){
      int R=2+(d>=7?1:0);
      uH1[ply]=H1;uH2[ply]=H2;H1^=ZS1;H2^=ZS2;STM^=1;capf=0;if(nnOn)nnPush(0,0,0,0);
      double nv=-ns(d-1-R,-be,-be+1,ply+1,false,false,ext);
      H1=uH1[ply];H2=uH2[ply];STM^=1;if(nnOn)nnN--;
      if(ABORT)return 0;
      if(nv>=be)return be;}}
  if(!chk&&nok&&d==1){if(sEv==-99999)sEv=evS(false);double rz=sEv+30;if(rz<be){double q=qs(al,be,ply,0,false,-1);return q>rz?q:rz;}}
  if(ttm==0&&d>=(pv?4:8)){
    capf=cf;ns(d-2,al,be,ply,false,chk,ext);if(ABORT)return 0;
    {int32_t m2=0,d2=0;if(ttProbe(h1,h2,m2,d2))ttm=m2;}}
  int o=ply*MS,n=gen(ply,false);
  if(ttm){for(int i=0;i<n;i++)if(MVS[o+i]==ttm){SCS[o+i]=2000000;break;}}
  bool doFut=false;
  if(!chk&&d<4&&std::fabs(al)<MV-100){if(sEv==-99999)sEv=evS(false);doFut=sEv+FUTM[d]<=al;}
  double best=-INF;int bm=0,flag=2,ms=0,nq=0;int qb=ply*64;
  for(int i=0;i<n;i++){
    SELSORT(o,n,i)
    int m=MVS[o+i],f=m&127,t=m>>7,pc=B[f],cp=B[t];bool isCap=cp!=0;
    mk(m,ply);
    if(ownChk(s,f,t,pc,chk)){um(m,ply);continue;}
    bool gc=givesChk(s,f,t);
    if(doFut&&ms>0&&!isCap&&!gc){um(m,ply);ms++;continue;}
    if(!pv&&!chk&&d<=3&&!isCap&&!gc&&ms>=LMPT[d]&&HT[pc*90+t]<=0&&m!=KL0&&m!=KL1){um(m,ply);ms++;continue;}
    capf=isCap?1:0;
    double v;
    if(ms==0){v=-ns(d-1,-be,-al,ply+1,true,gc,ext);}
    else{
      int rd=0;
      if(d>=3&&ms>=3&&!isCap&&!chk&&!gc){rd=LMRT[(d>39?39:d)*64+(ms>63?63:ms)];if(!pv&&rd<1)rd=1;if(m==KL0||m==KL1)rd--;int hs=HT[pc*90+t];if(hs>800)rd--;else if(hs<0&&rd>0)rd++;if(pv&&rd>0)rd--;if(rd<0)rd=0;if(rd>d-2)rd=d-2;}
      v=-ns(d-1-rd,-al-1,-al,ply+1,true,gc,ext);
      if(rd>0&&v>al&&!ABORT){capf=isCap?1:0;v=-ns(d-1,-al-1,-al,ply+1,true,gc,ext);}
      if(v>al&&v<be&&!ABORT){capf=isCap?1:0;v=-ns(d-1,-be,-al,ply+1,true,gc,ext);}}
    um(m,ply);
    if(ABORT)return 0;
    ms++;
    if(!isCap&&nq<64){QL[qb+nq]=m;nq++;}
    if(v>best){best=v;bm=m;if(v>al){al=v;flag=0;if(al>=be){
      if(!isCap){int k2=ply*2;if(KL[k2]!=m){KL[k2+1]=KL[k2];KL[k2]=m;}int bon=d*d;HT[pc*90+t]+=bon;if(HT[pc*90+t]>60000)for(int z=0;z<1440;z++)HT[z]>>=1;
        for(int z=0;z<nq-1;z++){int qm=QL[qb+z],qf=qm&127,qt=qm>>7,qi=B[qf]*90+qt;HT[qi]-=bon>>1;}}
      if(std::fabs(best)<MV-100)ttStore(h1,h2,d,1,best,bm);
      return best;}}}}
  if(ms==0)return-(MV-ply);
  if(std::fabs(best)<MV-100)ttStore(h1,h2,d,flag,best,bm);
  else if(bm)ttStore(h1,h2,0,3,0,bm);
  return best;}

void setup(const char*bd,bool red){
  memset(B,0,sizeof B);PN[0]=0;PN[1]=0;memset(PCN,0,sizeof PCN);memset(PCOL,0,sizeof PCOL);kingSq[0]=-1;kingSq[1]=-1;
  mat=0;mat2=0;matD=0;att=0;H1=red?ZS1:0;H2=red?ZS2:0;STM=red?0:1;
  for(int sq=0;sq<90;sq++){unsigned char ch=(unsigned char)bd[sq];int code=CODE[ch&127];if(code==0)continue;int s=code>>3,t=code&7;
    B[sq]=code;PL[s*16+PN[s]]=sq;PI[sq]=PN[s];PN[s]++;PCN[code]++;if(t==7)PCOL[s*9+sq%9]++;
    H1^=Z1[code*90+sq];H2^=Z2[code*90+sq];
    double sg=s?-1:1;mat+=sg*(EVEx[code]+PSTv[code*90+sq]);mat2+=sg*DPT[code*90+sq];matD+=sg*EVDx[code];
    if(t==1||t==2||t==6)att++;
    if(t==5)kingSq[s]=sq;}
  nnN=0;nnOn=nn::G_ON&&nn::G.ok;if(nnOn)nnFull();}
void setPly(){double na=std::max(0.0,std::min(1.0,(22-g_ply)/22.0)),nb=std::max(0.0,std::min(1.0,(20-g_ply)/20.0));if(na!=OPA||nb!=OPB){OPA=na;OPB=nb;ecClear();}}
void repPrep(){RN0=_REPN;REPON=_REPON;if(!_REPON)return;for(int j=0;j<=_REPN;j++)RCL[j]=_RCP[j]==1?j:(j>0?RCL[j-1]:0);}
void ctx(int ply,const Rep*rep){
  g_ply=ply;_REPON=false;_REPN=0;
  if(rep&&rep->n>=0&&rep->n<1090){_REPON=true;_REPN=rep->n;int n=rep->n+1;memcpy(_RH,rep->h1,n*4);memcpy(_RH2,rep->h2,n*4);memcpy(_RCH,rep->ch,n);memcpy(_RCP,rep->cp,n);}}
  // ----- khoi tao mot lan tim kiem goc (khong tang 'age': ham search() tang truoc khi tao luong)
  void rootInitT(int cap,int64_t t0){setPly();NC=0;T0=t0;CAP=cap;ABORT=false;capf=0;if(!ND)for(int i=0;i<16*90;i++)HT[i]>>=2;memset(KL,0,sizeof KL);repPrep();}
  void rootInit(int cap){if(!ND)age=(age+1)&31;rootInitT(cap,nowMs());}   // dung cho moveSafe (1 luong)

  struct RootIn { const char*bd; bool red; const int*moves; const int*pen; int n,maxD,capMs,d0,hmv; double hsc; int ply; const Rep*rep; int64_t t0; bool ext=false; };
  struct RootOut { int bestM=0,doneD=0; double bestS=0,nodes=0; bool only=false; };

  // idx==0: luong chinh; idx>0: luong phu (cung tim goc, bo qua mot so do sau, chi de lam day TT)
  void runRoot(const RootIn&I,int idx,RootOut&O){
    isHelper=idx>0;
    ctx(I.ply,I.rep);setup(I.bd,I.red);rootInitT(I.capMs,I.t0);
    int n=I.n,maxD=I.maxD;
    std::vector<int> rmv(n),rsv(n),rpv(n);int*rm=rmv.data(),*rs=rsv.data(),*rp=rpv.data();
    for(int i=0;i<n;i++){rm[i]=I.moves[i];rp[i]=I.pen?I.pen[i]:0;int f=rm[i]&127,t=rm[i]>>7,pc=B[f],cp=B[t];
      rs[i]=cp?100000+VALN[cp&7]*10-VALN[pc&7]:i32(PSTv[pc*90+t]-PSTv[pc*90+f]+CEN[t]);}
    for(int i=1;i<n;i++){int m=rm[i],sc=rs[i],p=rp[i];int j=i-1;while(j>=0&&rs[j]<sc){rm[j+1]=rm[j];rs[j+1]=rs[j];rp[j+1]=rp[j];j--;}rm[j+1]=m;rs[j+1]=sc;rp[j+1]=p;}
    bool hF=false;
    if(I.hmv){int hi=-1;for(int i=0;i<n;i++)if(rm[i]==I.hmv){hi=i;hF=true;break;}
      if(hi>0){int m=rm[hi],p=rp[hi];for(int j=hi;j>0;j--){rm[j]=rm[j-1];rs[j]=rs[j-1];rp[j]=rp[j-1];}rm[0]=m;rs[0]=2000000;rp[0]=p;}else if(hi==0)rs[0]=2000000;}
    int bestM=n?rm[0]:0,doneD=0;double bestS=0,prev=(hF?I.hsc:0);
    bool extDone=false;
    int64_t lastIt=0;   // thoi gian do sau hoan tat gan nhat (du doan do sau ke tiep co kip khong)
    if(n==1){O.bestM=rm[0];O.doneD=0;O.bestS=0;O.nodes=0;O.only=true;return;}
    for(int d=(I.d0>1&&hF?std::max(1,I.d0-3):1);d<=maxD;d++){
      int64_t el=nowMs()-T0;
      int64_t ecap=CAP+g_capBonus.load(std::memory_order_relaxed);
      if(d>2&&el>ecap*0.85)break;
      // (lay tu ban 9_15) khong bat dau do sau moi neu du doan khong kip: thoi gian da dung + 1.6 x do sau truoc > 90% CAP
      if(PRED&&idx==0&&CAP>=1000&&d>4&&lastIt>0&&el+lastIt*1.6>ecap*0.9)break;
      if(isHelper){int q=(idx-1)%20;if(((d+SKP[q])/SKS[q])%2)continue;}
      int64_t itT=nowMs();
      double al=-INF,be=INF;
      if(d>=5){al=prev-35;be=prev+35;}
      bool finished=false,okPart=false;double itBest=-INF;int itBM=0;
      for(int att2=0;att2<4;att2++){
        double a=al;itBest=-INF;itBM=0;bool failHigh=false,firstDone=false;
        for(int i=0;i<n;i++){
          int m=rm[i],t=m>>7,cp=B[t];double pn=rp[i];
          mk(m,0);
          if(inChk(STM^1)){um(m,0);rs[i]=-INF;continue;}
          bool gc=inChk(STM);
          capf=cp?1:0;
          double v;
          if(!firstDone){v=-ns(d-1,-(be+pn),-(a+pn),1,true,gc,0)-pn;}
          else{v=-ns(d-1,-(a+pn)-1,-(a+pn),1,true,gc,0)-pn;if(!ABORT&&v>a+1e-6){capf=cp?1:0;v=-ns(d-1,-(be+pn),-(a+pn),1,true,gc,0)-pn;}}
          um(m,0);
          if(ABORT)break;
          firstDone=true;rs[i]=i32(v);
          if(v>itBest+1e-6){itBest=v;itBM=m;}
          if(v>a+1e-6){a=v;if(a>=be){failHigh=true;break;}}}
        if(ABORT){okPart=firstDone&&itBM!=0&&itBest>al;break;}
        if(itBest<=al&&al>-INF){al=-INF;continue;}
        if(failHigh||(itBest>=be&&be<INF)){be=INF;continue;}
        finished=true;break;}
      if(ABORT){if(okPart){bestM=itBM;bestS=itBest;}break;}
      if(!finished)break;
      // (v22) diem tut >= KAMI_EXT_DROP so voi do sau truoc => noi them thoi gian (1 lan / nuoc, chi luong chinh cua search())
      if(I.ext&&idx==0&&!extDone&&doneD>0&&d>=5&&itBest>-20000&&prev-itBest>=KAMI_EXT_DROP){extDone=true;g_capBonus.store((int64_t)I.capMs*KAMI_EXT_FRAC_PCT/100,std::memory_order_relaxed);}
      bestM=itBM;bestS=itBest;prev=itBest;doneD=d;lastIt=nowMs()-itT;
      if(idx==0&&g_trace)g_trace(d,itBest,(double)(nowMs()-T0),(double)NC);
      int bi=-1;for(int i=0;i<n;i++)if(rm[i]==itBM){bi=i;break;}
      if(bi>0){int m=rm[bi],p=rp[bi];for(int j=bi;j>0;j--){rm[j]=rm[j-1];rs[j]=rs[j-1];rp[j]=rp[j-1];}rm[0]=m;rs[0]=2000000;rp[0]=p;}
      else if(bi==0){rs[0]=2000000;}
      for(int i=1;i<n;i++){if(rs[i]>=2000000)rs[i]=1999999;}
      if(bestS>MV-200)break;}
    O.bestM=bestM;O.doneD=doneD;O.bestS=bestS;O.nodes=(double)NC;O.only=false;}

  // ----- cac ham phu tro (giu nguyen thuat toan ban JS)
  bool moveSafeImpl(const char*bd,bool red,int mvI,int capMs,int ply,const Rep*rep){
    ctx(ply,rep);setup(bd,red);rootInit(capMs);
    const int D=4;const double T=100;
    auto sOf=[&](int m,double al,double be,bool&ok)->double{int t=m>>7,cp=B[t];mk(m,0);if(inChk(STM^1)){um(m,0);ok=false;return 0;}bool gc=inChk(STM);capf=cp?1:0;double v=-ns(D-1,-be,-al,1,true,gc,0);um(m,0);ok=true;return v;};
    bool ok;double sc=sOf(mvI,-INF,INF,ok);
    if(ABORT||!ok)return true;
    int n=gen(0,false);std::vector<int> list(MVS,MVS+n);
    for(int m:list){if(m==mvI)continue;bool ok2;double v=sOf(m,sc+T-1,sc+T,ok2);if(ABORT)return true;if(ok2&&v>=sc+T)return false;}
    return true;}
  int ponderMoveImpl(const char*bd,bool red,int mi){
    setup(bd,red);mk(mi,0);int32_t pm=0,pd=0;ttProbe(H1,H2,pm,pd);int out=0;
    if(pm){int n=gen(1,false),s=STM;for(int i=0;i<n;i++){if(MVS[MS+i]==pm){mk(pm,1);bool bad=inChk(s);um(pm,1);if(!bad)out=pm;break;}}}
    um(mi,0);return out;}
  int legalImpl(const char*bd,bool red,int*out){setup(bd,red);int n=gen(0,false),s=STM,c=0;for(int i=0;i<n;i++){int m=MVS[i];mk(m,0);if(!inChk(s))out[c++]=m;um(m,0);}return c;}
  uint64_t perftRec(int d,int ply){if(d==0)return 1;int n=gen(ply,false);uint64_t c=0;int s=STM;for(int i=0;i<n;i++){int m=MVS[ply*MS+i];mk(m,ply);if(!inChk(s))c+=perftRec(d-1,ply+1);um(m,ply);}return c;}
  uint64_t perftImpl(const char*bd,bool red,int d){setup(bd,red);return perftRec(d,0);}
  double evalPosImpl(const char*bd,bool red,int ply,int chk){g_ply=ply;setup(bd,red);setPly();return evS(chk<0?inChk(STM):chk!=0);}
  double evalRedAtImpl(const char*bd,int ply){setup(bd,true);OPA=std::max(0.0,std::min(1.0,(22-ply)/22.0));OPB=std::max(0.0,std::min(1.0,(20-ply)/20.0));return evalRed();}
  void posInfoImpl(const char*bd,bool red,int32_t*h1,int32_t*h2,int*chk){setup(bd,red);*h1=H1;*h2=H2;*chk=inChk(STM)?1:0;}
  double evalBaseImpl(const char*bd,bool red,int ply,int chk){g_ply=ply;setup(bd,red);setPly();int sv=XON;XON=0;double e=evS(chk<0?inChk(STM):chk!=0);XON=sv;return e;}
  void clearHeurW(){memset(HT,0,sizeof HT);memset(KL,0,sizeof KL);}
};

Worker* W0=nullptr;
const int MAXHW=16;
Worker* HWp[MAXHW]={};             // luong phu Lazy SMP / worker ponder (tao khi can, song suot tien trinh)
std::mutex g_wmu;
Worker* getHW(int i){ std::lock_guard<std::mutex> l(g_wmu); if(!HWp[i]) HWp[i]=new Worker(); return HWp[i]; }
Worker& W(){ if(!W0) W0=new Worker(); return *W0; }
Worker* WU=nullptr; std::mutex g_umu;   // worker rieng cho ham tien ich (cham diem tu giao dien) - khong tranh khoa voi luc dang tim nuoc
void forAll(void(*f)(Worker&)){ f(W()); std::lock_guard<std::mutex> l(g_wmu); for(int i=0;i<MAXHW;i++) if(HWp[i]) f(*HWp[i]); }
}// anon

#if defined(KAMI_HAVE_NNUE_DATA) && (!defined(KAMI_TUNE) || defined(KAMI_BAKED))   // ban tune/match (-DKAMI_TUNE ro rang, khong BAKED) khong tu bat NNUE; ban that (BAKED tu bat KAMI_TUNE) thi co
static struct NnInit{NnInit(){if(sizeof(NNUE_DATA)>40&&nn::load(NNUE_DATA,(int)sizeof(NNUE_DATA))){nn::G_ON=NNUE_DEFAULT_ON;nn::G_MIX=NNUE_DEFAULT_MIX;}}} nnInit_;
#endif
void init(){buildRays();
  memset(CODE,0,sizeof CODE);const char*CH="RNBAKCP";for(int t=1;t<=7;t++){CODE[(int)CH[t-1]]=t;CODE[(int)CH[t-1]+32]=8+t;}
  if(!TT)ttAllocEntries((size_t)TTM+1);
  ttWipe();age=0;
  forAll([](Worker&w){w.clearHeurW();w.ecClear();w.OPA=w.OPB=0;});}
void setFlags(int nd,int x,int open,int xs){bool ch=false;if(nd>=0)ND=nd;if(x>=0&&x!=XON){XON=x;ch=true;}if(open>=0&&open!=OPEN_ON){OPEN_ON=open;ch=true;}if(xs>=0&&xs!=XS){XS=xs;ch=true;}if(ch)forAll([](Worker&w){w.ecClear();});}
bool nnueLoad(const uint8_t*d,int n){if(g_active.load()>0)return false;bool ok=nn::load(d,n);forAll([](Worker&w){w.ecClear();});ttWipe();age=0;return ok;}   // tu choi khi dang tim kiem/ponder; xoa bang bam vi diem cu/moi khac thang do
bool nnueSet(int on,int mix){if(g_active.load()>0)return false;if(on>=0)nn::G_ON=on?1:0;if(mix>=0)nn::G_MIX=mix>200?200:mix;forAll([](Worker&w){w.ecClear();});ttWipe();age=0;return true;}
int  nnueInfo(char*buf,int cap){std::string t=nn::info();if(cap<=0)return 0;int n=(int)t.size();if(n>cap-1)n=cap-1;memcpy(buf,t.data(),n);buf[n]=0;return n;}
void ttClear(){ttWipe();age=0;}
#ifdef KAMI_TUNE
void setTune(const double*p,int n){for(int i=0;i<KT_N;i++)TP[i]=(i<n)?p[i]:1.0;tuneRebuild();forAll([](Worker&w){w.ecClear();});}
int tuneCount(){return KT_N;}
#endif
bool setHashMB(int mb){if(g_active.load()>0)return false;bool ok=ttAllocMB(mb);age=0;return ok;}
int  getHashMB(){return (int)(((size_t)(TTM+1)*16)>>20);}
void clearHeur(){forAll([](Worker&w){w.clearHeurW();});}
void stop(){g_stop.store(true);}
void setPredict(int on){PRED=on?1:0;}
void setThreads(int n){g_threads=n<1?1:n>16?16:n;}
int  getThreads(){return g_threads;}
void setTrace(void(*cb)(int,double,double,double)){g_trace=cb;}

struct ActiveGuard{ActiveGuard(){g_active++;}~ActiveGuard(){g_active--;}};
Result search(const char*bd,bool red,const int*moves,const int*pen,int n,int maxD,int capMs,int d0,int hmv,double hsc,int ply,const Rep*rep){
  ActiveGuard ag;g_stop.store(false);g_hstop.store(false);g_capBonus.store(0);
  if(!ND)age=(age+1)&31;                    // tang truoc khi tao luong => cac luong chi doc
  int T=n<2?1:g_threads;
  Worker::RootIn I{bd,red,moves,pen,n,maxD,capMs,d0,hmv,hsc,ply,rep,nowMs(),true};
  std::vector<Worker::RootOut> outs(T);
  std::vector<std::thread> th;
  for(int h=1;h<T;h++){Worker*w=getHW(h-1);Worker::RootOut*o=&outs[h];try{th.emplace_back([w,&I,h,o]{w->runRoot(I,h,*o);});}catch(...){break;}}
  W().runRoot(I,0,outs[0]);
  g_hstop.store(true);
  for(size_t i=0;i<th.size();i++)th[i].join();
  g_capBonus.store(0);
  Worker::RootOut best=outs[0];double nodes=outs[0].nodes;
  for(int h=1;h<T;h++){nodes+=outs[h].nodes;if(outs[h].bestM&&outs[h].doneD>best.doneD)best=outs[h];}
  return Result{best.bestM,best.doneD,best.bestS,nodes,best.only};}

void resetStop(){g_stop.store(false);}
// Tim kiem 1 luong tren worker rieng (wid 1..16) - dung de ponder song song nhieu thế cờ khac nhau.
// KHONG dung chung voi search() cung luc; khong tu dat lai co stop (goi resetStop() truoc khi chay).
Result searchW(int wid,const char*bd,bool red,const int*moves,int n,int maxD,int capMs,int ply){
  if(wid<1||wid>MAXHW||n<1) return Result{0,0,0,0,false};
  ActiveGuard ag;
  Worker*w=getHW(wid-1);
  Worker::RootIn I{bd,red,moves,nullptr,n,maxD,capMs,0,0,0.0,ply,nullptr,nowMs()};
  Worker::RootOut o;w->runRoot(I,0,o);
  return Result{o.bestM,o.doneD,o.bestS,o.nodes,o.only};}

bool moveSafe(const char*bd,bool red,int mvI,int capMs,int ply,const Rep*rep){g_stop.store(false);return W().moveSafeImpl(bd,red,mvI,capMs,ply,rep);}
int ponderMove(const char*bd,bool red,int mi){return W().ponderMoveImpl(bd,red,mi);}
int legalMoves(const char*bd,bool red,int*out){return W().legalImpl(bd,red,out);}
uint64_t perft(const char*bd,bool red,int d){return W().perftImpl(bd,red,d);}
double evalPos(const char*bd,bool red,int ply,int chk){return W().evalPosImpl(bd,red,ply,chk);}
double evalRedAt(const char*bd,int ply){return W().evalRedAtImpl(bd,ply);}
double evalRedUtil(const char*bd,int ply){std::lock_guard<std::mutex> l(g_umu);if(!WU)WU=new Worker();return WU->evalRedAtImpl(bd,ply);}
void posInfo(const char*bd,bool red,int32_t*h1,int32_t*h2,int*chk){W().posInfoImpl(bd,red,h1,h2,chk);}
double evalBase(const char*bd,bool red,int ply,int chk){return W().evalBaseImpl(bd,red,ply,chk);}
}// kami

#include "book.h"
#include <vector>
#include <cstdint>
#include <cstring>
#include <atomic>
#include <mutex>
namespace kbook {
namespace {
const char* A64="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
const char* SYM="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.,;:!?*+=/()[]<>|^~";
int NSYM; int I[256];
std::vector<int> T;        // T[i] = s*90+t
int O[8100];               // O[s*90+t] = i (hoac -1)
int NS; long V2;
bool inited=false;
int a64idx(char c){ const char*p=strchr(A64,c); return (p&&c)?(int)(p-A64):-1; }
void initTables(){
  if(inited) return; inited=true;
  NSYM=(int)strlen(SYM); V2=(long)NSYM*NSYM;
  for(int i=0;i<256;i++) I[i]=-1;
  for(int i=0;i<NSYM;i++) I[(unsigned char)SYM[i]]=i;
  auto ep=[](int r,int c){ static const int E0[]={2,6},E2[]={0,4,8},E4[]={2,6},E5[]={2,6},E7[]={0,4,8},E9[]={2,6};
    const int*a=nullptr;int n=0;
    switch(r){case 0:a=E0;n=2;break;case 2:a=E2;n=3;break;case 4:a=E4;n=2;break;case 5:a=E5;n=2;break;case 7:a=E7;n=3;break;case 9:a=E9;n=2;break;default:return false;}
    for(int i=0;i<n;i++) if(a[i]==c) return true; return false; };
  auto ap=[](int r,int c){ return (c==4&&(r==1||r==8))||((c==3||c==5)&&(r==0||r==2||r==7||r==9)); };
  T.clear();
  for(int s=0;s<90;s++)for(int t=0;t<90;t++){
    O[s*90+t]=-1; if(s==t) continue;
    int r1=s/9,c1=s%9,r2=t/9,c2=t%9,dr=r2-r1,dc=c2-c1,a=dr<0?-dr:dr,b=dc<0?-dc:dc;
    bool ok=dr==0||dc==0||a*b==2||(a==2&&b==2&&ep(r1,c1)&&ep(r2,c2)&&((r1<5)==(r2<5)))||(a==1&&b==1&&ap(r1,c1)&&ap(r2,c2)&&((r1<5)==(r2<5)));
    if(ok){ O[s*90+t]=(int)T.size(); T.push_back(s*90+t); }
  }
  NS=(int)T.size()*3;
}
struct Edge{ uint16_t mv; int16_t w; uint32_t child; };   // child=0xFFFFFFFF: khong co nut con
struct Store{
  std::vector<uint32_t> start; std::vector<uint16_t> cnt;  // theo nut
  std::vector<Edge> edges;
  std::vector<uint32_t> boundary[5];                       // nut can giai ma o phan k+1
  int loaded=0;
} S;
std::mutex mu; std::atomic<bool> rdy(false);
const uint32_t NONE=0xFFFFFFFFu;
uint32_t newNode(){ S.start.push_back(0); S.cnt.push_back(0); return (uint32_t)S.start.size()-1; }

struct Dec{
  const unsigned char* D; size_t L,p=0; long q=0; int lim; std::vector<uint32_t>* nb; bool bad=false;
  long G(){ if(p+1>=L){ bad=true; p+=2; return 0; } int a=I[D[p]],b=I[D[p+1]]; if(a<0||b<0){bad=true;} p+=2; return (long)a*NSYM+b; }
  void nd(uint32_t node,int dep){
    std::vector<Edge> a;
    for(;;){
      if(bad) break;
      if(q>0){ q--; break; }
      if(p>=L) break;
      long v=G(); if(v>=NS){ q=v-NS+1; continue; }
      int mvi=(int)(v/3); int w; int lf;
      if(v%3==0){ w=3; lf=0; } else if(v%3==1){ w=-1; lf=0; }
      else{ long z=G(); if(z==V2-1){ long h=G(); long l2=G(); z=h*V2+l2; } lf=(int)(z%2); z=(z-lf)/2; w=(int)((z%2)? -((z+1)/2) : z/2); }
      if(w>32767) w=32767; if(w<-32768) w=-32768;
      Edge e; e.mv=(uint16_t)mvi; e.w=(int16_t)w; e.child=NONE;
      if(!lf){ uint32_t ch=newNode(); e.child=ch; a.push_back(e);
        if(dep+1<lim) nd(ch,dep+1); else nb->push_back(ch);
      } else a.push_back(e);
    }
    S.start[node]=(uint32_t)S.edges.size(); S.cnt[node]=(uint16_t)a.size();
    for(auto&e:a) S.edges.push_back(e);
  }
};
int findEdge(uint32_t node,int mvi){
  uint32_t s=S.start[node]; int c=S.cnt[node];
  for(int i=0;i<c;i++) if(S.edges[s+i].mv==mvi) return (int)(s+i);
  return -1;
}
bool codeToMv(const char* c,int& mvi,int& n){
  int a=a64idx(c[0]),b=a64idx(c[1]),d=a64idx(c[2]); if(a<0||b<0||d<0) return false;
  n=(a<<12)|(b<<6)|d; if(n>=8100) return false; mvi=O[n]; return true; }
void mvToCode(int mvi,bool mirror,char* out){
  int n=T[mvi];
  if(mirror){ int s=n/90,t=n%90; s=(s/9)*9+8-s%9; t=(t/9)*9+8-t%9; n=s*90+t; }
  out[0]=A64[(n>>12)&63]; out[1]=A64[(n>>6)&63]; out[2]=A64[n&63]; }
int mirrorMvi(int mvi){ int n=T[mvi],s=n/90,t=n%90; s=(s/9)*9+8-s%9; t=(t/9)*9+8-t%9; return O[s*90+t]; }
bool walk(const char*key,size_t len,bool mirror,uint32_t& node){
  if(len%3) return false; node=0;
  for(size_t i=0;i<len;i+=3){
    int mvi,n; if(!codeToMv(key+i,mvi,n)||mvi<0) return false;
    if(mirror){ mvi=mirrorMvi(mvi); if(mvi<0) return false; }
    int e=findEdge(node,mvi); if(e<0) return false;
    uint32_t ch=S.edges[e].child; if(ch==NONE) return false; node=ch; }
  return true;
}
}
void reset(){ std::lock_guard<std::mutex> l(mu); rdy=false; S=Store(); }
bool load(int part,const char* data,size_t len){
  std::lock_guard<std::mutex> l(mu); initTables();
  if(part<1||part>4||!data) return false;
  if(part==1){ rdy=false; S=Store(); newNode(); S.boundary[0].push_back(0); S.loaded=0; }
  if(S.loaded!=part-1) return false;
  Dec d; d.D=(const unsigned char*)data; d.L=len; d.lim=10*part; std::vector<uint32_t> nb; d.nb=&nb;
  std::vector<uint32_t> roots=S.boundary[part-1];
  for(size_t r=0;r<roots.size()&&!d.bad;r++) d.nd(roots[r],10*part-10);
  if(d.bad) return false;
  S.boundary[part]=nb; S.loaded=part;
  if(part==4) rdy=true;
  return true;
}
bool ready(){ return rdy.load(); }
size_t nodeCount(){ return S.start.size(); }
static void emit(uint32_t node,bool mirror,std::string& out){
  uint32_t s=S.start[node]; int c=S.cnt[node]; char code[4]={0,0,0,0};
  for(int i=0;i<c;i++){ const Edge&e=S.edges[s+i]; mvToCode(e.mv,mirror,code); if(i) out+=','; out.append(code,3); out+=':'; out+=std::to_string((int)e.w); }
}
bool get(const char* key,size_t len,std::string& out){
  out.clear(); if(!rdy.load()) return false;
  uint32_t node;
  if(walk(key,len,false,node)){ emit(node,false,out); return true; }
  // khoa guong (JS: m=mk(key); neu m===key thi khong co)
  bool same=true; { std::string mk; mk.reserve(len); for(size_t i=0;i+3<=len;i+=3){ int mvi,n; if(!codeToMv(key+i,mvi,n)||mvi<0){ return false; } char c3[3]; mvToCode(mvi,true,c3); if(memcmp(c3,key+i,3)) same=false; } }
  if(same) return false;
  if(walk(key,len,true,node)){ if(S.cnt[node]==0) return true; emit(node,true,out); return true; }
  return false;
}
}

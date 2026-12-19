// JNI cho lop Java kami.engine.KamiEngine
#include <jni.h>
#include <mutex>
#include <chrono>
#include <vector>
#include <cstring>
#include "engine.h"
#include "book.h"
using namespace kami;

static std::mutex g_mu;   // engine dung bien toan cuc => moi lan chi 1 luong; stop() khong can khoa

namespace {
struct Str { JNIEnv*e; jstring s; const char*c; bool ok;
  Str(JNIEnv*e_,jstring s_):e(e_),s(s_),c(nullptr),ok(false){ if(s){ c=e->GetStringUTFChars(s,nullptr); ok=c&&strlen(c)>=90; } }
  ~Str(){ if(c) e->ReleaseStringUTFChars(s,c); } };
struct RepArgs {
  Rep r; std::vector<int32_t> a,b; std::vector<uint8_t> c,d; bool on=false;
  RepArgs(JNIEnv*e,jint n,jintArray h1,jintArray h2,jbyteArray ch,jbyteArray cp){
    if(n<0||n>=1090||!h1||!h2||!ch||!cp) return;
    int cnt=n+1;
    if(e->GetArrayLength(h1)<cnt||e->GetArrayLength(h2)<cnt||e->GetArrayLength(ch)<cnt||e->GetArrayLength(cp)<cnt) return;
    a.resize(cnt);b.resize(cnt);c.resize(cnt);d.resize(cnt);
    e->GetIntArrayRegion(h1,0,cnt,a.data()); e->GetIntArrayRegion(h2,0,cnt,b.data());
    e->GetByteArrayRegion(ch,0,cnt,(jbyte*)c.data()); e->GetByteArrayRegion(cp,0,cnt,(jbyte*)d.data());
    r.n=n;r.h1=a.data();r.h2=b.data();r.ch=c.data();r.cp=d.data();on=true; }
  const Rep* get() const { return on?&r:nullptr; } };
}

extern "C" {
JNIEXPORT void JNICALL Java_kami_engine_KamiEngine_nInit(JNIEnv*,jclass){ std::lock_guard<std::mutex> l(g_mu); init(); }
JNIEXPORT void JNICALL Java_kami_engine_KamiEngine_nSetFlags(JNIEnv*,jclass,jint nd,jint x,jint open,jint xs){ std::lock_guard<std::mutex> l(g_mu); setFlags(nd,x,open,xs); }
JNIEXPORT void JNICALL Java_kami_engine_KamiEngine_nTtClear(JNIEnv*,jclass){ std::lock_guard<std::mutex> l(g_mu); ttClear(); }
JNIEXPORT void JNICALL Java_kami_engine_KamiEngine_nClearHeur(JNIEnv*,jclass){ std::lock_guard<std::mutex> l(g_mu); clearHeur(); }
JNIEXPORT void JNICALL Java_kami_engine_KamiEngine_nStop(JNIEnv*,jclass){ stop(); }
JNIEXPORT jboolean JNICALL Java_kami_engine_KamiEngine_nSetHashMB(JNIEnv*,jclass,jint mb){ std::lock_guard<std::mutex> l(g_mu); return setHashMB(mb)?JNI_TRUE:JNI_FALSE; }
JNIEXPORT void JNICALL Java_kami_engine_KamiEngine_nSetPredict(JNIEnv*,jclass,jint on){ std::lock_guard<std::mutex> l(g_mu); setPredict(on); }
JNIEXPORT void JNICALL Java_kami_engine_KamiEngine_nSetThreads(JNIEnv*,jclass,jint n){ std::lock_guard<std::mutex> l(g_mu); setThreads(n); }

// tra ve {mv, depth, score, nodes, only(0/1), ponderMv, ms}; null neu tham so sai
JNIEXPORT jdoubleArray JNICALL Java_kami_engine_KamiEngine_nSearch(JNIEnv*e,jclass,jstring board,jboolean red,jintArray moves,jintArray pen,
    jint maxD,jint capMs,jint d0,jint hmv,jdouble hsc,jint ply,jint repN,jintArray rh,jintArray rh2,jbyteArray rch,jbyteArray rcp){
  Str b(e,board); if(!b.ok||!moves) return nullptr;
  int n=e->GetArrayLength(moves); if(n<=0||n>200) return nullptr;
  std::vector<jint> mv(n),pn(n,0);
  e->GetIntArrayRegion(moves,0,n,mv.data());
  if(pen&&e->GetArrayLength(pen)>=n) e->GetIntArrayRegion(pen,0,n,pn.data());
  RepArgs rep(e,repN,rh,rh2,rch,rcp);
  std::lock_guard<std::mutex> l(g_mu);
  auto t0=std::chrono::steady_clock::now();
  Result r=search(b.c,red,(const int*)mv.data(),(const int*)pn.data(),n,maxD,capMs,d0,hmv,hsc,ply,rep.get());
  int pm=0; if(!r.only&&r.mv) pm=ponderMove(b.c,red,r.mv);
  double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
  double out[7]={(double)r.mv,(double)r.d,r.sc,r.nodes,r.only?1.0:0.0,(double)pm,ms};
  jdoubleArray arr=e->NewDoubleArray(7); if(!arr) return nullptr; e->SetDoubleArrayRegion(arr,0,7,out); return arr; }

// ponder song song: moi goi chay tren 1 worker rieng (wid>=1), khong khoa g_mu
JNIEXPORT jdoubleArray JNICALL Java_kami_engine_KamiEngine_nSearchW(JNIEnv*e,jclass,jint wid,jstring board,jboolean red,jintArray moves,jint maxD,jint capMs,jint ply){
  Str b(e,board); if(!b.ok||!moves) return nullptr;
  int n=e->GetArrayLength(moves); if(n<=0||n>200) return nullptr;
  std::vector<jint> mv(n); e->GetIntArrayRegion(moves,0,n,mv.data());
  Result r=searchW(wid,b.c,red,(const int*)mv.data(),n,maxD,capMs,ply);
  double out[4]={(double)r.mv,(double)r.d,r.sc,r.nodes};
  jdoubleArray arr=e->NewDoubleArray(4); if(!arr) return nullptr; e->SetDoubleArrayRegion(arr,0,4,out); return arr; }
JNIEXPORT void JNICALL Java_kami_engine_KamiEngine_nResetStop(JNIEnv*,jclass){ resetStop(); }

JNIEXPORT jboolean JNICALL Java_kami_engine_KamiEngine_nMoveSafe(JNIEnv*e,jclass,jstring board,jboolean red,jint mv,jint capMs,jint ply,
    jint repN,jintArray rh,jintArray rh2,jbyteArray rch,jbyteArray rcp){
  Str b(e,board); if(!b.ok) return JNI_TRUE;
  RepArgs rep(e,repN,rh,rh2,rch,rcp);
  std::lock_guard<std::mutex> l(g_mu);
  return moveSafe(b.c,red,mv,capMs,ply,rep.get())?JNI_TRUE:JNI_FALSE; }

JNIEXPORT jintArray JNICALL Java_kami_engine_KamiEngine_nLegal(JNIEnv*e,jclass,jstring board,jboolean red){
  Str b(e,board); if(!b.ok) return nullptr;
  int out[200]; int n; { std::lock_guard<std::mutex> l(g_mu); n=legalMoves(b.c,red,out); }
  jintArray arr=e->NewIntArray(n); e->SetIntArrayRegion(arr,0,n,(const jint*)out); return arr; }

JNIEXPORT jlong JNICALL Java_kami_engine_KamiEngine_nPerft(JNIEnv*e,jclass,jstring board,jboolean red,jint d){
  Str b(e,board); if(!b.ok) return -1; std::lock_guard<std::mutex> l(g_mu); return (jlong)perft(b.c,red,d); }

JNIEXPORT jdouble JNICALL Java_kami_engine_KamiEngine_nEval(JNIEnv*e,jclass,jstring board,jboolean red,jint ply,jint chk){
  Str b(e,board); if(!b.ok) return 0; std::lock_guard<std::mutex> l(g_mu); return evalPos(b.c,red,ply,chk); }
JNIEXPORT jdouble JNICALL Java_kami_engine_KamiEngine_nEvalBase(JNIEnv*e,jclass,jstring board,jboolean red,jint ply,jint chk){
  Str b(e,board); if(!b.ok) return 0; std::lock_guard<std::mutex> l(g_mu); return evalBase(b.c,red,ply,chk); }

// diem tinh (goc nhin ben do) cho giao dien - khong dung g_mu nen khong bi chan khi dang tim nuoc
JNIEXPORT jdouble JNICALL Java_kami_engine_KamiEngine_nEvalRed(JNIEnv*e,jclass,jstring board,jint ply){
  Str b(e,board); if(!b.ok) return 0; return evalRedUtil(b.c,ply); }

// tra ve {h1, h2, chk} cua vi tri (phuc vu dung lich su lap nuoc)
JNIEXPORT jlongArray JNICALL Java_kami_engine_KamiEngine_nPosInfo(JNIEnv*e,jclass,jstring board,jboolean red){
  Str b(e,board); if(!b.ok) return nullptr; int32_t h1,h2; int chk;
  { std::lock_guard<std::mutex> l(g_mu); posInfo(b.c,red,&h1,&h2,&chk); }
  jlong o[3]={(jlong)h1,(jlong)h2,(jlong)chk}; jlongArray arr=e->NewLongArray(3); e->SetLongArrayRegion(arr,0,3,o); return arr; }

// ---- Book khai cuoc tinh (giai ma + tra cuu trong C++). Khong dung g_mu de khong bi chan khi dang tim nuoc ----
JNIEXPORT jboolean JNICALL Java_kami_engine_KamiEngine_nBkLoad(JNIEnv*e,jclass,jint part,jstring data){
  if(!data) return JNI_FALSE; jsize n=e->GetStringUTFLength(data); const char*c=e->GetStringUTFChars(data,nullptr); if(!c) return JNI_FALSE;
  bool ok=kbook::load(part,c,(size_t)n); e->ReleaseStringUTFChars(data,c); return ok?JNI_TRUE:JNI_FALSE; }
JNIEXPORT jboolean JNICALL Java_kami_engine_KamiEngine_nBkReady(JNIEnv*,jclass){ return kbook::ready()?JNI_TRUE:JNI_FALSE; }
JNIEXPORT jstring JNICALL Java_kami_engine_KamiEngine_nBkGet(JNIEnv*e,jclass,jstring key){
  if(!key||!kbook::ready()) return nullptr; jsize n=e->GetStringUTFLength(key); if(n<0||n>1000) return nullptr;
  const char*c=e->GetStringUTFChars(key,nullptr); if(!c) return nullptr; std::string out; bool f=kbook::get(c,(size_t)n,out); e->ReleaseStringUTFChars(key,c);
  if(!f) return nullptr; return e->NewStringUTF(out.c_str()); }

// ---- NNUE (nnue.h): thong tin / bat-tat / nap mang tu tep. Nap + bat tat chi nen goi luc khong tim kiem ----
JNIEXPORT jstring JNICALL Java_kami_engine_KamiEngine_nNnueInfo(JNIEnv*e,jclass){ char b[256]; nnueInfo(b,sizeof b); return e->NewStringUTF(b); }
JNIEXPORT jboolean JNICALL Java_kami_engine_KamiEngine_nNnueSet(JNIEnv*,jclass,jint on,jint mix){ std::lock_guard<std::mutex> l(g_mu); return nnueSet(on,mix)?JNI_TRUE:JNI_FALSE; }
JNIEXPORT jboolean JNICALL Java_kami_engine_KamiEngine_nNnueLoad(JNIEnv*e,jclass,jbyteArray data){
  if(!data) return JNI_FALSE; jsize n=e->GetArrayLength(data); if(n<=0||n>(8<<20)) return JNI_FALSE; std::vector<uint8_t> v((size_t)n);
  e->GetByteArrayRegion(data,0,n,reinterpret_cast<jbyte*>(v.data())); std::lock_guard<std::mutex> l(g_mu); return nnueLoad(v.data(),(int)n)?JNI_TRUE:JNI_FALSE; }
}

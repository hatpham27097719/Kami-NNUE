#include "book.h"
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <sys/resource.h>
int main(int argc,char**argv){
  std::string dir=argv[1];
  auto t0=std::chrono::steady_clock::now();
  for(int k=1;k<=4;k++){ std::ifstream f(dir+"/shard"+std::to_string(k)+".txt",std::ios::binary); std::stringstream ss; ss<<f.rdbuf(); std::string s=ss.str();
    if(!kbook::load(k,s.data(),s.size())){ printf("load %d FAIL\n",k); return 1; } }
  double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
  struct rusage ru; getrusage(RUSAGE_SELF,&ru);
  printf("loaded in %.0f ms, nodes %zu, ready %d, maxrss %ld MB\n",ms,kbook::nodeCount(),(int)kbook::ready(),ru.ru_maxrss/1024);
  std::ifstream f(dir+"/expect.txt"); std::string line; long n=0,bad=0,und=0;
  auto t1=std::chrono::steady_clock::now();
  while(std::getline(f,line)){ size_t tab=line.find('\t'); std::string key=line.substr(0,tab), exp=line.substr(tab+1);
    std::string out; bool found=kbook::get(key.c_str(),key.size(),out);
    std::string got=found?out:std::string("\x01");
    // JS undefined -> "\x01"; JS '' (exists, empty) -> ""
    if(got!=exp){ if(bad<10) printf("MISMATCH key=%s exp=[%s] got=[%s]\n",key.substr(0,30).c_str(),exp.substr(0,60).c_str(),got.substr(0,60).c_str()); bad++; }
    if(exp=="\x01") und++; n++; }
  double ms2=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t1).count();
  printf("queries %ld (js-undefined %ld) mismatches %ld, %.2f us/query\n",n,und,bad,ms2*1000/n);
  return bad?1:0; }

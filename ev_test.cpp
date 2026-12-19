#include "engine.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
int main(int,char**a){ kami::init(); FILE*f=fopen(a[1],"r"); char b[200]; char bd[100]; int ply; double e; int n=0,bad=0;
 while(fscanf(f,"%90s %d %lf",bd,&ply,&e)==3){ double c=kami::evalRedUtil(bd,ply); n++; if(c!=e){bad++;printf("DIFF %s %d js=%.17g c=%.17g\n",bd,ply,e,c);} }
 printf("n=%d bad=%d\n",n,bad); return bad!=0; }

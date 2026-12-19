#include "gamefmt.h"
#include <cstdio>
#include <iostream>
#include <sstream>
#include <fstream>
int main(int argc,char**argv){
  std::ifstream f(argv[1],std::ios::binary);std::stringstream ss;ss<<f.rdbuf();
  auto gs=gamefmt::splitGames(ss.str());
  for(auto&g:gs){auto G=gamefmt::readGame(g,true);
    printf("%d %d %d %d %d:",G.firstRed?1:0,G.error?1:0,G.result,G.draw?1:0,(int)G.moves.size());
    for(int m:G.moves)printf(" %d",m);printf("\n");}
}

#!/bin/sh
# Doi chieu gamefmt.h voi Book_Tool.html (module CT trong node). Dung: sh test_gamefmt.sh Book_Tool.html
set -e; H=$(dirname "$0"); T=$(mktemp -d)
node -e "const s=require('fs').readFileSync(process.argv[1],'utf8');const i=s.indexOf('var CT=(function(){'),j=s.indexOf('return {FBX:FBX',i),k=s.indexOf('})();',j);require('fs').writeFileSync(process.argv[2],s.slice(i,k+5)+'\nmodule.exports=CT;\n')" "$1" $T/ct.js
node $H/gen_samples.js $T/ct.js $T/s.txt
sed "s#/home/claude/work/v24_ctlib.js#$T/ct.js#;s#/tmp/samples.txt#$T/s.txt#" $H/ref_dump.js > $T/ref.js
g++ -O2 -std=c++17 -w -o $T/tg $H/test_gamefmt.cpp
node $T/ref.js > $T/ref.out; $T/tg $T/s.txt > $T/cpp.out
diff $T/ref.out $T/cpp.out && echo "gamefmt: GIONG JS ($(wc -l < $T/ref.out) van)"

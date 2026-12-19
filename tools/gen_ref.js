global._REPON=false;global._REPN=0;global._RH=new Int32Array(1100);global._RH2=new Int32Array(1100);global._RCH=new Uint8Array(1100);global._RCP=new Uint8Array(1100);
global.document={getElementById:()=>({style:{},textContent:'',addEventListener(){}}),addEventListener(){},currentScript:null};
global.window=global;global.localStorage={getItem:()=>null,setItem(){}};
const fs=require('fs');let code=fs.readFileSync('eng.js','utf8');code+="\n;globalThis.NE=NE;globalThis.INIT=INIT;globalThis.__mh=n=>{moveHistory=new Array(n)};";(0,eval)(code);
let seed=12345;const rnd=()=>{seed=(seed*1103515245+12345)&0x7fffffff;return seed/0x7fffffff;};
const toS=b=>b.map(r=>r.map(c=>c&&c!==' '?c:'.').join('')).join('');
const apply=(b,m)=>{const nb=b.map(r=>r.slice());const f=m&127,t=m>>7;nb[(t/9)|0][t%9]=nb[(f/9)|0][f%9];nb[(f/9)|0][f%9]='';return nb;};
const lines=[];const MAXD=+process.argv[2]||6;
let N=0;
for(const plies of [0,0,6,12,20,30,40,60,80,110]){for(let rep=0;rep<(plies==0?1:3);rep++){
 let b=INIT.map(r=>r.slice()),red=true,ok=true;
 for(let p=0;p<plies;p++){const l=NE.legalList(b,red);if(!l.length){ok=false;break;}b=apply(b,l[Math.floor(rnd()*l.length)]);red=!red;}
 if(!ok)continue;const l=NE.legalList(b,red);if(l.length<2)continue;
 __mh(plies);
 NE.ttClear();NE.clear();NE.setFlags({nd:0});
 const all=l.map(m=>{const f=m&127,t=m>>7;return [(f/9)|0,f%9,(t/9)|0,t%9]});
 const r=NE.root(b,red,all,{},MAXD,1e9);
 const mp=r.mv[0]*9+r.mv[1]|((r.mv[2]*9+r.mv[3])<<7);
 lines.push([toS(b),red?1:0,plies,MAXD,mp,r.d,r.sc,r.nodes,NE.evalPos(b,red,undefined)].join(' '));N++;}}
fs.writeFileSync('ref.txt',lines.join('\n')+'\n');console.log('positions',N);

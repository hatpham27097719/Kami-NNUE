global._REPON=false;global._REPN=0;global._RH=new Int32Array(1100);global._RH2=new Int32Array(1100);global._RCH=new Uint8Array(1100);global._RCP=new Uint8Array(1100);
global.document={getElementById:()=>({style:{},textContent:'',addEventListener(){}}),addEventListener(){},currentScript:null};
global.window=global;global.localStorage={getItem:()=>null,setItem(){}};
const fs=require('fs');let code=fs.readFileSync('eng.js','utf8');code+="\n;globalThis.NE=NE;globalThis.INIT=INIT;globalThis.__mh=n=>{moveHistory=new Array(n)};";(0,eval)(code);
const toS=b=>b.map(r=>r.map(c=>c&&c!==' '?c:'.').join('')).join('');
const apply=(b,m)=>{const nb=b.map(r=>r.slice());const f=m&127,t=m>>7;nb[(t/9)|0][t%9]=nb[(f/9)|0][f%9];nb[(f/9)|0][f%9]='';return nb;};
const P=(r1,c1,r2,c2)=>(r1*9+c1)|((r2*9+c2)<<7);
// cac day nuoc di qua di lai (+ vai nuoc dan truoc)
const lines=[];
const seqs=[
 [P(7,1,7,2),P(2,1,2,2),P(7,2,7,1),P(2,2,2,1),P(7,1,7,2),P(2,1,2,2),P(7,2,7,1)],
 [P(9,1,7,2),P(0,1,2,2),P(7,2,9,1),P(2,2,0,1),P(9,1,7,2),P(0,1,2,2)],
 [P(6,0,5,0),P(3,0,4,0),P(9,0,6,0),P(0,0,3,0),P(6,0,9,0),P(3,0,0,0),P(9,0,6,0),P(0,0,3,0),P(6,0,9,0)],
 [P(7,1,7,4),P(2,7,2,4),P(7,4,7,1),P(2,4,2,7),P(7,1,7,4),P(2,7,2,4),P(7,4,7,1),P(2,4,2,7),P(7,1,7,4)]
];
for(const seq of seqs){
 let b=INIT.map(r=>r.slice()),red=true;const hist=[];let ok=true;
 const cur=(cp)=>{const hh=NE.hh(b,red);hist.push([hh[0],hh[1],hh[2],cp?1:0]);};
 cur(false);
 for(let i=0;i<seq.length;i++){const m=seq[i];const l=NE.legalList(b,red);if(!l.includes(m)){ok=false;break;}const cap=!!b[(m>>7)/9|0][(m>>7)%9]&&b[(m>>7)/9|0][(m>>7)%9]!==' ';b=apply(b,m);red=!red;cur(cap);}
 if(!ok){console.log('seq illegal');continue;}
 const n=hist.length-1;const l=NE.legalList(b,red);if(l.length<2)continue;
 __mh(n);
 for(let j=0;j<=n;j++){_RH[j]=hist[j][0];_RH2[j]=hist[j][1];_RCH[j]=hist[j][2];_RCP[j]=hist[j][3];}
 _REPN=n;_REPON=true;
 NE.ttClear();NE.clear();NE.setFlags({nd:0});
 const all=l.map(m=>{const f=m&127,t=m>>7;return [(f/9)|0,f%9,(t/9)|0,t%9]});
 const r=NE.root(b,red,all,{},8,1e9);
 const mp=r.mv[0]*9+r.mv[1]|((r.mv[2]*9+r.mv[3])<<7);
 _REPON=false;
 lines.push([toS(b),red?1:0,n,8,mp,r.d,r.sc,r.nodes,0,n,...hist.map(h=>h.join(','))].join(' '));
}
fs.writeFileSync('ref_rep.txt',lines.join('\n')+'\n');console.log('rep positions',lines.length);

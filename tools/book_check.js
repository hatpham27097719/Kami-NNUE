// Tao du lieu kiem tra cho kami_book: node book_check.js <thu muc co ct_book1..4.js> <thu muc ra>
const IN=process.argv[2],OUT=process.argv[3];require('fs').mkdirSync(OUT,{recursive:true});
const vm=require('vm'),fs=require('fs');
const ctx={console,setTimeout,Date,Math,JSON};ctx.window=ctx;ctx.BKEVICT=false;vm.createContext(ctx);
for(const f of [1,2,3,4])vm.runInContext(fs.readFileSync(IN+'/ct_book'+f+'.js','utf8'),ctx);
vm.runInContext("for(var k=1;k<=4;k++)bkEnsure(k*10-1,'');",ctx);
const BP=vm.runInContext('BP',ctx);
let n=0;for(let k=1;k<=4;k++)n+=Object.keys(BP[k]||{}).length;console.log('JS keys',n,[1,2,3,4].map(k=>BP[k]?Object.keys(BP[k]).length:0));
const A='ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_';
const get=vm.runInContext('bkGet',ctx);
let rng=7;function r(){rng=(rng*1103515245+12345)&0x7fffffff;return rng;}
const out=[];let samp=0;
for(let k=1;k<=4;k++){const keys=Object.keys(BP[k]);for(let i=0;i<keys.length;i++){const key=keys[i];const d=key.length/3;
  if(d<=4||i%25===0||r()%97===0){out.push(key);}
}}
// mirrored and mutated queries
const base=out.slice();
for(const key of base){ if(r()%3===0){ let m='';for(let j=0;j<key.length;j+=3){const c=key.substr(j,3);m+=vm.runInContext('(function(c){var n=(A.indexOf(c[0])<<12)|(A.indexOf(c[1])<<6)|A.indexOf(c[2]),s=Math.floor(n/90),t=n%90,mm=(Math.floor(s/9)*9+8-s%9)*90+Math.floor(t/9)*9+8-t%9;return A[(mm>>12)&63]+A[(mm>>6)&63]+A[mm&63];})',Object.assign(ctx,{A}))(c);} out.push(m);}
  if(r()%5===0){const j=(r()%(key.length/3))*3;const c=A[r()%64]+A[r()%64]+A[r()%64];out.push(key.slice(0,j)+c+key.slice(j+3));}}
out.push('');
const lines=[];let und=0;for(const key of out){const v=get(key);if(v===undefined){und++;lines.push(key+'\t\x01');}else lines.push(key+'\t'+v);}
fs.writeFileSync(OUT+'/expect.txt',lines.join('\n')+'\n');console.log('queries',lines.length,'undefined',und);
// raw shard strings
for(let k=1;k<=4;k++){const t=fs.readFileSync(IN+'/ct_book'+k+'.js','utf8');const pat="BKD["+k+"]='";const a=t.indexOf(pat)+pat.length;const b=t.indexOf("'",a);fs.writeFileSync(OUT+'/shard'+k+'.txt',t.slice(a,b));console.log('shard',k,b-a);}

const CT=require('/home/claude/work/v24_ctlib.js');const fs=require('fs');
const t=fs.readFileSync('/tmp/samples.txt','utf8');
const gs=t.split(/^\s*(?:\.{3,}|\u2026)\s*$/m).map(x=>x.trim()).filter(Boolean);
for(const g of gs){let fr=CT.detectFirst(g);if(fr===null)fr=true;const r=CT.playGame(g,fr),res=CT.detectResult(g);
 let rr=0,dr=0;if(res){let w;if(res==='D')w=0;else if(res==='R')w=1;else if(res==='B')w=-1;else if(res==='F')w=fr?1:-1;else w=fr?-1:1;rr=w;dr=w===0?1:0;}
 console.log([fr?1:0,r.error?1:0,rr,dr,r.moves.length].join(' ')+':'+r.moves.map(m=>' '+((m.mv[0]*9+m.mv[1])|((m.mv[2]*9+m.mv[3])<<7))).join(''));}

// sinh van mau nhieu ky hieu tu CT (Book_Tool) de doi chieu voi gamefmt.h
const CT=require(process.argv[2]);let seed=12345;const rnd=()=>{seed=(seed*1103515245+12345)&0x7fffffff;return seed/0x7fffffff;};
const out=[];
const PV={'Xe':'X','Mã':'M','Pháo':'P','Tốt':'C','Tượng':'T','Sĩ':'S','Tướng':'Tg'};
function compact(vn){const t=vn.split(' ');let pc=PV[t[0]];let i=1,pre='',file='';if(['trước','giữa','sau'].includes(t[1])){pre={'trước':'t','giữa':'g','sau':'s'}[t[1]];i=2;}
 file=t[i++];const v={'tiến':'.','bình':'-','thoái':'/'}[t[i++]];const a=t[i];return pc+pre+(pre?'':file)+v+a;}
function game(n){const bd=CT.newBoard();let red=true;const L=[];
 for(let i=0;i<n;i++){const lm=CT.legalMoves(bd,red);if(!lm.length)break;const m=lm[Math.floor(rnd()*lm.length)];L.push({vn:CT.fmtMove(bd,m),m:m.slice(),red});CT.applyMove(bd,m);red=!red;}return L;}
function bdPiece(bd,m){return bd[m[0]][m[1]];}
const CNP={R:'車',N:'馬',B:'象',A:'士',K:'將',C:'炮',P:'兵'},CNN='_一二三四五六七八九',CNR={R:'車',N:'馬',B:'相',A:'仕',K:'帥',C:'炮',P:'兵'};
function game2(n){const bd=CT.newBoard();let red=true;const L=[];
 for(let i=0;i<n;i++){const lm=CT.legalMoves(bd,red);if(!lm.length)break;const m=lm[Math.floor(rnd()*lm.length)];const ch=bd[m[0]][m[1]],t=ch.toUpperCase(),cap=bd[m[2]][m[3]]!==' ';L.push({vn:CT.fmtMove(bd,m),m:m.slice(),red,t,cap});CT.applyMove(bd,m);red=!red;}return L;}
function site(vn,red,t){const w=vn.split(' ');let i=1,pre=null;if(['trước','giữa','sau'].includes(w[1])){pre=w[1];i=2;}const file=w[i++],v=w[i++],a=w[i];
 const pc={R:'R',N:'H',B:'E',A:'A',K:'K',C:'C',P:'P'}[t];const L=red?pc:pc.toLowerCase();const vc={'tiến':'+','bình':'.','thoái':'-'}[v];
 if(pre){const pp={'trước':'+','sau':'-','giữa':'.'}[pre];if(t==='P')return L+pp+'1'+vc+a;if(pre==='giữa')return null;return L+pp+vc+a;}
 return L+file+vc+a;}
function cn(vn,red,t){const w=vn.split(' ');let i=1,pre=null;if(['trước','giữa','sau'].includes(w[1])){pre=w[1];i=2;}const file=+w[i++],v=w[i++],a=+w[i];
 const pcs=(red?CNR:CNP)[t],vc={'tiến':'進','bình':'平','thoái':'退'}[v];
 if(pre){if(pre==='giữa')return null;return {'trước':'前','sau':'後'}[pre]+pcs+vc+CNN[a];}
 return pcs+CNN[file]+vc+CNN[a];}
for(let g=0;g<60;g++){const L=game2(10+Math.floor(rnd()*60));let s='',k=g%3;
 L.forEach((x,i)=>{let t;
  if(k===0){t=x.t+(x.cap?'x':'')+'abcdefghi'[x.m[1]]+'abcdefghi'[x.m[3]]+(10-x.m[2]);t=x.t+'abcdefghi'[x.m[1]]+(x.cap?'x':'')+'abcdefghi'[x.m[3]]+(10-x.m[2]);}
  else if(k===1)t=site(x.vn,x.red,x.t)||'P5.5';else t=cn(x.vn,x.red,x.t)||'兵一進一';
  s+=t+(i%2?'\n':' ');});
 if(g%5===0)s+='\n'+['Đỏ thắng','紅方勝','黑方勝','和棋'][g%4];
 out.push(s.replace(/\\n/g,'\n'));}
const fmts=['vn','vnnum','compact','coord','algsite'];
for(let g=0;g<120;g++){const L=game(10+Math.floor(rnd()*70));const f=g%5;let s='';
 if(g%7===3)s+='Đen đi trước\n';
 L.forEach((x,i)=>{let t;
  if(f===0)t=x.vn;else if(f===1)t=(Math.floor(i/2)+1)+'. '+x.vn;else if(f===2)t=compact(x.vn);
  else if(f===3)t='ABCDEFGHI'[x.m[1]]+(9-x.m[0])+'-'+'ABCDEFGHI'[x.m[3]]+(9-x.m[2]);
  else t=compact(x.vn)+(i%9===0?'+':'');
  s+=(i%2===0&&f!==1?(Math.floor(i/2)+1)+'. ':'')+t+(i%2===0?'  ':'\n');});
 if(g%4===0)s+='\n'+['Đỏ thắng','Đen thắng','1-0','0-1','1/2-1/2','Do thang'][g%6];
 if(g%13===5)s=s.normalize('NFD');
 out.push(s);}
// thu cong: dai so, WXF, Trung, nhieu truong hop mo ho/loi
out.push('1. Ch2e2 Nb10c8\n2. Nb1c3 Rai10\n3. Rai1 Ra9\nRed wins');
out.push('1. C2.5 h8+7\n2. h2+3 r9.8\n3. R1.2 c8.5\nĐỏ thắng');
out.push('1. 炮二平五 馬8進7\n2. 馬二進三 車9平8\n3. 車一平二 炮8平9\n紅方勝');
out.push('1. 炮二平五 馬８進７\n2. 兵七進一 卒7進1\n3. 前炮進三\n黑方勝');
out.push('Pháo 2 bình 5 Mã 8 tiến 7\nMã 2 tiến 3 Xe 9 bình 8\nXe 1 bình 2 Pháo 8 bình 9\nXe 2 tiến 9 Mã 7 thoái 8\nĐỏ thắng');
out.push('Phao 2 binh 5  Ma 8 tien 7\nMa 2 tien 3  Xe 9 binh 8\nTot 7 tien 1 Tot 7 tien 1\nDen thang');
out.push('X1-2 X9.1');out.push('P2-5 M8.7 M2.3 X9-8 X1-2 P8-9 X2.9 M7/8 P5.4 S4.5');out.push('Tg-4 X1.1');
out.push('Xe 2 tiến 1 Xe 8 tiến 1\nMã 2 tiến 3 trước Xe tiến 1');
out.push('1. Pc5 Nb8c6 2. Pc2 Rh8 3. Cgxc7');
out.push('1. H2-E2 H9-G7 2. B1-C3\n1-0');
out.push('...\n');
require('fs').writeFileSync(process.argv[3],out.join('\n...\n'));

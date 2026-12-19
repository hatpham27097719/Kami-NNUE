var _SRC=(typeof document!=='undefined'&&document.currentScript&&document.currentScript.textContent)||'';
var _LR=null,_MC=0,_REPLAY_MODE=false,_REPLAY_BASE_PLY=0;
const COLS=9,ROWS=10;
const RED_LABEL={R:'\u8ECA',N:'\u99AC',B:'\u76F8',A:'\u4ED5',K:'\u5E25',C:'\u70AE',P:'\u5175'};
const BLK_LABEL={r:'\u8ECA',n:'\u99AC',b:'\u8C61',a:'\u58EB',k:'\u5C07',c:'\u70AE',p:'\u5352'};
const RED_VN={R:'Xe',N:'M\u00E3',B:'T\u01B0\u1EE3ng',A:'S\u0129',K:'T\u01B0\u1EDBng',C:'Ph\u00E1o',P:'T\u1ED1t'};
const BLK_VN={r:'Xe',n:'M\u00E3',b:'T\u01B0\u1EE3ng',a:'S\u0129',k:'T\u01B0\u1EDBng',c:'Ph\u00E1o',p:'T\u1ED1t'};
function label(pc){if(!pc||pc===' ')return'';return pc===pc.toUpperCase()?RED_LABEL[pc]||pc:BLK_LABEL[pc]||pc;}
function vnName(pc){if(!pc||pc===' ')return'';return pc===pc.toUpperCase()?RED_VN[pc]||pc:BLK_VN[pc]||pc;}
function isRed(pc){return!!pc&&pc!==' '&&pc<'a';}
function isBlk(pc){return!!pc&&pc!==' '&&pc>='a';}
function empty(pc){return !pc||pc===' ';}
function same(a,b){return(isRed(a)&&isRed(b))||(isBlk(a)&&isBlk(b));}
function clone(b){return b.map(r=>[...r]);}
function colName(c,red){return red?(9-c):(c+1);}
function moveNotation(pc,sr,sc,nr,nc,b){const red=isRed(pc),t=pc.toUpperCase(),bd=b||board;let ab=t==='K'?'Tg':t==='A'?'S':t==='B'?'T':t==='R'?'X':t==='C'?'P':t==='N'?'M':t==='P'?'B':t;let prefix=ab;let same=[];if(bd&&bd[sr]&&bd[sr][sc]===pc){for(let r=0;r<10;r++)for(let c=0;c<9;c++)if(bd[r][c]===pc&&c===sc)same.push([r,c]);}if(same.length>1){same.sort((a,z)=>red?(a[0]-z[0]):(z[0]-a[0]));const idx=same.findIndex(v=>v[0]===sr&&v[1]===sc);if(t==='P'){prefix='B'+(same.length===3?(idx===0?'t':idx===1?'g':'s'):(idx===0?'t':'s'));}else{prefix=ab+(idx===0?'t':'s');}}const fromCol=colName(sc,red);const dir=red?(nr<sr?'.':nr>sr?'/':'-'):(nr>sr?'.':nr<sr?'/':'-');let toVal;if(nr===sr)toVal=colName(nc,red);else if(t==='N'||t==='B'||t==='A')toVal=colName(nc,red);else toVal=Math.abs(nr-sr);return prefix+(same.length>1?'':fromCol)+dir+toVal;}
function moveNotationLegacy(pc,sr,sc,nr,nc,b){const red=isRed(pc),t=pc.toUpperCase(),bd=b||board,side=red?'Đỏ':'Đen',name=vnName(pc);let from=String(colName(sc,red));const same=[];for(let r=0;r<10;r++)if(bd[r]&&bd[r][sc]===pc)same.push(r);if(same.length>1&&same.indexOf(sr)>=0){same.sort((a,z)=>red?(a-z):(z-a));const idx=same.indexOf(sr),n=same.length;from=(t==='P'&&n===3)?(idx===0?'trước':idx===1?'giữa':'sau'):(idx===0?'trước':idx===n-1?'sau':String(idx+1));}const dir=red?(nr<sr?'tiến':nr>sr?'thoái':'bình'):(nr>sr?'tiến':nr<sr?'thoái':'bình');const toVal=(nr===sr||t==='N'||t==='B'||t==='A')?colName(nc,red):Math.abs(nr-sr);return side+': '+name+' '+from+' '+dir+' '+toVal;}
function moveNotationHtml(pc,sr,sc,nr,nc,b){return '<span class="'+(isRed(pc)?'move-red':'move-black')+'">'+moveNotation(pc,sr,sc,nr,nc,b)+'</span>';}
function moveTextWithCapture(pc,sr,sc,nr,nc,cap,b){return moveNotationHtml(pc,sr,sc,nr,nc,b)+(cap&&!empty(cap)?'<span class="move-sep"> (ăn '+vnName(cap)+')</span>':'');}
let audioCtx=null,compressor=null;
function getACtx(){if(!audioCtx)try{audioCtx=new(window.AudioContext||window.webkitAudioContext)();compressor=audioCtx.createDynamicsCompressor();compressor.threshold.value=-6;compressor.knee.value=3;compressor.ratio.value=20;compressor.attack.value=0;compressor.release.value=0.1;compressor.connect(audioCtx.destination);}catch(e){return null;}return audioCtx;}
function playSound(type){try{const ctx=getACtx();if(!ctx)return;const now=ctx.currentTime;
if(type==='move'){const o=ctx.createOscillator(),g=ctx.createGain();o.connect(g);g.connect(compressor);o.frequency.setValueAtTime(520,now);o.frequency.exponentialRampToValueAtTime(300,now+0.12);g.gain.setValueAtTime(1.0,now);g.gain.exponentialRampToValueAtTime(0.001,now+0.14);o.start(now);o.stop(now+0.14);}
else if(type==='cap'){const o=ctx.createOscillator(),g=ctx.createGain();o.type='sawtooth';o.connect(g);g.connect(compressor);o.frequency.setValueAtTime(200,now);o.frequency.exponentialRampToValueAtTime(80,now+0.25);g.gain.setValueAtTime(1.0,now);g.gain.exponentialRampToValueAtTime(0.001,now+0.25);o.start(now);o.stop(now+0.25);}
else if(type==='chk'){const o=ctx.createOscillator(),g=ctx.createGain();o.connect(g);g.connect(compressor);o.frequency.setValueAtTime(900,now);o.frequency.setValueAtTime(650,now+0.08);o.frequency.setValueAtTime(900,now+0.18);g.gain.setValueAtTime(1.0,now);g.gain.exponentialRampToValueAtTime(0.001,now+0.38);o.start(now);o.stop(now+0.38);}
else if(type==='win'){[523,659,784,1047].forEach((f,i)=>{const o=ctx.createOscillator(),g=ctx.createGain();o.connect(g);g.connect(compressor);o.frequency.value=f;g.gain.setValueAtTime(1.0,now+i*0.13);g.gain.exponentialRampToValueAtTime(0.001,now+i*0.13+0.25);o.start(now+i*0.13);o.stop(now+i*0.13+0.25);});}
else if(type==='lose'){const o=ctx.createOscillator(),g=ctx.createGain();o.connect(g);g.connect(compressor);o.frequency.setValueAtTime(380,now);o.frequency.exponentialRampToValueAtTime(140,now+0.5);g.gain.setValueAtTime(1.0,now);g.gain.exponentialRampToValueAtTime(0.001,now+0.5);o.start(now);o.stop(now+0.5);}}
catch(e){}}
function rawMoves(board,row,col,co){const pc=board[row][col];if(!pc||pc===' ')return[];const red=pc<'a',mv=[],t=PUP[pc];let r,c,p,i;
if(t==='R'){const bd=board[row];for(c=col+1;c<COLS;c++){p=bd[c];if(p&&p!==' '){if((p<'a')!==red)mv.push([row,c]);break;}if(!co)mv.push([row,c]);}for(c=col-1;c>=0;c--){p=bd[c];if(p&&p!==' '){if((p<'a')!==red)mv.push([row,c]);break;}if(!co)mv.push([row,c]);}for(r=row+1;r<ROWS;r++){p=board[r][col];if(p&&p!==' '){if((p<'a')!==red)mv.push([r,col]);break;}if(!co)mv.push([r,col]);}for(r=row-1;r>=0;r--){p=board[r][col];if(p&&p!==' '){if((p<'a')!==red)mv.push([r,col]);break;}if(!co)mv.push([r,col]);}}
else if(t==='N'){for(i=0;i<8;i++){const q=_RN[i],nr=row+q[0],nc=col+q[1];if(nr<0||nr>=ROWS||nc<0||nc>=COLS)continue;p=board[row+q[2]][col+q[3]];if(p&&p!==' ')continue;p=board[nr][nc];if(p&&p!==' '){if((p<'a')===red)continue;}else if(co)continue;mv.push([nr,nc]);}}
else if(t==='B'){for(i=0;i<4;i++){const q=_RB[i],nr=row+q[0],nc=col+q[1];if(nr<0||nr>=ROWS||nc<0||nc>=COLS)continue;if(red?nr<5:nr>4)continue;p=board[row+q[0]/2][col+q[1]/2];if(p&&p!==' ')continue;p=board[nr][nc];if(p&&p!==' '){if((p<'a')===red)continue;}else if(co)continue;mv.push([nr,nc]);}}
else if(t==='A'||t==='K'){const L=t==='A'?_RA:_RK;for(i=0;i<4;i++){const q=L[i],nr=row+q[0],nc=col+q[1];if(nr<0||nr>=ROWS||nc<0||nc>=COLS)continue;if(red?(nr<7||nc<3||nc>5):(nr>2||nc<3||nc>5))continue;p=board[nr][nc];if(p&&p!==' '){if((p<'a')===red)continue;}else if(co)continue;mv.push([nr,nc]);}}
else if(t==='C'){for(i=0;i<4;i++){const dr=_CD[i][0],dc=_CD[i][1];let jumped=false;r=row+dr;c=col+dc;while(r>=0&&r<ROWS&&c>=0&&c<COLS){p=board[r][c];if(!jumped){if(p&&p!==' ')jumped=true;else if(!co)mv.push([r,c]);}else if(p&&p!==' '){if((p<'a')!==red)mv.push([r,c]);break;}r+=dr;c+=dc;}}}
else if(t==='P'){if(red){_padd(board,mv,row-1,col,red,co);if(row<=4){_padd(board,mv,row,col-1,red,co);_padd(board,mv,row,col+1,red,co);}}else{_padd(board,mv,row+1,col,red,co);if(row>=5){_padd(board,mv,row,col-1,red,co);_padd(board,mv,row,col+1,red,co);}}}
return mv;}
function _padd(board,mv,r,c,red,co){if(r<0||r>=ROWS||c<0||c>=COLS)return;const p=board[r][c];if(p&&p!==' '){if((p<'a')===red)return;}else if(co)return;mv.push([r,c]);}
function countMoves(board,row,col){const pc=board[row][col];if(!pc||pc===' ')return 0;const t=PUP[pc],red=pc<'a';let n=0,r,c,p,i;
if(t==='R'){const bd=board[row];for(c=col+1;c<COLS;c++){p=bd[c];if(p&&p!==' '){if((p<'a')!==red)n++;break;}n++;}for(c=col-1;c>=0;c--){p=bd[c];if(p&&p!==' '){if((p<'a')!==red)n++;break;}n++;}for(r=row+1;r<ROWS;r++){p=board[r][col];if(p&&p!==' '){if((p<'a')!==red)n++;break;}n++;}for(r=row-1;r>=0;r--){p=board[r][col];if(p&&p!==' '){if((p<'a')!==red)n++;break;}n++;}return n;}
if(t==='N'){for(i=0;i<8;i++){const q=_RN[i],nr=row+q[0],nc=col+q[1];if(nr<0||nr>=ROWS||nc<0||nc>=COLS)continue;p=board[row+q[2]][col+q[3]];if(p&&p!==' ')continue;p=board[nr][nc];if(p&&p!==' '&&(p<'a')===red)continue;n++;}return n;}
if(t==='C'){for(i=0;i<4;i++){const dr=_CD[i][0],dc=_CD[i][1];let jumped=false;r=row+dr;c=col+dc;while(r>=0&&r<ROWS&&c>=0&&c<COLS){p=board[r][c];if(!jumped){if(p&&p!==' ')jumped=true;else n++;}else if(p&&p!==' '){if((p<'a')!==red)n++;break;}r+=dr;c+=dc;}}return n;}
return rawMoves(board,row,col).length;}
const _RN=[[-2,-1,-1,0],[-2,1,-1,0],[-1,-2,0,-1],[-1,2,0,1],[1,-2,0,-1],[1,2,0,1],[2,-1,1,0],[2,1,1,0]],_RB=[[-2,-2],[-2,2],[2,-2],[2,2]],_RA=[[-1,-1],[-1,1],[1,-1],[1,1]],_RK=[[-1,0],[1,0],[0,-1],[0,1]],_CD=[[0,1],[0,-1],[1,0],[-1,0]];
function findKing(board,red){for(let r=0;r<ROWS;r++)for(let c=0;c<COLS;c++){const pc=board[r][c];if(red&&pc==='K')return[r,c];if(!red&&pc==='k')return[r,c];}return null;}
const _KN=[[-2,-1],[-2,1],[2,-1],[2,1],[-1,-2],[-1,2],[1,-2],[1,2]];
function inCheck(board,red){
const K=red?'K':'k';let kr=-1,kc=-1;const r0=red?7:0,r1=red?9:2;
for(let r=r0;r<=r1&&kr<0;r++){const row=board[r];for(let c=3;c<=5;c++)if(row[c]===K){kr=r;kc=c;break;}}
if(kr<0)return true;
const eR=red?'r':'R',eN=red?'n':'N',eC=red?'c':'C',eP=red?'p':'P',eK=red?'k':'K';
for(let d=0;d<4;d++){const dr=d===0?1:d===1?-1:0,dc=d===2?1:d===3?-1:0;let r=kr+dr,c=kc+dc,screen=false;
while(r>=0&&r<10&&c>=0&&c<9){const p=board[r][c];
if(p&&p!==' '){if(!screen){if(p===eR||(dc===0&&p===eK))return true;screen=true;}else{if(p===eC)return true;break;}}
r+=dr;c+=dc;}}
for(let i=0;i<8;i++){const a=_KN[i][0],b=_KN[i][1],hr=kr+a,hc=kc+b;if(hr<0||hr>9||hc<0||hc>8)continue;if(board[hr][hc]!==eN)continue;
const tall=(a===2||a===-2),lr=tall?hr-a/2:hr,lc=tall?hc:hc-b/2;const lg=board[lr][lc];if(!lg||lg===' ')return true;}
const pr=red?kr-1:kr+1;if(pr>=0&&pr<10&&board[pr][kc]===eP)return true;
if(kc>0&&board[kr][kc-1]===eP)return true;if(kc<8&&board[kr][kc+1]===eP)return true;
return false;}
function legalMoves(board,row,col){const pc=board[row][col];if(empty(pc))return[];const red=isRed(pc),res=[];for(const m of rawMoves(board,row,col)){const nr=m[0],nc=m[1],cap=board[nr][nc];board[nr][nc]=pc;board[row][col]=' ';const bad=inCheck(board,red);board[row][col]=pc;board[nr][nc]=cap;if(!bad)res.push(m);}return res;}
function hasAny(board,red){for(let r=0;r<ROWS;r++)for(let c=0;c<COLS;c++){const pc=board[r][c];if(empty(pc)||isRed(pc)!==red)continue;if(legalMoves(board,r,c).length>0)return true;}return false;}
const INIT=[['r','n','b','a','k','a','b','n','r'],[' ',' ',' ',' ',' ',' ',' ',' ',' '],[' ','c',' ',' ',' ',' ',' ','c',' '],['p',' ','p',' ','p',' ','p',' ','p'],[' ',' ',' ',' ',' ',' ',' ',' ',' '],[' ',' ',' ',' ',' ',' ',' ',' ',' '],['P',' ','P',' ','P',' ','P',' ','P'],[' ','C',' ',' ',' ',' ',' ','C',' '],[' ',' ',' ',' ',' ',' ',' ',' ',' '],['R','N','B','A','K','A','B','N','R']];
const VALE={R:650,r:650,N:290,n:290,B:120,b:120,A:120,a:120,K:10000,k:10000,C:250,c:250,P:100,p:100};
const VAL={R:600,r:600,N:270,n:270,B:120,b:120,A:120,a:120,K:10000,k:10000,C:285,c:285,P:60,p:60};
function mvvLva(atk,vic){return(VAL[vic]||0)*10-(VAL[atk]||0);}
const POS_R=[[14,14,12,18,16,18,12,14,14],[16,20,18,24,26,24,18,20,16],[12,12,12,18,18,18,12,12,12],[12,18,16,22,22,22,16,18,12],[12,14,12,18,18,18,12,14,12],[12,16,14,20,20,20,14,16,12],[6,10,8,14,14,14,8,10,6],[4,8,6,14,12,14,6,8,4],[8,4,8,16,8,16,8,4,8],[-2,10,6,14,12,14,6,10,-2]];
const POS_N=[[4,8,16,12,4,12,16,8,4],[4,10,28,16,8,16,28,10,4],[12,14,16,20,18,20,16,14,12],[8,24,18,24,20,24,18,24,8],[6,16,14,18,16,18,14,16,6],[4,12,16,14,12,14,16,12,4],[2,6,8,6,10,6,8,6,2],[4,2,8,8,4,8,8,2,4],[0,2,4,4,-2,4,4,2,0],[0,-4,0,0,0,0,0,-4,0]];
const POS_C=[[6,4,0,-10,-12,-10,0,4,6],[2,2,0,-4,-14,-4,0,2,2],[2,2,0,-10,-8,-10,0,2,2],[0,0,-2,4,10,4,-2,0,0],[0,0,0,2,8,2,0,0,0],[-2,0,4,2,6,2,4,0,-2],[0,0,0,2,4,2,0,0,0],[4,0,8,6,10,6,8,0,4],[0,2,4,6,6,6,4,2,0],[0,0,2,6,6,6,2,0,0]];
const POS_P=[[0,3,6,9,12,9,6,3,0],[18,36,56,80,120,80,56,36,18],[14,26,42,60,80,60,42,26,14],[10,20,30,34,40,34,30,20,10],[6,12,18,18,20,18,18,12,6],[0,0,8,0,8,0,8,0,0],[-4,0,-2,0,4,0,-2,0,-4],[-6,0,0,0,0,0,0,0,-6],[0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0]];
const POS_A=[[0,0,0,20,0,20,0,0,0],[0,0,0,0,23,0,0,0,0],[0,0,0,20,0,20,0,0,0],[0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0],[0,0,0,20,0,20,0,0,0],[0,0,0,0,23,0,0,0,0],[0,0,0,20,0,20,0,0,0]];
const POS_B=[[0,0,20,0,0,0,20,0,0],[0,0,0,0,0,0,0,0,0],[18,0,0,0,23,0,0,0,18],[0,0,0,0,0,0,0,0,0],[0,0,20,0,0,0,20,0,0],[0,0,20,0,0,0,20,0,0],[0,0,0,0,0,0,0,0,0],[18,0,0,0,23,0,0,0,18],[0,0,0,0,0,0,0,0,0],[0,0,20,0,0,0,20,0,0]];
const POS_K=[[0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0],[0,0,0,5,10,5,0,0,0],[0,0,0,10,15,10,0,0,0],[0,0,0,5,10,5,0,0,0]];
const TABLES={R:POS_R,N:POS_N,C:POS_C,P:POS_P,A:POS_A,B:POS_B,K:POS_K};
let board,selected,legal,redTurn,gHist=[],gameOver=false,aiThinking=false,lastMove=null,hintMove=null,nextRedFirst=true;
let aiTimer=null;
let posHist={};
function phAdd(h){posHist[h]=(posHist[h]||0)+1;}
function phDec(h){if(posHist[h]>1)posHist[h]--;else delete posHist[h];}
function isRepPos(sr,sc,nr,nc,rt){const nb=clone(board);nb[nr][nc]=board[sr][sc];nb[sr][sc]=' ';const h=zbH(nb,!rt)+'_'+zbH2(nb,!rt);return(posHist[h]||0)>=3;}
function repAllBlocked(red){for(let r=0;r<10;r++)for(let c=0;c<9;c++){const p=board[r][c];if(!p||p===' '||isRed(p)!==red)continue;for(const[nr,nc]of legalMoves(board,r,c)){if(!isRepPos(r,c,nr,nc,red))return false;}}return true;}
function isRepBlocked(red,sr,sc,nr,nc){if(!isRepPos(sr,sc,nr,nc,red))return false;if(inCheck(board,red))return false;if(repAllBlocked(red))return false;return true;}
let redChkHist=[],blkChkHist=[];
function getCheckKey(red,sr,sc,nr,nc){const nb=clone(board);nb[nr][nc]=board[sr][sc];nb[sr][sc]=' ';if(!inCheck(nb,!red))return null;return board[sr][sc]+':'+sr+':'+sc+':'+nr+':'+nc;}
function isCheckBanned(red,sr,sc,nr,nc){const ck=getCheckKey(red,sr,sc,nr,nc);if(!ck)return false;const hist=red?redChkHist:blkChkHist;return hist.includes(ck);}
function filterNoConsecCheck(moves,red){const hist=red?redChkHist:blkChkHist;if(!hist.length)return moves;const f=moves.filter(([sr,sc,nr,nc])=>!isCheckBanned(red,sr,sc,nr,nc));return f.length?f:moves;}
let moveHistory=[];
let chaseHist=[];
function chaseTargets(bd,red,ar,ac){const pc=bd[ar][ac];if(!pc||pc===' '||isRed(pc)!==red)return[];const out=[];for(const[nr,nc]of rawMoves(bd,ar,ac)){const tg=bd[nr][nc];if(tg&&tg!==' '&&isRed(tg)!==red&&tg.toLowerCase()!=='k')out.push([nr,nc,tg.toUpperCase()]);}return out;}
function squareAttacked(bd,red,r,c){const enemy=!red;for(let ar=0;ar<10;ar++)for(let ac=0;ac<9;ac++){const pc=bd[ar][ac];if(!pc||pc===' '||isRed(pc)!==enemy)continue;for(const[nr,nc]of rawMoves(bd,ar,ac)){if(nr===r&&nc===c)return true;}}return false;}
function chaseKeys(bd,red,sr,sc,nr,nc){const pc=bd[nr][nc];if(!pc||pc===' ')return[];const tg=chaseTargets(bd,red,nr,nc);if(!tg.length)return[];const a=sr*9+sc,b=nr*9+nc,lo=Math.min(a,b),hi=Math.max(a,b),out=[];for(const x of tg)out.push(red+'|'+pc.toUpperCase()+'|'+x[2]+'|'+x[0]+'-'+x[1]+'|'+lo+'-'+hi);return out;}
function isChaseBanned(red,sr,sc,nr,nc){if(squareAttacked(board,red,sr,sc))return false;const nb=clone(board),pc=nb[sr][sc];nb[nr][nc]=pc;nb[sr][sc]=' ';const keys=chaseKeys(nb,red,sr,sc,nr,nc);if(!keys.length)return false;for(const ck of keys){let n=0;for(let i=chaseHist.length-1;i>=0&&i>=chaseHist.length-16;i--){if(chaseHist[i]===ck)n++;}if(n>=2)return true;}return false;}
function recordChase(red,sr,sc,nr,nc){const keys=chaseKeys(board,red,sr,sc,nr,nc);for(const ck of keys){chaseHist.push(ck);if(chaseHist.length>32)chaseHist.shift();}}
const _zrn=s=>{s|=0;s=Math.imul(s^(s>>>16),0x45d9f3b);s=Math.imul(s^(s>>>16),0x45d9f3b);return(s^(s>>>16))>>>0;};
const ZK=(()=>{const t={};let sd=0xbeefc0de;for(const p of'RNBAKCPrnbakcp'){t[p]=[];for(let i=0;i<90;i++){sd=_zrn(sd+p.charCodeAt(0)*127+i);t[p].push(sd);}}return t;})();
const ZK2=(()=>{const t={};let sd=0x9e3779b1;for(const p of'RNBAKCPrnbakcp'){t[p]=[];for(let i=0;i<90;i++){sd=_zrn(sd+p.charCodeAt(0)*911+i*7+17);t[p].push(sd);}}return t;})();
const ZST=0xdeadbeef;function zbH(b,rt){let h=rt?ZST:0;for(let r=0;r<10;r++)for(let c=0;c<9;c++){const p=b[r][c];if(p&&p!==' ')h^=ZK[p][r*9+c];}return h>>>0;}
const ZST2=0x1234abcd;function zbH2(b,rt){let h=rt?ZST2:0;for(let r=0;r<10;r++)for(let c=0;c<9;c++){const p=b[r][c];if(p&&p!==' ')h^=ZK2[p][r*9+c];}return h>>>0;}
let _zH2=0;function zbHH(b,rt){let h=rt?ZST:0,g=rt?ZST2:0;for(let r=0;r<10;r++){const row=b[r];for(let c=0;c<9;c++){const p=row[c];if(p&&p!==' '){const i=r*9+c;h^=ZK[p][i];g^=ZK2[p][i];}}}_zH2=g>>>0;return h>>>0;}
let aiDepth=10,difficultyLevel=1;
const PUP={R:'R',N:'N',B:'B',A:'A',K:'K',C:'C',P:'P',r:'R',n:'N',b:'B',a:'A',k:'K',c:'C',p:'P'};
function pieceAtHome(board,red,t,r,c){const pc=board[r][c];if(!pc||pc===' ')return false;return isRed(pc)===red&&pc.toUpperCase()===t;}
const PSTP=(()=>{const o={};for(const pc of 'RNBAKCPrnbakcp'){const red=pc<'a',tbl=TABLES[PUP[pc]],a=new Array(90);for(let r=0;r<10;r++)for(let c=0;c<9;c++){const tr=red?r:9-r;a[r*9+c]=tbl?(tbl[tr]||[])[c]||0:0;}o[pc]=a;}return o;})();
const EVE={},EVD={};for(const pc of 'RNBAKCPrnbakcp'){EVE[pc]=VALE[pc]||0;EVD[pc]=(VAL[pc]||0)-(VALE[pc]||0);}
const _PT=new Uint8Array(128),_EVE=new Float64Array(128),_EVD=new Float64Array(128),_PST=new Float64Array(128*90),_E2K=new Uint8Array(96),_E2R=new Uint8Array(96),_E2C=new Uint8Array(96);
(function(){const T={R:1,N:2,B:3,A:4,K:5,C:6,P:7};for(const pc of 'RNBAKCPrnbakcp'){const k=pc.charCodeAt(0);_PT[k]=T[PUP[pc]];_EVE[k]=EVE[pc];_EVD[k]=EVD[pc];const a=PSTP[pc];for(let i=0;i<90;i++)_PST[k*90+i]=a[i];}})();
var NE=(function(){
const MV=49000,INF=50000,MS=160,MAXP=100,MAXSPLY=64;
const NXT=new Int8Array(360).fill(-1);
const KNT=new Int16Array(1440),KNC=new Uint8Array(90),RKN=new Int16Array(1440),RKC=new Uint8Array(90);
const BIT=[new Int16Array(720),new Int16Array(720)],BIC=[new Uint8Array(90),new Uint8Array(90)];
const ADT=[new Int16Array(360),new Int16Array(360)],ADC=[new Uint8Array(90),new Uint8Array(90)];
const KGT=[new Int16Array(360),new Int16Array(360)],KGC=[new Uint8Array(90),new Uint8Array(90)];
const PWT=[new Int16Array(270),new Int16Array(270)],PWC=[new Uint8Array(90),new Uint8Array(90)];
const CEN=new Int8Array(90);
(function(){
for(let r=0;r<10;r++)for(let c=0;c<9;c++){const s=r*9+c;
NXT[s*4]=c<8?s+1:-1;NXT[s*4+1]=c>0?s-1:-1;NXT[s*4+2]=r<9?s+9:-1;NXT[s*4+3]=r>0?s-9:-1;
let n=0;
for(let i=0;i<8;i++){const q=_RN[i],nr=r+q[0],nc=c+q[1];if(nr<0||nr>9||nc<0||nc>8)continue;KNT[s*16+n*2]=nr*9+nc;KNT[s*16+n*2+1]=(r+q[2])*9+(c+q[3]);n++;}KNC[s]=n;
n=0;
for(let i=0;i<8;i++){const a=_KN[i][0],b=_KN[i][1],hr=r+a,hc=c+b;if(hr<0||hr>9||hc<0||hc>8)continue;const tall=(a===2||a===-2),lr=tall?hr-a/2:hr,lc=tall?hc:hc-b/2;RKN[s*16+n*2]=hr*9+hc;RKN[s*16+n*2+1]=lr*9+lc;n++;}RKC[s]=n;
for(let sd=0;sd<2;sd++){
let nb=0;for(let i=0;i<4;i++){const q=_RB[i],nr=r+q[0],nc=c+q[1];if(nr<0||nr>9||nc<0||nc>8)continue;if(sd===0?nr<5:nr>4)continue;BIT[sd][s*8+nb*2]=nr*9+nc;BIT[sd][s*8+nb*2+1]=(r+q[0]/2)*9+(c+q[1]/2);nb++;}BIC[sd][s]=nb;
const r0=sd===0?7:0,r1=sd===0?9:2;
let na=0;for(let i=0;i<4;i++){const q=_RA[i],nr=r+q[0],nc=c+q[1];if(nr<r0||nr>r1||nc<3||nc>5)continue;ADT[sd][s*4+na]=nr*9+nc;na++;}ADC[sd][s]=na;
let nk=0;for(let i=0;i<4;i++){const q=_RK[i],nr=r+q[0],nc=c+q[1];if(nr<r0||nr>r1||nc<3||nc>5)continue;KGT[sd][s*4+nk]=nr*9+nc;nk++;}KGC[sd][s]=nk;
let np=0;
if(sd===0){if(r>=1)PWT[0][s*3+np++]=s-9;if(r<=4){if(c>0)PWT[0][s*3+np++]=s-1;if(c<8)PWT[0][s*3+np++]=s+1;}}
else{if(r<=8)PWT[1][s*3+np++]=s+9;if(r>=5){if(c>0)PWT[1][s*3+np++]=s-1;if(c<8)PWT[1][s*3+np++]=s+1;}}
PWC[sd][s]=np;}
CEN[s]=Math.max(0,6-Math.abs(c-4)-Math.abs(r-4.5));}
})();
const CH='RNBAKCP';
const EVEv=new Float64Array(16),EVDv=new Float64Array(16),PSTv=new Float64Array(16*90),VALN=new Int32Array(8),Z1=new Int32Array(16*90),Z2=new Int32Array(16*90);
const CODE=new Int8Array(128);
(function(){for(let t=1;t<=7;t++){const u=CH[t-1],l=u.toLowerCase();for(let sd=0;sd<2;sd++){const ch=sd?l:u,code=sd*8+t,k=ch.charCodeAt(0);CODE[k]=code;EVEv[code]=_EVE[k];EVDv[code]=_EVD[k];for(let i=0;i<90;i++){PSTv[code*90+i]=_PST[k*90+i];Z1[code*90+i]=ZK[ch][i];Z2[code*90+i]=ZK2[ch][i];}}VALN[t]=VAL[u];}})();
const ZS1=ZST|0,ZS2=ZST2|0;
const PSTD=[4.4,0.2,2.5,2.4,5.1,6.5,3.4,-0.7,2,1,-0.6,2,1.9,7.4,4.2,2,4.8,-1.1,4.2,2.4,5.8,2.8,-0.2,6.2,5.5,3.8,2.6,-2.2,1.8,6,8.8,-3.3,8.2,6.9,3.1,5.6,1.8,1.9,5.2,-0.1,5.7,8,3.5,2.8,2.6,1.8,-4.2,2.3,1.1,4.1,11,5,-3.8,0.8,-2,-1.6,-2.7,-4.2,1.7,6,2,-2.1,1.1,-5.1,-7.1,1,-7,-0.1,8.8,-3,-4.2,-1.3,-4.1,-1.9,-1,-4.1,-1.7,-1.3,-2.7,-11.8,-4.8,-11.8,-8.2,-1.5,1.8,-0.9,2.7,-6.5,2.1,-11.2,-0.4,1.8,1.9,-0.3,-0.6,1.5,2.6,0,0.3,-1,3,2.4,1.2,-2.5,1.2,8.8,6.8,-0.8,4.4,0.9,8.2,4.5,4.9,3.4,5.4,3.3,4.5,-3,2.7,9.9,5.3,-0.7,5.6,8.9,4.1,2,1.1,1.8,6.5,13.7,12,12.9,1,1.2,-1.1,0.7,5.2,9,12.5,1.4,1.4,5.4,0.4,-2,0,-2,1.4,2.1,9.9,2.8,0.1,-1.9,-2.1,-13.5,-3.5,-14.8,2.5,-0.6,3,-11.1,1.9,-18.2,-9.2,-1.8,-9.3,-0.6,-22.3,-10,-9.3,-0.4,-17.2,-2.6,-10,-1,-8.9,-1.2,-2,-2.4,-13.8,-1.8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-52.2,0,0,0,-36.9,0,0,0,0,0,0,0,0,0,0,0,-46.2,0,0,0,-40.4,0,0,0,-52.3,0,0,0,0,0,0,0,0,0,0,0,-37.9,0,0,0,-57.2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-48.4,0,-46.3,0,0,0,0,0,0,0,-45.7,0,0,0,0,0,0,0,-60.4,0,-53.1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,-0.7,8.8,-3.4,0,0,0,0,0,0,-8.8,-4.7,-7.1,0,0,0,0,0,0,6.6,11.7,-2.6,0,0,0,11.7,13.8,3.3,-2.2,1.9,-0.8,1.9,10,17.8,4.9,6.9,0.2,4.7,-1,-0.1,3,5.2,1.7,0.1,8.2,-0.2,-0.3,1.1,0.8,-1.3,4.5,-0.4,2.4,15.7,8.5,-1.4,5.9,-2.2,-3.1,0.1,3.5,6.2,2.3,-1.5,2.8,11.1,-0.7,-1.2,1.6,0.1,2.4,-3.8,2.3,-1.1,10.7,3.3,-2,2.9,0.4,-0.9,-0.9,0.1,-0.1,7.8,3.3,-2.6,-1.7,2.5,13.1,2.2,4.3,17.6,22,10.1,5.8,5.1,10,1.5,-0.5,5.9,-4,12.6,7,2.5,-2.2,-0.7,-0.3,-1.1,-4.5,-2.3,1.7,10.2,-0.8,0.2,0.8,0.4,1.6,-1.9,-4.7,-12.8,-2.5,-2.1,-0.3,-1.3,0.8,6.4,5.8,-3.1,5.4,19.2,13.4,3.3,-2.5,0.9,2.9,9.5,11.1,-0.2,8.1,10.8,5.5,-1.9,3.4,7.9,9.1,7.3,6.4,6,6,7.7,2.6,3.8,4.4,8.3,5.7,20.5,9.1,1.8,11.4,0.6,-10.5,0,-5.6,0,2.8,0,1.9,0,-4.1,6.8,0,16.8,0,22.4,0,-1.8,0,-8.2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],DPT=new Float64Array(16*90);
(function(){for(let t=1;t<=7;t++)for(let sd=0;sd<2;sd++)for(let r=0;r<10;r++)for(let c=0;c<9;c++){const tr=sd?9-r:r;DPT[(sd*8+t)*90+r*9+c]=PSTD[(t-1)*90+tr*9+c];}})();
const B=new Int8Array(90),PL=new Int8Array(32),PI=new Int8Array(90),PN=new Int8Array(2),PCN=new Int8Array(16),kingSq=new Int8Array(2);
let H1=0,H2=0,mat=0,matD=0,att=0,STM=0,mat2=0;
const uCap=new Int8Array(MAXP),uH1=new Int32Array(MAXP),uH2=new Int32Array(MAXP),uMat=new Float64Array(MAXP),uMat2=new Float64Array(MAXP),uMatD=new Float64Array(MAXP),uAtt=new Int8Array(MAXP);
const MVS=new Int32Array(MAXP*MS),SCS=new Int32Array(MAXP*MS);
const HT=new Int32Array(16*90),KL=new Int32Array(MAXP*2),QL=new Int32Array(MAXP*64);
let KL0=0,KL1=0;
function mk(m,ply){
const f=m&127,t=m>>7,pc=B[f],cp=B[t],s=pc>>3,sg=s?-1:1,pk=pc*90;
uCap[ply]=cp;uH1[ply]=H1;uH2[ply]=H2;uMat[ply]=mat;uMatD[ply]=matD;uAtt[ply]=att;uMat2[ply]=mat2;
H1^=Z1[pk+f]^Z1[pk+t]^ZS1;H2^=Z2[pk+f]^Z2[pk+t]^ZS2;
mat+=sg*(PSTv[pk+t]-PSTv[pk+f]);mat2+=sg*(DPT[pk+t]-DPT[pk+f]);
if(cp!==0){const o=s^1,ck=cp*90,ct=cp&7;H1^=Z1[ck+t];H2^=Z2[ck+t];mat+=sg*(EVEv[cp]+PSTv[ck+t]);mat2+=sg*DPT[ck+t];matD+=sg*EVDv[cp];if(ct===1||ct===2||ct===6)att--;
const n=PN[o]-1,j=PI[t],last=PL[o*16+n];PL[o*16+j]=last;PI[last]=j;PN[o]=n;PCN[cp]--;}
B[t]=pc;B[f]=0;const i=PI[f];PL[s*16+i]=t;PI[t]=i;
if((pc&7)===5)kingSq[s]=t;
STM^=1;}
function um(m,ply){
const f=m&127,t=m>>7,pc=B[t],cp=uCap[ply],s=pc>>3;
B[f]=pc;B[t]=cp;
const i=PI[t];PL[s*16+i]=f;PI[f]=i;
if(cp!==0){const o=s^1,n=PN[o];PL[o*16+n]=t;PI[t]=n;PN[o]=n+1;PCN[cp]++;}
if((pc&7)===5)kingSq[s]=f;
H1=uH1[ply];H2=uH2[ply];mat=uMat[ply];mat2=uMat2[ply];matD=uMatD[ply];att=uAtt[ply];STM^=1;}
function inChk(s){
const k=kingSq[s];if(k<0)return true;
const eb=(s^1)<<3,eR=eb+1,eN=eb+2,eC=eb+6,eP=eb+7,eK=eb+5;
for(let d=0;d<4;d++){let q=NXT[k*4+d],scr=false;while(q>=0){const p=B[q];if(p!==0){if(!scr){if(p===eR||(d>=2&&p===eK))return true;scr=true;}else{if(p===eC)return true;break;}}q=NXT[q*4+d];}}
const b=k*16;for(let i=0,c=RKC[k];i<c;i++){if(B[RKN[b+i*2]]===eN&&B[RKN[b+i*2+1]]===0)return true;}
const pv=s?k+9:k-9;if(pv>=0&&pv<90&&B[pv]===eP)return true;
const cc=k%9;if(cc>0&&B[k-1]===eP)return true;if(cc<8&&B[k+1]===eP)return true;
return false;}
function aq(o,n,f,q,pk){const m=f|(q<<7);MVS[o+n]=m;SCS[o+n]=HT[pk+q]+PSTv[pk+q]-PSTv[pk+f]+(m===KL0?90000:(m===KL1?89000:0));}
function ac(o,n,f,q,pc,cp){MVS[o+n]=f|(q<<7);SCS[o+n]=100000+VALN[cp&7]*10-VALN[pc&7];}
function gen(ply,co){
const o=ply*MS,s=STM,base=s*16,cnt=PN[s];let n=0;KL0=KL[ply*2];KL1=KL[ply*2+1];
for(let i=0;i<cnt;i++){const f=PL[base+i],pc=B[f],ty=pc&7,pk=pc*90;
if(ty===1){for(let d=0;d<4;d++){let q=NXT[f*4+d];while(q>=0){const p=B[q];if(p===0){if(!co){aq(o,n,f,q,pk);n++;}}else{if((p>>3)!==s){ac(o,n,f,q,pc,p);n++;}break;}q=NXT[q*4+d];}}}
else if(ty===6){for(let d=0;d<4;d++){let q=NXT[f*4+d],j=false;while(q>=0){const p=B[q];if(!j){if(p!==0)j=true;else if(!co){aq(o,n,f,q,pk);n++;}}else if(p!==0){if((p>>3)!==s){ac(o,n,f,q,pc,p);n++;}break;}q=NXT[q*4+d];}}}
else if(ty===2){const b=f*16;for(let j=0,c=KNC[f];j<c;j++){if(B[KNT[b+j*2+1]]!==0)continue;const q=KNT[b+j*2],p=B[q];if(p===0){if(!co){aq(o,n,f,q,pk);n++;}}else if((p>>3)!==s){ac(o,n,f,q,pc,p);n++;}}}
else if(ty===7){const b=f*3;for(let j=0,c=PWC[s][f];j<c;j++){const q=PWT[s][b+j],p=B[q];if(p===0){if(!co){aq(o,n,f,q,pk);n++;}}else if((p>>3)!==s){ac(o,n,f,q,pc,p);n++;}}}
else if(ty===3){const b=f*8,T=BIT[s];for(let j=0,c=BIC[s][f];j<c;j++){if(B[T[b+j*2+1]]!==0)continue;const q=T[b+j*2],p=B[q];if(p===0){if(!co){aq(o,n,f,q,pk);n++;}}else if((p>>3)!==s){ac(o,n,f,q,pc,p);n++;}}}
else{const T=ty===4?ADT[s]:KGT[s],b=f*4,c=ty===4?ADC[s][f]:KGC[s][f];for(let j=0;j<c;j++){const q=T[b+j],p=B[q];if(p===0){if(!co){aq(o,n,f,q,pk);n++;}}else if((p>>3)!==s){ac(o,n,f,q,pc,p);n++;}}}}
return n;}
function mobR(f,s){let n=0;for(let d=0;d<4;d++){let q=NXT[f*4+d];while(q>=0){const p=B[q];if(p===0)n++;else{if((p>>3)!==s)n++;break;}q=NXT[q*4+d];}}return n;}
function mobN(f,s){let n=0;const b=f*16;for(let i=0,c=KNC[f];i<c;i++){if(B[KNT[b+i*2+1]]!==0)continue;const p=B[KNT[b+i*2]];if(p!==0&&(p>>3)===s)continue;n++;}return n;}
function mobC(f,s){let n=0;for(let d=0;d<4;d++){let q=NXT[f*4+d],j=false;while(q>=0){const p=B[q];if(!j){if(p!==0)j=true;else n++;}else if(p!==0){if((p>>3)!==s)n++;break;}q=NXT[q*4+d];}}return n;}
let OPA=0,OPB=0,XON=1,OPEN_ON=1,XS=1;
function openTerms(){
const rN=(B[82]===2?1:0)+(B[88]===2?1:0),bN=(B[1]===10?1:0)+(B[7]===10?1:0),rR=(B[81]===1?1:0)+(B[89]===1?1:0),bR=(B[0]===9?1:0)+(B[8]===9?1:0),rC=(B[64]===6?1:0)+(B[70]===6?1:0),bC=(B[19]===14?1:0)+(B[25]===14?1:0);
let v=0;
if(OPA>0){const rP=(2-rC)*(12+rN*7+rR*3),bP=(2-bC)*(12+bN*7+bR*3);const rDev=(2-rN)*18+(2-rR)*10-rP,bDev=(2-bN)*18+(2-bR)*10-bP;v+=(rDev-bDev)*OPA;}
if(OPB>0){v+=(-(rN*16+rR*8)-(-bN*16-bR*8))*OPB;}
return v;}
function evalRed(){
const tt=att>=12?1:att/12;let sc=mat+matD*tt,mob=0,x=0;
const LATE=OPA===0&&OPB===0;
const cOpen=OPA>0?(0.20+0.80*(1-OPA)):1;
let nA0=0,nA1=0,mR=0,mN=0,mC=0,ro=0,rs=0,n0=0,n1=0,r0=0,r1=0,c1=0,c2=0,pr=0,p18=0,p19=0;
for(let s=0;s<2;s++){const sg=s?-1:1,base=s*16,cnt=PN[s];
for(let i=0;i<cnt;i++){const f=PL[base+i],t=B[f]&7;
if(t===1){const mr=mobR(f,s);mob+=sg*mr;mR+=sg*mr;
if(XON){const col=f%9;let any=false,own=false;for(let q=col;q<90;q+=9){const p=B[q];if((p&7)===7){any=true;if((p>>3)===s)own=true;}}x+=sg*(!any?14:(!own?6:0));if(!any)ro+=sg;else if(!own)rs+=sg;
const rr=(f/9)|0;if(s===0?rr<=3:rr>=6){const cc=col;if(cc>=2&&cc<=6){if(s===0)nA0++;else nA1++;}}}}
else if(t===2){const m=mobN(f,s);mob+=sg*m;mN+=sg*m;
if(XON){if(m<=1){x-=sg*(m===0?22:12);if(m===0)n0-=sg;else n1-=sg;}const rr=(f/9)|0,cc=f%9;if(s===0?rr<=3:rr>=6){if(cc>=2&&cc<=6){if(s===0)nA0++;else nA1++;}}}}
else if(t===6){const mc=mobC(f,s)*cOpen;mob+=sg*mc;mC+=sg*mc;
if(XON){const rr=(f/9)|0,cc=f%9;if(s===0?rr<=3:rr>=6){if(cc>=2&&cc<=6){if(s===0)nA0++;else nA1++;}}}}
else if(t===7){const rr=(f/9)|0,cc=f%9;if(s===0?rr<=4:rr>=5){p18+=sg;if(cc>=3&&cc<=5)p19+=sg;}}}}
sc+=(PCN[4]*25+PCN[3]*12)-(PCN[12]*25+PCN[11]*12);
if(XON){
for(let k=0;k<2;k++){const ks=kingSq[k];if(ks<0)continue;const sg=k?1:-1,eb=(k^1)<<3,rk=eb+1,cn=eb+6,dd=k?2:3;let q=NXT[ks*4+dd],bl=0;
while(q>=0){const p=B[q];if(p!==0){if(p===rk){if(bl===0){x+=sg*45;r0+=sg;}else if(bl===1){x+=sg*18;r1+=sg;}break;}else if(p===cn){if(bl===1){x+=sg*26;c1+=sg;}else if(bl===2){x+=sg*10;c2+=sg;}break;}bl++;if(bl>2)break;}q=NXT[q*4+dd];}}
const wkB=(2-PCN[12])*10+(2-PCN[11])*4,wkR=(2-PCN[4])*10+(2-PCN[3])*4;
x+=(nA0>=2?Math.min(nA0,4)*wkB*0.6:nA0*wkB*0.25)-(nA1>=2?Math.min(nA1,4)*wkR*0.6:nA1*wkR*0.25);
if(PCN[4]===2&&PCN[3]===2){x+=15;pr+=1;}if(PCN[12]===2&&PCN[11]===2){x-=15;pr-=1;}
sc+=x*XS;}
if(LATE){sc+=mat2+(STM===0?0.81:-0.81)+0.11*(PCN[1]-PCN[9])+0.22*(PCN[2]-PCN[10])+0.43*(PCN[6]-PCN[14])+2.29*(PCN[7]-PCN[15])+(-1.24)*(PCN[4]-PCN[12])+(-1.78)*(PCN[3]-PCN[11])+2.88*mR+3.44*mN+1.81*mC+0.18*ro+(-0.19)*rs+(-0.02)*n0+0.2*n1+0*r0+(-0.03)*r1+0*c1+0.21*c2+(-0.91)*pr+0.69*p18+0.14*p19;}
if(OPEN_ON&&(OPA>0||OPB>0))sc+=openTerms();sc+=-120*(PCN[1]-PCN[9])+-80*(PCN[2]-PCN[10])+-40*(PCN[6]-PCN[14])+-30*(PCN[3]-PCN[11])+-40*(PCN[4]-PCN[12])+-30*(PCN[7]-PCN[15])+10*p18+5*(STM===0?1:-1);
let fin=sc+mob*(0.22+0.28*(1-OPA));if(OPA===0&&OPB===0){const ra=PCN[1]+PCN[2]+PCN[6],ba=PCN[9]+PCN[10]+PCN[14];if(fin>0&&ra===0)fin*=0.3;else if(fin<0&&ba===0)fin*=0.3;}return fin;}
const ECS=1<<17,ECM=ECS-1,EC1=new Int32Array(ECS),EC2=new Int32Array(ECS),ECV=new Float64Array(ECS);function ecClear(){EC1.fill(0);EC2.fill(0);}function evC(){const i=H1&ECM;if(EC1[i]===H1&&EC2[i]===H2&&H2!==0)return ECV[i];const v=evalRed();EC1[i]=H1;EC2[i]=H2;ECV[i]=v;return v;}
function evS(chk){
let e=XON?evC():evalRed();
if(STM===0){if(chk)e-=80;return e;}
if(chk)e+=80;return -e;}
function fastS(){const tt=att>=12?1:att/12,e=mat+matD*tt;return STM===0?e:-e;}
const LZM=200;
function evL(al,be){if(OPA===0&&OPB===0){const tt=att>=12?1:att/12,e=mat+matD*tt,s0=STM===0?e:-e;if(s0-LZM>=be||s0+LZM<=al)return s0;}return evS(false);}
let TTS=1<<20,TTM=TTS-1;
let TT=new Int32Array(TTS*4);
let age=0;
function ttFind(h1,h2){const i=(h1&TTM&~1)<<2;if(TT[i+3]!==0&&TT[i]===h1&&TT[i+1]===h2)return i;const j=i+4;if(TT[j+3]!==0&&TT[j]===h1&&TT[j+1]===h2)return j;return -1;}
function ttStore(h1,h2,d,flag,v,mv){
const i=(h1&TTM&~1)<<2,j=i+4;let k=-1,same=false;const mi=TT[i+3],mj=TT[j+3];
if(mi!==0&&TT[i]===h1&&TT[i+1]===h2){k=i;same=true;}else if(mj!==0&&TT[j]===h1&&TT[j+1]===h2){k=j;same=true;}
else{const si=mi===0?-9999:((mi>>>17)&127)-(((age-(mi>>>27))&31)<<2),sj=mj===0?-9999:((mj>>>17)&127)-(((age-(mj>>>27))&31)<<2);k=si<=sj?i:j;}
const mo=TT[k+3];
if(same&&((mo>>>17)&127)>d&&flag!==0&&((age-(mo>>>27))&31)===0){if(mv&&!TT[k+2])TT[k+2]=mv;return;}
TT[k]=h1;TT[k+1]=h2;TT[k+3]=((v|0)+50000)|((d<0?0:d>127?127:d)<<17)|(((flag+1)&7)<<24)|(age<<27);if(mv||!same)TT[k+2]=mv;}
function ttClear(){TT.fill(0);age=0;}
function heurClear(){HT.fill(0);KL.fill(0);}
let NC=0,T0=0,CAP=5000,ABORT=false,capf=0,RN0=0,REPON=false;
const RCL=new Int32Array(1200);
function repChk(ix,h1,h2,chk){
if(RCL[ix]===ix)return null;
let kmin=RCL[ix];if(ix-64>kmin)kmin=ix-64;if(kmin<0)kmin=0;
for(let k=ix-2;k>=kmin;k-=2){
if(_RH[k]===h1&&_RH2[k]===h2){let xIn=true,yIn=true;
for(let x=k+1;x<=ix;x++){const ck=(x===ix)?(chk?1:0):_RCH[x];if(((ix-x)&1)===0){if(!ck)xIn=false;}else{if(!ck)yIn=false;}}
if(xIn&&!yIn)return MV-(ix-RN0)-1;if(yIn&&!xIn)return-(MV-(ix-RN0));return 0;}}
return null;}
const FUTM=[0,80,150,220],LMPT=[0,10,16,24];
const LMRT=new Uint8Array(40*64);
(function(){for(let d=1;d<40;d++)for(let i=1;i<64;i++)LMRT[d*64+i]=Math.floor(0.5+Math.log(d)*Math.log(i)/2.2);})();
const QDELTA=120,QMAXD=12,QRECD=5,QCHKD=6;
function qs(al,be,ply,qd,chk,lt){
if(ABORT)return 0;
if((++NC&1023)===0&&Date.now()-T0>CAP){ABORT=true;return 0;}
if(ply>=MAXP-2)return evS(chk);
const s=STM,o=ply*MS;
let a=al,best=-INF,n,st=0;
if(chk){
if(qd>=QCHKD)return evS(true);
n=gen(ply,false);best=-INF;
let any=false;
for(let i=0;i<n;i++){let bi=i,bs=SCS[o+i];for(let j=i+1;j<n;j++)if(SCS[o+j]>bs){bs=SCS[o+j];bi=j;}
if(bi!==i){const tm=MVS[o+bi],ts=SCS[o+bi];MVS[o+bi]=MVS[o+i];SCS[o+bi]=SCS[o+i];MVS[o+i]=tm;SCS[o+i]=ts;}
const m=MVS[o+i],t=m>>7,cp=B[t];mk(m,ply);
if(inChk(s)){um(m,ply);continue;}
any=true;const gc=inChk(s^1);
const v=-qs(-be,-a,ply+1,qd+1,gc,cp?t:-1);
um(m,ply);if(ABORT)return 0;
if(v>best){best=v;if(v>a){a=v;if(a>=be)return v;}}}
if(!any)return-(MV-ply);
return best;}
st=evL(al,be);
if(st>=be)return st;
if(qd>=QMAXD)return st;
if(st>a)a=st;best=st;
n=gen(ply,true);
for(let i=0;i<n;i++){let bi=i,bs=SCS[o+i];for(let j=i+1;j<n;j++)if(SCS[o+j]>bs){bs=SCS[o+j];bi=j;}
if(bi!==i){const tm=MVS[o+bi],ts=SCS[o+bi];MVS[o+bi]=MVS[o+i];SCS[o+bi]=SCS[o+i];MVS[o+i]=tm;SCS[o+i]=ts;}
const m=MVS[o+i],f=m&127,t=m>>7,cp=B[t],vv=VALN[cp&7];
if(st+vv+QDELTA<=a)continue;
if(qd>=QRECD&&t!==lt&&vv<VALN[B[f]&7])continue;
mk(m,ply);
if(inChk(s)){um(m,ply);continue;}
const gc=inChk(s^1);
const v=-qs(-be,-a,ply+1,qd+1,gc,t);
um(m,ply);if(ABORT)return 0;
if(v>best){best=v;if(v>a){a=v;if(a>=be)return v;}}}
return best;}
function attM(s){const b=s*8;return PCN[b+1]+PCN[b+2]+PCN[b+6];}
function ns(d,al,be,ply,nok,chk,ext){
if(ABORT)return 0;
if((++NC&1023)===0&&Date.now()-T0>CAP){ABORT=true;return 0;}
const h1=H1,h2=H2,s=STM,pv=(be-al)>1,cf=capf;
if(_REPON&&ply>0){const ix=RN0+ply;_RH[ix]=h1;_RH2[ix]=h2;_RCP[ix]=cf;_RCH[ix]=chk?1:0;RCL[ix]=cf?ix:RCL[ix-1];const rs=repChk(ix,h1,h2,chk);if(rs!==null)return rs;}
let ti=ttFind(h1,h2),ttm=0;
if(ti>=0){ttm=TT[ti+2];const mm=TT[ti+3];if(((mm>>>17)&127)>=d){const f=((mm>>>24)&7)-1,v=(mm&131071)-50000;if(f===0)return v;if(f===1&&v>=be)return v;if(f===2&&v<=al)return v;}}
if(al<-(MV-ply))al=-(MV-ply);if(be>MV-ply-1)be=MV-ply-1;if(al>=be)return al;
if(ply>=MAXSPLY)return evS(chk);
if(chk&&ext<4){d++;ext++;}
if(d<=0)return qs(al,be,ply,0,chk,-1);
let sEv=-99999;
if(!chk&&d<3&&Math.abs(be-1)<MV-100){sEv=evS(false);const em=30*d;if(sEv-em>=be)return sEv-em;}
if(nok&&d>=3&&!chk&&attM(s)>=1&&fastS()+150>=be){
if(sEv===-99999)sEv=evS(false);
if(sEv>=be){
const R=2+(d>=7?1:0);
uH1[ply]=H1;uH2[ply]=H2;H1^=ZS1;H2^=ZS2;STM^=1;capf=0;
const nv=-ns(d-1-R,-be,-be+1,ply+1,false,false,ext);
H1=uH1[ply];H2=uH2[ply];STM^=1;
if(ABORT)return 0;
if(nv>=be)return be;}}
if(!chk&&nok&&d===1){if(sEv===-99999)sEv=evS(false);const rz=sEv+30;if(rz<be){const q=qs(al,be,ply,0,false,-1);return q>rz?q:rz;}}
if(ttm===0&&d>=(pv?4:8)){
capf=cf;ns(d-2,al,be,ply,false,chk,ext);if(ABORT)return 0;
ti=ttFind(h1,h2);if(ti>=0)ttm=TT[ti+2];}
const o=ply*MS,n=gen(ply,false);
if(ttm){for(let i=0;i<n;i++)if(MVS[o+i]===ttm){SCS[o+i]=2000000;break;}}
let doFut=false;
if(!chk&&d<4&&Math.abs(al)<MV-100){if(sEv===-99999)sEv=evS(false);doFut=sEv+FUTM[d]<=al;}
let best=-INF,bm=0,flag=2,ms=0,nq=0;const al0=al,qb=ply*64;
for(let i=0;i<n;i++){
let bi=i,bs=SCS[o+i];for(let j=i+1;j<n;j++)if(SCS[o+j]>bs){bs=SCS[o+j];bi=j;}
if(bi!==i){const tm=MVS[o+bi],ts=SCS[o+bi];MVS[o+bi]=MVS[o+i];SCS[o+bi]=SCS[o+i];MVS[o+i]=tm;SCS[o+i]=ts;}
const m=MVS[o+i],f=m&127,t=m>>7,pc=B[f],cp=B[t],isCap=cp!==0;
mk(m,ply);
if(inChk(s)){um(m,ply);continue;}
const gc=inChk(s^1);
if(doFut&&ms>0&&!isCap&&!gc){um(m,ply);ms++;continue;}if(!pv&&!chk&&d<=3&&!isCap&&!gc&&ms>=LMPT[d]&&HT[pc*90+t]<=0&&m!==KL0&&m!==KL1){um(m,ply);ms++;continue;}
capf=isCap?1:0;
let v;
if(ms===0){v=-ns(d-1,-be,-al,ply+1,true,gc,ext);}
else{
let rd=0;
if(d>=3&&ms>=3&&!isCap&&!chk&&!gc){rd=LMRT[(d>39?39:d)*64+(ms>63?63:ms)];if(!pv&&rd<1)rd=1;if(m===KL0||m===KL1)rd--;const hs=HT[pc*90+t];if(hs>800)rd--;else if(hs<0&&rd>0)rd++;if(pv&&rd>0)rd--;if(rd<0)rd=0;if(rd>d-2)rd=d-2;}
v=-ns(d-1-rd,-al-1,-al,ply+1,true,gc,ext);
if(rd>0&&v>al&&!ABORT){capf=isCap?1:0;v=-ns(d-1,-al-1,-al,ply+1,true,gc,ext);}
if(v>al&&v<be&&!ABORT){capf=isCap?1:0;v=-ns(d-1,-be,-al,ply+1,true,gc,ext);}}
um(m,ply);
if(ABORT)return 0;
ms++;
if(!isCap&&nq<64){QL[qb+nq]=m;nq++;}
if(v>best){best=v;bm=m;if(v>al){al=v;flag=0;if(al>=be){
if(!isCap){const k2=ply*2;if(KL[k2]!==m){KL[k2+1]=KL[k2];KL[k2]=m;}const bon=d*d;HT[pc*90+t]+=bon;if(HT[pc*90+t]>60000)for(let z=0;z<1440;z++)HT[z]>>=1;
for(let z=0;z<nq-1;z++){const qm=QL[qb+z],qf=qm&127,qt=qm>>7,qi=B[qf]*90+qt;HT[qi]-=bon>>1;}}
if(Math.abs(best)<MV-100)ttStore(h1,h2,d,1,best,bm);
return best;}}}}
if(ms===0)return-(MV-ply);
if(Math.abs(best)<MV-100)ttStore(h1,h2,d,flag,best,bm);
else if(bm)ttStore(h1,h2,0,3,0,bm);
return best;}
function setup(bd,red){
B.fill(0);PN[0]=0;PN[1]=0;PCN.fill(0);kingSq[0]=-1;kingSq[1]=-1;
mat=0;mat2=0;matD=0;att=0;H1=red?ZS1:0;H2=red?ZS2:0;STM=red?0:1;
for(let r=0;r<10;r++){const row=bd[r];for(let c=0;c<9;c++){const ch=row[c];if(!ch||ch===' ')continue;const code=CODE[ch.charCodeAt(0)],s=code>>3,sq=r*9+c,t=code&7;
B[sq]=code;PL[s*16+PN[s]]=sq;PI[sq]=PN[s];PN[s]++;PCN[code]++;
H1^=Z1[code*90+sq];H2^=Z2[code*90+sq];
const sg=s?-1:1;mat+=sg*(EVEv[code]+PSTv[code*90+sq]);mat2+=sg*DPT[code*90+sq];matD+=sg*EVDv[code];
if(t===1||t===2||t===6)att++;
if(t===5)kingSq[s]=sq;}}}
function setPly(){const ply=(typeof moveHistory!=='undefined')?moveHistory.length:0;const na=Math.max(0,Math.min(1,(22-ply)/22)),nb=Math.max(0,Math.min(1,(20-ply)/20));if(na!==OPA||nb!==OPB){OPA=na;OPB=nb;ecClear();}}
function repPrep(){RN0=_REPN;REPON=!!_REPON;if(!_REPON)return;for(let j=0;j<=_REPN;j++)RCL[j]=_RCP[j]===1?j:(j>0?RCL[j-1]:0);}
let ND=0;function rootInit(cap){setPly();if(!ND)age=(age+1)&31;NC=0;T0=Date.now();CAP=cap;ABORT=false;capf=0;if(!ND)for(let i=0;i<HT.length;i++)HT[i]>>=2;KL.fill(0);repPrep();}
function maxDepth(d){return d;}
function root(bd,red,allM,pen,maxD,cap,d0,hmv,hsc){
setup(bd,red);rootInit(cap);
const n=allM.length;
const rm=new Int32Array(n),rs=new Int32Array(n),rp=new Int32Array(n);
for(let i=0;i<n;i++){const a=allM[i];rm[i]=(a[0]*9+a[1])|((a[2]*9+a[3])<<7);rp[i]=pen?(pen[a[0]+','+a[1]+','+a[2]+','+a[3]]||0):0;
const f=a[0]*9+a[1],t=a[2]*9+a[3],pc=B[f],cp=B[t];rs[i]=cp?100000+VALN[cp&7]*10-VALN[pc&7]:PSTv[pc*90+t]-PSTv[pc*90+f]+CEN[t];}
const ord=(idx)=>{for(let i=1;i<n;i++){const m=rm[i],sc=rs[i],p=rp[i];let j=i-1;while(j>=0&&rs[j]<sc){rm[j+1]=rm[j];rs[j+1]=rs[j];rp[j+1]=rp[j];j--;}rm[j+1]=m;rs[j+1]=sc;rp[j+1]=p;}};
ord();
let hF=false;if(hmv){let hi=-1;for(let i=0;i<n;i++)if(rm[i]===hmv){hi=i;hF=true;break;}if(hi>0){const m=rm[hi],sc=rs[hi],p=rp[hi];for(let j=hi;j>0;j--){rm[j]=rm[j-1];rs[j]=rs[j-1];rp[j]=rp[j-1];}rm[0]=m;rs[0]=2000000;rp[0]=p;}else if(hi===0)rs[0]=2000000;}
let bestM=rm[0],bestS=0,doneD=0,prev=(hF?(hsc||0):0),lastIt=0;
if(n===1){return{mv:allM[0],d:0,sc:0,nodes:0,only:true};}
for(let d=(d0>1&&hF?Math.max(1,d0-3):1);d<=maxD;d++){
const el=Date.now()-T0;
if(d>2&&el>CAP*0.85)break;
const itT=Date.now();
let al=-INF,be=INF;
if(d>=5){al=prev-35;be=prev+35;}
let finished=false,itBest=-INF,itBM=0,okPart=false;
for(let att2=0;att2<4;att2++){
let a=al;itBest=-INF;itBM=0;let failHigh=false,firstDone=false;
for(let i=0;i<n;i++){
const m=rm[i],f=m&127,t=m>>7,cp=B[t],pn=rp[i];
mk(m,0);
if(inChk(STM^1)){um(m,0);rs[i]=-INF;continue;}
const gc=inChk(STM);
capf=cp?1:0;
let v;
if(!firstDone){v=-ns(d-1,-(be+pn),-(a+pn),1,true,gc,0)-pn;}
else{v=-ns(d-1,-(a+pn)-1,-(a+pn),1,true,gc,0)-pn;if(!ABORT&&v>a+1e-6){capf=cp?1:0;v=-ns(d-1,-(be+pn),-(a+pn),1,true,gc,0)-pn;}}
um(m,0);
if(ABORT)break;
firstDone=true;rs[i]=v;
if(v>itBest+1e-6){itBest=v;itBM=m;}
if(v>a+1e-6){a=v;if(a>=be){failHigh=true;break;}}}
if(ABORT){okPart=firstDone&&itBM!==0&&itBest>al;break;}
if(itBest<=al&&al>-INF){al=-INF;continue;}
if(failHigh||(itBest>=be&&be<INF)){be=INF;continue;}
finished=true;break;}
if(ABORT){
if(okPart){bestM=itBM;bestS=itBest;}
break;}
if(!finished)break;
bestM=itBM;bestS=itBest;prev=itBest;doneD=d;lastIt=Date.now()-itT;
let bi=-1;for(let i=0;i<n;i++)if(rm[i]===itBM){bi=i;break;}
if(bi>0){const m=rm[bi],sc=rs[bi],p=rp[bi];for(let j=bi;j>0;j--){rm[j]=rm[j-1];rs[j]=rs[j-1];rp[j]=rp[j-1];}rm[0]=m;rs[0]=2000000;rp[0]=p;}
else if(bi===0){rs[0]=2000000;}
for(let i=1;i<n;i++){if(rs[i]>=2000000)rs[i]=1999999;}
if(bestS>MV-200)break;}
const f=bestM&127,t=bestM>>7;
return{mv:[(f/9)|0,f%9,(t/9)|0,t%9],d:doneD,sc:bestS,nodes:NC,only:false};}
function moveSafe(bd,red,mv,cap){
setup(bd,red);rootInit(cap);
const f0=mv[0]*9+mv[1],t0=mv[2]*9+mv[3],mvI=f0|(t0<<7);
const D=4,T=100;
const sOf=(m,al,be)=>{const t=m>>7,cp=B[t];mk(m,0);if(inChk(STM^1)){um(m,0);return null;}const gc=inChk(STM);capf=cp?1:0;const v=-ns(D-1,-be,-al,1,true,gc,0);um(m,0);return v;};
const sc=sOf(mvI,-INF,INF);
if(ABORT||sc===null)return true;
const n=gen(0,false),o=0,list=[];
for(let i=0;i<n;i++)list.push(MVS[i]);
for(const m of list){if(m===mvI)continue;const v=sOf(m,sc+T-1,sc+T);if(ABORT)return true;if(v!==null&&v>=sc+T)return false;}
return true;}
function ponderMove(bd,red,mv){setup(bd,red);const f=mv[0]*9+mv[1],t=mv[2]*9+mv[3],mi=f|(t<<7);mk(mi,0);const ti=ttFind(H1,H2);let pm=0;if(ti>=0)pm=TT[ti+2];let out=null;if(pm){const n=gen(1,false),s=STM;for(let i=0;i<n;i++){if(MVS[MS+i]===pm){mk(pm,1);const bad=inChk(s);um(pm,1);if(!bad){const a=pm&127,b=pm>>7;out=[Math.floor(a/9),a%9,Math.floor(b/9),b%9];}break;}}}um(mi,0);return out;}
function setFlags(o){let ch=false;if(o.nd!==undefined)ND=o.nd;if(o.x!==undefined&&o.x!==XON){XON=o.x;ch=true;}if(o.open!==undefined&&o.open!==OPEN_ON){OPEN_ON=o.open;ch=true;}if(o.xs!==undefined&&o.xs!==XS){XS=o.xs;ch=true;}if(ch)ecClear();}
function perft(bd,red,d){setup(bd,red);const rec=(d,ply)=>{if(d===0)return 1;const n=gen(ply,false);let c=0;const s=STM;for(let i=0;i<n;i++){const m=MVS[ply*MS+i];mk(m,ply);if(!inChk(s))c+=rec(d-1,ply+1);um(m,ply);}return c;};return rec(d,0);}
function legalList(bd,red){setup(bd,red);const n=gen(0,false),s=STM,out=[];for(let i=0;i<n;i++){const m=MVS[i];mk(m,0);if(!inChk(s))out.push(m);um(m,0);}return out;}
function evalPos(bd,red,chk){setup(bd,red);setPly();return evS(chk===undefined?inChk(STM):chk);}
function evalRedAt(bd,ply){setup(bd,true);OPA=Math.max(0,Math.min(1,(22-ply)/22));OPB=Math.max(0,Math.min(1,(20-ply)/20));return evalRed();}
function evalBase(bd,red,chk){setup(bd,red);setPly();const sv=XON;XON=0;const e=evS(chk===undefined?inChk(STM):chk);XON=sv;return e;}
return{hh:(bd,red)=>{setup(bd,red);return [H1,H2,inChk(STM)?1:0]},nc:()=>NC,evalRed:evalRedAt,root:root,ponderMove:ponderMove,moveSafe:moveSafe,maxDepth:maxDepth,ttClear:ttClear,clear:heurClear,setFlags:setFlags,perft:perft,legalList:legalList,evalPos:evalPos,evalBase:evalBase};
})();

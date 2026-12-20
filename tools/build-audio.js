// 用 Node.js 离线合成素材。游戏运行时直接读取 WAV，无需安装 Node。
const fs=require('fs'),path=require('path');
const dir=path.join(__dirname,'../assets/audio');
fs.mkdirSync(dir,{recursive:true});
const rate=32000, tau=2*Math.PI, sin=x=>Math.sin(tau*x), hz=n=>440*2**((n-69)/12);
let seed=8888, noise=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/2147483648-1);
let mix;
function start(seconds){mix=new Float32Array(Math.round(seconds*rate))}
function add(at,duration,volume,fn,attack=.004,release=.04){
  const offset=Math.round(at*rate);
  for(let i=0;i<duration*rate;i++){
    const t=i/rate;
    mix[(offset+i)%mix.length]+=volume*fn(t,t/duration)*Math.min(1,t/attack,(duration-t)/release);
  }
}
function save(name,peak=.65){
  let size=mix.length*2,b=Buffer.alloc(size+44);
  b.write('RIFF'); b.writeUInt32LE(size+36,4); b.write('WAVEfmt ',8);
  b.writeUInt32LE(16,16); b.writeUInt16LE(1,20); b.writeUInt16LE(1,22);
  b.writeUInt32LE(rate,24); b.writeUInt32LE(rate*2,28); b.writeUInt16LE(2,32);
  b.writeUInt16LE(16,34); b.write('data',36); b.writeUInt32LE(size,40);
  let max=0;for(const x of mix)max=Math.max(max,Math.abs(x));
  mix.forEach((x,i)=>b.writeInt16LE(Math.round(32767*peak*x/max),44+2*i));
  fs.writeFileSync(path.join(dir,name+'.wav'),b);
}
function tone(at,length,note,vol,type){
  const f=hz(note);
  add(at,length,vol,(t,u)=>{
    const p=t*f;
    if(type==='pad')return .48*sin(p)+.35*sin(p*1.004)+.17*sin(2*p);
    if(type==='bass')return (sin(p)+.34*sin(2*p)+.16*sin(3*p))*(1-.62*u);
    if(type==='lead')return (sin(p+.025*sin(5*t))+.28*sin(2*p)+.12*sin(3*p))*(1-.66*u);
    return (sin(p)+.32*sin(2*p)+.15*sin(3.01*p))*Math.exp(-5*u);
  },type==='pad'?.25:.008,type==='pad'?.44:.055);
}
function music(name,bpm,roots,mode){
  const q=60/bpm;
  start(64*q);
  for(let bar=0;bar<16;bar++){
    const [root,third]=roots[bar%8],base=bar*4*q;
    const chord=[root+12,root+12+third,root+19,root+22,root+26];
    for(const n of chord.slice(0,3))tone(base,4*q+.32,n,.102,'pad');
    const pattern=mode===2?[0,0,7,0,12,7,0,7]:[0,7,12,7,0,12,7,12];
    for(let j=0;j<8;j++){
      let at=base+j*q/2;
      if(mode || j%4===0)tone(at,(mode?.47:1.85)*q,root+pattern[j],.25,'bass');
      let arp=chord[[0,2,1,4,2,1,0,2][j]]+12;
      if(mode!==2 || j%2)tone(at,.72*q,arp,.095,'bell');
      if(mode || bar>=8){
        if(j%4===0 || (mode===2 && j===3))
          add(at,.27,.36,t=>sin(49*t+2.9*(1-Math.exp(-39*t)))*Math.exp(-13*t));
        if(j%4===2)add(at,.19,.15,t=>(noise()+.48*sin(176*t))*Math.exp(-19*t));
        if(j%2 || mode===2)add(at,.065,.042,t=>noise()*Math.exp(-52*t));
      }
    }
    const phrase=[[2,4,2,1],[0,1,2,4],[2,1,0,2],[1,2,0,0]][bar%4];
    for(let j=0;j<4;j++){
      if((bar%4===3 && j===3) || (bar<4 && j===1))continue;
      let n=chord[phrase[j]]+12,at=base+[0,1.5,2,3][j]*q;
      if(bar>=8 && j===3)n+=12;
      for(let echo=0;echo<3;echo++)tone(at+echo*q*.75,[1.36,.44,.78,.92][j]*q,n,.145*.27**echo,mode?'lead':'bell');
    }
  }
  save(name,.72);
}
if (!process.argv.includes('--stages')) {
music('menu',90,[[38,3],[34,4],[41,4],[36,4],[38,3],[34,4],[36,4],[33,4]],0);
music('flight',128,[[40,3],[36,4],[43,4],[38,4],[40,3],[36,4],[33,3],[35,4]],1);
music('boss',150,[[33,3],[33,3],[34,4],[31,4],[33,3],[29,4],[34,4],[28,4]],2);
function glide(at,d,f0,f1,v=1,grain=0){
  add(at,d,v,(t,u)=>(sin(t*(f0+.5*u*(f1-f0)))+grain*noise())*(1-u)**1.6,.002,.009);
}
function fizz(at,d,v){
  let low=0;
  add(at,d,v,(t,u)=>{low=.87*low+.13*noise();return low*(1-u)**2},.005,.03);
}
function fx(name,d,fn,peak){start(d);fn();save(name,peak)}
fx('gun',.09,()=>glide(0,.088,610,86,1,.3),.35);
fx('shotgun',.28,()=>{fizz(0,.28,3);glide(0,.18,160,43,1,.62)},.6);
fx('missile',.42,()=>{fizz(0,.42,3);glide(.02,.37,212,915,.63)},.48);
fx('beam',.082,()=>glide(0,.082,820,530),.22);
fx('rail',.58,()=>{glide(0,.08,320,1510);glide(.055,.52,485,40,1,.23);fizz(.055,.5,2)});
fx('dash',.32,()=>{glide(0,.28,280,1480);fizz(0,.32,3)},.48);
fx('clear',.89,()=>{fizz(0,.89,4);glide(0,.87,880,55);glide(.08,.7,120,28)});
fx('shield',.77,()=>[55,62,67,71].forEach((n,i)=>tone(.09*i,.49,n,.6,'bell')));
fx('laser',1.94,()=>{glide(0,.32,212,1240);add(.09,1.82,.48,(t,u)=>sin(177*t+.4*sin(6*t))*(.6+.28*sin(14*t)),.08,.32)});
fx('explode',.43,()=>{fizz(0,.43,5);glide(0,.31,130,31,.84,.42)});
fx('heavy',1.22,()=>{for(let t of [0,.14,.31]){fizz(t,.88,4);glide(t,.66,99,28,1,.4)}},.86);
fx('hurt',.44,()=>{glide(0,.24,380,82);glide(.14,.29,266,46)});
fx('warning',1.68,()=>{for(let t of [0,.55,1.1])glide(t,.5,330,740)},.55);
fx('enemy',.13,()=>glide(0,.13,370,205),.25);
for(const [name,notes,step] of [
 ['pickup',[74,81],.08],['upgrade',[64,68,71,76],.103],['click',[78],.04],
 ['tick',[69],.07],['go',[74,81],.055],['defeat',[62,57,53,50],.23],
 ['swap',[55,62],.04]]){
 const len=name==='click'?.095:name==='defeat'?.53:.24;
 fx(name,step*(notes.length-1)+len,()=>notes.forEach((n,i)=>tone(i*step,len,n,1,'bell')),name==='click'?.28:.48);
}
}
const scores=[
 [108,[38,34,41,36,38,41,36,33]],
 [126,[40,38,35,36,40,43,38,35]],
 [96,[42,38,45,40,35,38,40,37]],
 [144,[36,36,32,34,39,34,32,31]],
 [160,[35,31,36,33,35,33,31,30]],
 [116,[31,38,34,30,31,41,34,33]],
 [102,[45,40,43,38,45,47,43,40]],
 [152,[33,36,40,32,33,39,41,35]]
];
scores.forEach(([tempo,notes],i)=>music('sector'+(i+1),tempo,notes.map((n,j)=>[n,j%4===0?3:4]),[1,2,0,1,2,0,1,2][i]));

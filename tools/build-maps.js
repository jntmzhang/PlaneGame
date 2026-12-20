// 生成横向八格星图，不依赖第三方包。
const fs=require('fs'),zlib=require('zlib'),path=require('path');
const w=540,h=480,row=1+w*8*3,pixels=Buffer.alloc(row*h);
const {sin,cos,hypot,exp,abs,atan2}=Math;
let seed=28;
function rand(){seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
const stars=Array.from({length:110},()=>[rand()*w,rand()*h,rand()*16+2]);
function dot(i,x,y,c){
 let k=y*row+1+3*(w*i+x);
 for(let n=0;n<3;n++)pixels[k+n]=Math.min(255,Math.max(0,c[n]));
}
for(let i=0;i<8;i++){
 const tint=[[45,159,255],[240,130,57],[165,82,255],[39,222,182],[255,48,91],[168,93,255],[82,215,255],[255,94,46]][i];
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
  const u=x/w,v=y/h,d=hypot(x-270,y-190),a=atan2(y-190,x-270);
  let p=0.07+rand()*.025;
  let edge=hypot(x-400,y-690)-415;
  if(i===0)p+=.95*exp(-abs(edge)/14)+.44*exp(-abs(edge)/68)+(edge<0?.12*(1+sin(y*.12+sin(x*.07)+sin(y*.2))):0);
  if(i===1)p+=.28*exp(-abs(v+.53*u-.61)*6);
  if(i===2){
   let wave=y-195-85*sin(6*u)-22*sin(17*u+v*3);
   p+=.6*exp(-abs(wave)/70)+.24*exp(-abs(wave+20*sin(x*.1))/6)+.11*cos(12*a+d*.03)**2;
  }
  if(i===3){
   let lane=abs((x+y*.58)%122-61);
   p+=.22*exp(-lane/12)+.14*exp(-abs(y-240)/90);
   if(lane<2 || abs(lane-10)<1)p+=.24;
   if(lane<17 && abs((y+40*Math.floor((x+y*.58)/122))%165-80)<40-lane*1.7)p+=.15;
  }
  if(i===4){
   p+=.65*exp(-d/90)+.12*(cos(10*a)**8);
   if(abs(d-100)<5 || abs(d-62)<3 || (abs(d-139)<12 && cos(a*24)>.1))p+=.45;
   if(abs(d-180)<2 || abs(d-22)<6)p+=.85;
  }
  if(i===5){
   const r=hypot(x-270,(y-232)*1.62),phi=atan2((y-232)*1.62,x-270);
   p+=exp(-abs(r-178)/94)*(.24+.18*sin(phi*3+r*.053)+.06*sin(phi*9+r*.17));
   p+=.34*exp(-abs(y-234-(x-270)*.23)/12)*Math.min(1,r/155);
  }
  if(i===6){
   const ridge=abs(y-182-65*sin(u*6)-24*sin(u*14));
   p+=.38*exp(-ridge/82)*(.5+.5*cos(x*.04+sin(y*.02)));
   const k=abs((x+y*.52)%128-64),l=abs((x-y*.52+384)%128-64);
   p+=(exp(-k/2)+exp(-l/2))*.28*(.5+.5*sin(x*.035+y*.05));
   p+=.15*exp(-abs(k-l)/9);
  }
  if(i===7){
   let streak=(x+.56*y)%83;
   p+=.33*exp(-abs(v-.72+.45*u)*5)+.11*cos(18*u+v*8)**4;
   p+=exp(-abs(streak-40)/2)*(.18+.16*cos(x*.064));
  }
  dot(i,x,y,tint.map((n,k)=>[3,7,20][k]+p*n));
 }
 if(i===1)for(const [cx,cy,r] of stars){
  if(abs(cy/h+.53*cx/w-.61)>.27)continue;
  for(let y=Math.max(0,Math.floor(cy-r));y<Math.min(h,cy+r);y++)for(let x=Math.max(0,Math.floor(cx-r));x<Math.min(w,cx+r);x++){
   let t=hypot(x-cx,y-cy)/r;
   if(t<.85+.09*cos(5*atan2(y-cy,x-cx))){
    let l=(cx-x+cy-y)/r*.26+.33+rand()*.12;
    dot(i,x,y,[132*l+15,92*l+9,69*l+18]);
   }
  }
 }
 for(let n=0;n<750;n++){let z=rand()**4*180+40;dot(i,Math.floor(rand()*w),Math.floor(rand()*h),[z,z,z+25]);}
}
function num(v){const b=Buffer.alloc(4);b.writeUInt32BE(v>>>0);return b}
function chunk(tag,data){
 let b=Buffer.concat([Buffer.from(tag),data]),crc=-1;
 for(let v of b){crc^=v;for(let j=0;j<8;j++)crc=(crc>>>1)^((crc&1)?0xedb88320:0)}
 return Buffer.concat([num(data.length),b,num(~crc)]);
}
fs.writeFileSync(path.join(__dirname,'../assets/sectors.png'),Buffer.concat([
 Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',Buffer.concat([num(w*8),num(h),Buffer.from([8,2,0,0,0])])),
 chunk('IDAT',zlib.deflateSync(pixels)),chunk('IEND',Buffer.alloc(0))]));

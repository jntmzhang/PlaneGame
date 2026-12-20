using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.IO;
public class Atlas24 {
 static Graphics g;
 static Bitmap bmp;
 static Random rand=new Random(101);
 static Color C(string c,int a=255){return Color.FromArgb(a,ColorTranslator.FromHtml("#"+c));}
 static void Begin(int w,int h){
  bmp=new Bitmap(w,h);g=Graphics.FromImage(bmp);g.SmoothingMode=SmoothingMode.AntiAlias;
 }
 static void Save(string name){g.Dispose();bmp.Save(Path.Combine("assets",name+".png"),ImageFormat.Png);bmp.Dispose();}
 static void P(string c,params int[] v){
  Point[] p=new Point[v.Length/2];for(int j=0;j<p.Length;j++)p[j]=new Point(v[j*2],v[j*2+1]);
  using(var b=new SolidBrush(C(c))) g.FillPolygon(b,p);
 }
 static void L(string c,float w,float x,float y,float a,float b,int opacity=255){
  using(var pen=new Pen(C(c,opacity),w))g.DrawLine(pen,x,y,a,b);
 }
 static void Glow(float x,float y,float w,float h,string c,int alpha=220){
  using(var path=new GraphicsPath()){
   path.AddEllipse(x-w,y-h,2*w,2*h);
   using(var b=new PathGradientBrush(path)){b.CenterColor=C(c,alpha);b.SurroundColors=new[]{C(c,0)};g.FillPath(b,path);}
  }
 }
 const string dark="0C162F",steel="496489",ice="CDEBFF",white="FFFFFF",cyan="37F5FF",blue="1664EF",gold="FFAA35";
 static void Jet(){
  foreach(int s in new[]{1,-1}){
   var t=g.Save();g.ScaleTransform(s,1);
   P(dark,0,-117,12,-74,19,-31,38,-4,85,32,94,10,103,22,108,79,44,68,56,100,0,87);
   P(steel,10,-25,90,39,105,75,36,62,9,37);
   P(ice,18,-15,90,40,99,61,43,42);
   P(white,18,-19,87,34,95,47,41,23);
   P(blue,33,20,95,48,100,72,44,55);
   P(dark,42,34,94,54,100,73,64,61);
   P(gold,62,41,90,51,90,56,63,46);
   P(ice,90,16,97,21,104,64,88,52);
   P(steel,97,21,104,64,98,57);
   L(cyan,2,94,20,96,36);
   P(dark,15,-40,28,-50,39,-5,47,75,15,89);
   P(steel,17,20,46,57,50,96,16,74);
   P(ice,17,-28,26,-45,37,-4,43,65,26,51);
   P(white,26,-43,31,-3,28,42,21,27);
   P(blue,30,-25,38,0,42,52,33,39);
   P(dark,20,8,34,19,36,42,24,36);
   for(int j=0;j<4;j++)L(steel,2,24,13+j*5,33,20+j*5);
   P(blue,16,36,34,49,45,72,18,60);
   P(white,30,49,40,55,46,87,36,73);
   P(steel,17,63,32,69,34,82,17,82);
   L(cyan,4,17,82,34,82);Glow(25,83,18,11,cyan);
   P(ice,0,-111,9,-68,15,-32,21,45,6,74,0,90);
   P(s==1?"819CC5":white,0,-111,9,-63,14,-25,0,-37);
   P(blue,0,-63,5,-43,0,-49);
   P(steel,0,19,16,4,17,41,0,82);
   P(white,0,27,15,14,10,49,0,75);
   P(blue,0,37,8,31,0,63);
   P(dark,0,-47,9,-30,13,2,0,22);
   P("008CDE",0,-39,6,-27,9,0,0,13);
   P(cyan,0,-38,5,-26,7,-7,0,1);
   L(white,2,0,-34,3,-15);
   L(gold,3,14,-21,18,-1);g.Restore(t);
  }
 }
 static void Ships(){
  Begin(512,512);g.TranslateTransform(256,256);g.ScaleTransform(2,2);Jet();Save("falcon");
  Begin(720,720);g.TranslateTransform(390,290);g.RotateTransform(30);g.ScaleTransform(2.25f,2.25f);
  foreach(int s in new[]{-25,25}){Glow(s,123,23,70,blue);Glow(s,108,10,58,cyan);L(white,3,s,78,s,125);L(cyan,1,s,120,s,188,180);}
  Jet();Save("launch");
  string[] colors={"FF4257","32EC98","FFC141","4285FF","BD6BFF","FF702C","AFDFFF"};
  Begin(128*7,128);
  for(int i=0;i<7;i++){
   string c=colors[i];g.ResetTransform();g.TranslateTransform(i*128+64,64);
   int span=new[]{54,43,57,52,60,57,59}[i], tip=new[]{2,-44,22,34,18,32,-15}[i];
   foreach(int side in new[]{-1,1}){
    var t=g.Save();g.ScaleTransform(side,1);
    P(dark,0,-25,span-8,tip-17,span,tip,span-7,tip+10,5,19);
    P(c,6,-21,span-8,tip-14,span-2,tip,12,9);
    P(ice,7,-5,span-2,tip,span-8,tip+4,8,11);
    P(steel,13,-22,26,-32,35,14,18,30);
    if(i==2 || i==4 || i==5){
     int b=i==4?37:31;
     P(dark,b-14,-37,b+6,-38,b+14,-23,b+14,24,b,40,b-13,25);
     P(c,b-10,-32,b+5,-32,b+10,-22,b+10,22,b,33,b-10,20);
     P(ice,b-9,-29,b+5,-29,b+9,-20,b-9,-16);
     for(int j=0;j<3;j++)L(dark,4,b-6,j*7-7,b+6,j*7-9);
     if(i==4)L(gold,6,b,26,b,44);
    }else {L(ice,4,23,-26,26,12);L(c,4,24,-32,24,-25);}
    g.Restore(t);
   }
   int n=i==6?55:i==1?49:39;
   P(dark,-18,-25,0,-45,18,-25,16,15,0,n+6,-16,15);
   P(c,-14,-23,0,-40,14,-23,12,14,0,n,-12,14);
   P(ice,0,-34,10,-20,8,2,0,n,-3,2);
   P(dark,0,-21,11,-8,0,18,-11,-8);
   Glow(0,-4,21,18,c);L(white,4,-5,-5,5,-5);
   if(i==6)L("FF4066",5,0,11,0,55);
  }Save("squadron");
  Begin(384*3,192);
  for(int i=0;i<3;i++){
   g.ResetTransform();g.TranslateTransform(192+384*i,96);
   string a=new[]{"FF384E","22DEFF","FFB433"}[i],c=new[]{"C52249","4840DA","E75624"}[i];
   foreach(int s in new[]{1,-1}){
    var t=g.Save();g.ScaleTransform(s,1);
    P(dark,0,-65,80,-47,152,-69,182,-32,173,38,67,58,0,28);
    P(steel,0,-60,79,-41,151,-62,176,-30,169,28,0,49);
    P(c,35,-33,157,-45,170,12,51,43);
    P(dark,37,-21,162,-25,158,2,43,30);
    for(int j=0;j<7;j++)L(a,4,59+j*14,-13,69+j*14,4);
    for(int j=0;j<(i==2?3:2);j++){
     int x=60+j*(i==2?44:78), y=i==1?j*45-22:i==0?-j*20:0;
     var u=g.Save();g.TranslateTransform(x,y);
     if(i==2){
      P(dark,-23,-37,0,-51,23,-37,23,28,0,52,-23,28);
      P(a,-19,-32,0,-45,19,-32,19,24,0,42,-19,24);
      P(dark,-15,-15,0,-24,15,-15,15,14,0,25,-15,14);
      Glow(0,0,19,23,a);L(white,6,0,-8,0,8);
     }else{
      P(dark,-24,-47,5,-62,27,-29,22,46,0,68,-22,35);
      P(c,-19,-39,5,-54,21,-24,17,34,0,52,-19,30);
      P(ice,4,-54,21,-23,17,33,8,18);
      P(dark,-13,-15,4,-29,11,29,0,56,-9,29);
      for(int k=0;k<4;k++)L(a,4,-9,-9+k*8,6,-12+k*8);
      L(a,6,0,32,0,62);Glow(0,54,16,24,a);
     }g.Restore(u);
    }
    P(dark,0,-85,43,-54,55,4,34,59,0,83);
    P(c,0,-77,39,-51,48,3,31,52,0,73);
    P(ice,0,-76,39,-50,43,-22,22,-42);
    P(dark,0,-51,30,-24,31,17,0,61);
    P(a,0,-34,19,-14,18,14,0,41);
    g.Restore(t);
   }
   Glow(0,0,44,53,a);L(white,10,0,-17,0,20);
  }Save("commanders");
 }
 static void Effects(){
  Begin(1280,128);
  for(int j=0;j<10;j++){
   g.ResetTransform();g.TranslateTransform(64+j*128,64);
   float r=12+j*5;
   Glow(0,0,r,r,"FF5010",245-22*j);
   using(var p=new Pen(C("FFE080",230-24*j),3))g.DrawEllipse(p,-r,-r,r*2,r*2);
   for(int k=0;k<17;k++){
    var t=g.Save();g.RotateTransform(21*k+j*2);
    float d=r*(0.42f+k%4*.105f),z=5+(float)Math.Sin(j*.32)*15;
    Glow(d,0,z*1.4f,z,"FF6716",254-j*25);
    Glow(d,0,z,z*.72f,"FFE859",251-j*26);
    L("FFF39F",2,d,0,r+2,0,240-j*24);
    g.Restore(t);
   }
   if(j<6)Glow(0,0,31,31,white,255-j*32);
  }Save("burst");
  Begin(64*4,64);
  for(int j=0;j<4;j++){
   g.ResetTransform();g.TranslateTransform(j*64+32,0);
   int n=new[]{51,63,47,58}[j];
   Glow(0,24,28,32,blue);P("179AFF",-12,1,13,1,0,n);
   P(cyan,-9,1,9,1,0,n-12);P(white,-6,1,6,1,0,n-25);
  }Save("plume");
  Begin(192*6,192);
  for(int i=0;i<6;i++){
   g.ResetTransform();g.TranslateTransform(i*192+96,96);g.RotateTransform(10*i);
   Glow(0,0,96,96,cyan,69);
   using(var p=new Pen(C(cyan,154),3))g.DrawEllipse(p,-83,-83,166,166);
   for(int j=0;j<6;j++){
    using(var p=new Pen(C(white),4))g.DrawArc(p,-84,-84,168,168,0,24);
    L(cyan,3,73,-42,73,42,140);L(white,4,73,0,82,0);
    g.RotateTransform(60);
   }
  }Save("barrier");
  Begin(96*9,96);
  string[] ink={"FFCA40","FF7926","37FF9F",cyan,"CC7BFF",cyan,gold,"5EFFBE","94D7FF"};
  for(int j=0;j<9;j++){
   g.ResetTransform();g.TranslateTransform(48+96*j,48);string a=ink[j];
   Glow(0,0,47,47,a,100);
   if(j<2)for(int k=-1;k<=1;k++)L(a,10,-20,k*9,25,j==0?k*9:k*30);
   if(j==2)P(a,-30,-13,9,-13,31,0,9,13,-30,13,-21,0);
   if(j==3 || j==8){L(a,23,-32,0,32,0);L(white,6,-32,0,32,0);}
   if(j==4){L(a,9,-34,0,34,0);L(a,7,-23,16,17,16);L(a,7,-23,-16,17,-16);}
   if(j==5)for(int k=-1;k<2;k++){L(a,8,k*19-13,-24,k*19+5,0);L(a,8,k*19+5,0,k*19-13,24);}
   if(j==6)for(int k=0;k<8;k++){L(a,8,10,0,31,0);g.RotateTransform(45);}
   if(j==7){P(a,-30,-24,0,-32,30,-24,23,10,0,34,-23,10);P(dark,-20,-17,0,-21,20,-17,14,6,0,21,-14,6);}
  }Save("icons");
  Begin(64*7,64);
  for(int i=0;i<7;i++){
   string c=i==5?"FF2044":i==6?"FF34C7":ink[i];int x=32+i*64;
   Glow(x,32,31,31,c);Glow(x,32,16,26,c);
   L(c,12,x,21,x,43);L(white,6,x,24,x,39);
  }Save("bolts");
  Begin(128,64);
  for(int x=0;x<128;x++){
   double u=Math.Abs((x%64)-31.5)/32;
   string col=x<64?cyan:"9069FF";
   L(col,1,x,0,x,64,(int)(255*(1-u)*(1-u)));
   if(u<.15)L(white,1,x,0,x,64);
  }Save("beams");
 }
 static double Hash(int x,int y){
  uint h=unchecked((uint)(x*171019+y*1376312589));h=unchecked((h^(h>>13))*1274126177u);return (h^(h>>16))/4294967296.0;
 }
 static double N(double x,double y){
  int u=(int)Math.Floor(x),v=(int)Math.Floor(y);x-=u;y-=v;x=x*x*(3-2*x);y=y*y*(3-2*y);
  return (Hash(u,v)*(1-x)+Hash(u+1,v)*x)*(1-y)+(Hash(u,v+1)*(1-x)+Hash(u+1,v+1)*x)*y;
 }
 static int V(double x){return Math.Min(255,(int)Math.Max(0,x));}
 static void Space(){
  Begin(1280,1024);
  for(int j=0;j<1024;j++)for(int i=0;i<1280;i++){
   double x=i/1280.0,y=j/1024.0,z=0,amp=1;
   for(int k=3;k<=384;k*=2){z+=amp*(N(x*k,y*k)-.5);amp*=.6;}
   double f=Math.Exp(-Math.Pow((y+.77*x-1.02+z*.41)*4,2))*(.67+z);
   double dx=x-.91,dy=(y-1.28)*.8,d=Math.Sqrt(dx*dx+dy*dy),rim=Math.Exp(-Math.Abs(d-.60)*30);
   double b=21+f*140+rim*168,gc=10+f*50+rim*127,r=4+f*64+rim*60;
   if(d<.6){b=34+rim*(180+z*100);gc=15+rim*(125+z*120);r=6+rim*60;}
   double p=Math.Exp(-Math.Abs(d-.60)*350);b+=p*170;gc+=p*180;r+=p*160;
   bmp.SetPixel(i,j,Color.FromArgb(V(r),V(gc),V(b)));
  }
  for(int k=0;k<1600;k++){
   int x=rand.Next(1280),y=rand.Next(1024);if(Math.Pow(x/1280.0-.91,2)+Math.Pow(y/1280.0-.8*1.28,2)<.36)continue;
   int a=rand.Next(45,220);L(ice,1,x,y,x+1,y+1,a);
   if(k%28==0){Glow(x,y,9,9,cyan,120);L(white,1,x-3,y,x+3,y);L(white,1,x,y-4,x,y+4);}
  }Save("orbit");
 }
 public static void Fleet(){
  Directory.CreateDirectory("assets");
  Begin(256*6,256);
  string[] paint={blue,"09BFA9","FF802F","F53155","9ADD34","9A64FC"};
  string[] lights={cyan,"67FFF2","FFDA67","FFA444","E3FF89","FF8EFF"};
  for(int i=0;i<6;i++){
   g.ResetTransform();g.TranslateTransform(128+256*i,128);
   if(i==0){Jet();continue;}
   string a=paint[i],b=lights[i];
   int wing=new[]{0,82,113,94,110,116}[i], tip=new[]{0,85,-34,36,-56,24}[i];
   int nose=new[]{0,-118,-81,-97,-83,-103}[i];
   foreach(int s in new[]{1,-1}){
    var t=g.Save();g.ScaleTransform(s,1);
    P(dark,0,-54,wing-22,tip-17,wing,tip-39,wing-3,tip+27,35,83,0,69);
    P(steel,5,-43,wing-16,tip-7,wing-4,tip-26,wing-9,tip+18,35,73,6,53);
    P(a,16,-34,wing-17,tip-8,wing-10,tip+9,38,47,13,36);
    P(white,18,-34,wing-18,tip-11,wing-12,tip,40,-1);
    L(b,3,49,44,wing-14,tip+13);
    if(i==2 || i==4){
     int x=i==2?79:81, y=i==2?7:-24;
     var v=g.Save();g.TranslateTransform(x,y);
     P(dark,-25,-42,4,-72,25,-48,23,48,0,71,-22,46);
     P(a,-18,-39,5,-63,19,-44,17,39,0,62,-16,44);
     P(ice,3,-58,18,-43,14,25,2,3);
     P(dark,-12,-22,1,-34,9,-12,8,26,-12,39);
     for(int j=0;j<4;j++)L(b,5,-9,-8+10*j,5,-14+10*j);
     if(i==4){Glow(0,-8,29,34,b);L(white,6,0,-22,0,3);}
     g.Restore(v);
    }
    if(i==3){
     P(dark,29,65,38,-79,52,-114,66,-76,65,70);
     P(a,36,59,43,-76,51,-101,61,-73,60,56);
     P(ice,51,-101,62,-74,58,19,50,-12);
     L(dark,9,49,-72,49,12);L(b,4,49,-67,49,22);
     Glow(49,-75,20,22,b);
    }
    if(i==5){
     P(dark,42,62,58,-15,108,-83,89,6,73,51);
     P(a,50,57,63,-14,101,-68,84,7,68,47);
     P(ice,52,50,68,-17,101,-68,75,-11);
     L(b,3,80,12,99,-54);
     Glow(70,9,19,28,b);
    }
    if(i==1){
     P(a,37,27,53,-47,61,37,87,103);
     P(ice,51,-37,52,27,81,95,43,34);
     L(b,3,31,35,60,91);
    }
    P(dark,0,nose,23,-49,35,8,42,78,16,91,0,61);
    P(a,0,nose+9,19,-45,28,4,37,73,19,79,0,55);
    P(s<0?white:ice,0,nose+10,19,-38,25,6,14,41,0,55);
    P(steel,11,30,30,9,36,63,21,54);
    P(dark,0,-46,13,-19,12,12,0,33);
    P(a,0,-38,9,-14,0,23);
    L(b,4,0,-30,5,0);L(b,5,17,81,34,78);
    for(int j=0;j<3;j++)L(dark,3,21,33+j*7,30,26+j*7);
    g.Restore(t);
   }
   Glow(0,-12,14,26,b);L(white,3,0,-27,0,0);
  }Save("fleet");
 }
 public static void Build(){Directory.CreateDirectory("assets");Ships();Effects();Space();Fleet();}
}

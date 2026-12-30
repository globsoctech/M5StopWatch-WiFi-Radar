#pragma once
#include "model.h"
#include "glyphs.h"
namespace wave {
using Col=uint16_t;
inline Col rgb(int v){return ((v>>8)&0xf800)|((v>>5)&0x7e0)|((v>>3)&31);}
static const Col ink=rgb(0x050b13),paper=rgb(0xf4faff),soft=rgb(0xacc0d5),panel=rgb(0x19293b),line=rgb(0x283c50),cyan=rgb(0x58d8ff),mint=rgb(0x38f5ad),gold=rgb(0xffd771),coral=rgb(0xff655d);
inline Col mix(Col a,Col b,int t){
  unsigned u=256-t;
  return ((((a>>11)*u+(b>>11)*t+128)>>8)<<11)
     | (((((a>>5)&63)*u+((b>>5)&63)*t+128)>>8)<<5)
     | (((a&31)*u+(b&31)*t+128)>>8);
}
inline Col heat(int r){
  if(!r)return soft;
  return r>=-60?mix(rgb(0xacfc63),mint,lim((r+60)*16,0,255)):r>=-72?mix(gold,rgb(0xacfc63),(r+72)*21):mix(coral,gold,lim((r+85)*19,0,255));
}
struct View{
  void language(const App&a,int x,int y){
    pill(x-35,y,64,46,"PL",a.en?panel:mint,a.en?paper:ink);
    pill(x+35,y,64,46,"EN",a.en?mint:panel,a.en?ink:paper);
  }
  Col *p;
  void px(int x,int y,Col c,int a=255){
    if((unsigned)x>=466||(unsigned)y>=466||a<=0)return;
    Col &v=p[y*466+x]; v=a>=255?c:mix(v,c,a);
  }
  void box(int x,int y,int w,int h,Col c,int r=0){
    for(int j=0;j<h;j++){
      if((unsigned)(j+y)>=466)continue;
      float dy=j<r?r-j-.5f:j>=h-r?j+.5f-h+r:0;
      float cut=dy?r-sqrtf(r*r-dy*dy):0;
      int off=int(cut);int start=lim(x+off,0,466),end=lim(x+w-off,0,466);
      for(int i=start;i<end;i++)p[(j+y)*466+i]=c;
      
    }
  }
  void disc(float x,float y,float r,Col c,int alpha=255){
    int d=ceilf(r+1);
    for(int j=int(y)-d;j<=int(y)+d;j++)
      for(int i=int(x)-d;i<=int(x)+d;i++){
        float ds=(i-x)*(i-x)+(j-y)*(j-y);
        if(ds<(r+.5f)*(r+.5f))px(i,j,c,ds<(r-.5f)*(r-.5f)?alpha:int((r+.5f-sqrtf(ds))*alpha));
      }
  }
  void stroke(float x,float y,float X,float Y,float width,Col c){
    float dx=X-x,dy=Y-y;int n=1+int(fmaxf(fabsf(dx),fabsf(dy))*1.15f);
    for(int i=0;i<=n;i++)disc(x+dx*i/n,y+dy*i/n,width/2,c);
  }
  void polar(float deg,float r,float R,float w,Col c){
    float sn=sinf(deg*rad),cs=cosf(deg*rad);
    stroke(233+sn*r,233-cs*r,233+sn*R,233-cs*R,w,c);
  }
  int label(int x,int y,int size,const char*s,Col c,int maxW=460,int spacing=0){
    const Glyph *g=g21;const uint8_t *data=p21;
    #define USEFONT(Z) if(size==Z){g=g##Z;data=p##Z;}
    USEFONT(17) USEFONT(25) USEFONT(32) USEFONT(110)
    #undef USEFONT
    const Glyph* run[70];int n=0,w=0;
    auto t=(const unsigned char*)s;
    while(*t&&n<64){
      unsigned ch=*t++;
      if(ch>=128){
        if(ch>=192&&ch<224&&(*t&192)==128)ch=(ch&31)*64+(*t++&63);
        else {while((*t&192)==128)t++;ch='?';}
      }
      int i=(size==110?(ch=='-'?10:lim((int)ch-48,0,9)):ch>=32&&ch<=126?int(ch)-32:31);
      if(ch>126&&size!=110)for(int j=95;j<int(sizeof(g21)/sizeof(*g21));j++)if(g[j].code==ch)i=j;
      if(w+g[i].adv>maxW&&size!=110){
        while(n&&w+3*g[14].adv>maxW)w-=run[--n]->adv+spacing;
        for(int k=0;k<3;k++){run[n++]=&g[14];w+=g[14].adv;}break;
      }
      run[n++]=g+i;w+=g[i].adv+spacing;
    }
    x-=(w-spacing)/2;y+=int(size*.35f);
    for(int k=0;k<n;k++){
      const Glyph &a=*run[k];const uint8_t *b=data+a.offset;
      for(int j=0;j<a.h;j++)for(int i=0;i<a.w;i++){
        int v=*b++;if(v>4)px(x+i+a.x,y+j+a.y,c,v);
      }
      x+=a.adv+spacing;
    }
    return w;
  }
  void pill(int x,int y,int w,int h,const char*s,Col bg=panel,Col fg=paper,int fs=21){
    box(x-w/2,y-h/2,w,h,bg,h/2);label(x,y,fs,s,fg,w-10);
  }
  void wifi(int x,int y,Col c){
    disc(x,y+10,3,c);
    for(int r=10;r<=24;r+=7)for(int i=-45;i<=45;i+=3)disc(x+r*sinf(i*rad),y+11-r*cosf(i*rad),1.55,c);
  }
  void sound(int x,int y,int level){
    Col a=level?mint:soft;
    box(x-15,y-5,7,11,a);
    for(int j=0;j<8;j++)box(x-10+j,y-5-j,1,11+2*j,a);
    if(!level){stroke(x+4,y-5,x+14,y+5,2.6,a);stroke(x+14,y-5,x+4,y+5,2.6,a);}
    else for(int r=8;r<=level*5+4;r+=5)for(int i=-43;i<=43;i+=4)disc(x+r*cosf(i*rad),y+r*sinf(i*rad),1.35,a);
  }
  void header(const App&a){
    char b[16]; if(a.battery<0)strcpy(b,"--");else snprintf(b,sizeof b,"%d%%",a.battery);
    box(202,45,24,13,soft,3);box(204,47,20,9,ink,1);box(227,49,2,5,soft);
    if(a.battery>0)box(205,48,(a.battery*18+99)/100,7,a.battery<16?coral:mint,1);
    label(255,51,17,b,a.battery>=0&&a.battery<16?coral:paper);
    if(a.charging){
      stroke(192,43,185,52,2.5,mint);stroke(185,52,193,52,2.5,mint);stroke(193,52,186,61,2.5,mint);
    }
  }
  void ring(const Signal&s,bool large){
    int last=s.r?lim(int(s.strength()*99+.5f),0,99):-1;
    Col h=heat(s.r);
    for(int i=0;i<100;i++){
      float d=-178.2f+3.6f*i;
      float low=large?(i%5?212:206):218;
      polar(d,low,226,large?6.6f:5.4f,i<=last?h:line);
    }
    if(s.r){
      float d=(-178.2f+3.6f*last)*rad;
      int x=233+219*sinf(d),y=233-219*cosf(d);
      disc(x,y,12,h,55);disc(x,y,8,paper);disc(x,y,4,ink);
    }
  }
  void gauge(App&a){
    Signal&s=a.sig;int r=s.r;Col h=heat(r);char b[64];
    ring(s,true);
    header(a);label(233,86,25,a.net,paper,268);
    wifi(233,126,h);
    if(r)snprintf(b,sizeof b,"%d",r);else strcpy(b,"--");
    label(230,198,110,b,paper,340,0);
    label(233,263,17,"dBm",soft,100,1);
    const char *quality=!r?a.tr("Szukam sygnału","Searching"):r>=-52?a.tr("Znakomity","Excellent"):r>=-62?a.tr("Bardzo dobry","Very good"):r>=-70?a.tr("Dobry","Good"):r>=-78?a.tr("Słaby","Weak"):a.tr("Bardzo słaby","Very weak");
    label(233,298,25,a.speaker?quality:a.tr("Błąd głośnika","Speaker error"),h);
    for(int i=0;i<23;i++)disc(89+i*5.7f,348,1.1f,line);
    int prev=0;
    int from=s.n>23?s.n-23:0;
    for(int i=from;i<s.n;i++){
      int x=89+(23-s.n+i)*6,y=358-lim(s.hist[i]+90,0,55)*35/55;
      box(x,y,3,363-y,mix(ink,h,40),1);
      if(i>from)stroke(x-6,prev,x,y,2.5f,h);
      prev=y;if(i==s.n-1)disc(x,y,4.5f,paper);
    }
    pill(305,347,148,47,a.tr("Test łącza","Speed test"),panel,cyan);
    int trend=s.trend();
    if(trend){
      int x=370,y=298,k=-trend;
      stroke(x,y-9*k,x,y+9*k,3,h);stroke(x-6,y+3*k,x,y+10*k,3,h);stroke(x+6,y+3*k,x,y+10*k,3,h);
    }
  }
  void controls(const App&a){
    disc(149,399,26,panel);sound(149,399,a.vol);
    pill(233,401,104,52,a.page==MAP?a.tr("Miernik","Meter"):a.tr("Mapa","Map"),mint,ink);
    disc(317,399,26,panel);
    for(int i=-1;i<=1;i++)disc(317+i*9,399,2.35f,paper);
  }
  void map(App &a){
    bool edit=a.page==EDIT;auto &t=a.track;auto &sc=a.scale;if(!edit)sc.fit(t);
    char b[64];header(a);
    if(edit)label(233,82,21,a.tr("Dotknij swojej pozycji","Tap your position"),paper);
    else{
      if(a.sig.r)snprintf(b,sizeof b,"%d dBm",a.sig.r);else strcpy(b,a.tr("Brak sygnału","No signal"));
      label(157,86,25,b,heat(a.sig.r));
      if(t.best>=0)snprintf(b,sizeof b,"TOP %d",int(lroundf(t.t[t.best].mean)));else strcpy(b,"TOP --");
      label(311,86,25,b,gold);
    }
    box(39,112,388,211,rgb(0x0c1825),38);
    float u=sc.unit;int d=lim(int(u)-2,2,29);
    int inc=1;while(u*inc<12)inc++;
    int ox=sc.gridX(58),oy=sc.gridY(129);
    for(int j=oy;sc.Y(j)<314;j+=inc)for(int i=ox;sc.X(i)<412;i+=inc)disc(sc.X(i),sc.Y(j),1.35,line);
    for(int i=0;i<t.count;i++){
      Tile &v=t.t[i];int x=sc.X(v.x),y=sc.Y(v.y);
      Col h=heat(lroundf(v.mean));
      box(x-d/2,y-d/2,d,d,mix(ink,h,v.count>=2?230:155),d/4);
    }
    if(t.best>=0){
      int x=sc.X(t.t[t.best].x),y=sc.Y(t.t[t.best].y);
      disc(x,y,12,ink);disc(x,y,10,gold);disc(x,y,7,ink);
      for(int i=0;i<5;i++){float z=i*1.256637f;stroke(x,y,x+4*sinf(z),y-4*cosf(z),3,gold);}
    }
    int x=sc.X(edit?a.editX:t.ix()),y=sc.Y(edit?a.editY:t.iy());
    float z=(edit?a.editYaw:t.yaw)*rad;
    bool top=t.best>=0&&sc.X(t.t[t.best].x)==x&&sc.Y(t.t[t.best].y)==y;
    if(top){disc(x,y,16,gold);disc(x,y,13,ink);}else disc(x,y,18,cyan,55);disc(x,y,11,paper);disc(x,y,8,rgb(0x1971ef));
    for(int i=-1;i<=1;i+=2)stroke(x+sinf(z)*19,y-cosf(z)*19,x+sinf(z+i*.46f)*13,y-cosf(z+i*.46f)*13,3.5,paper);
    if(edit){
      pill(136,352,104,50,"-90°",panel,cyan);pill(330,352,104,50,"+90°",panel,cyan);
      pill(233,409,163,52,a.tr("Wznów","Resume"),mint,ink);
    }else{
      if(t.count==500)strcpy(b,a.tr("Pełna mapa","Map full"));else if(a.manual)strcpy(b,a.tr("Ręcznie","Manual"));else {
        int n=t.steps;
        const char *fmt=a.en?(n==1?"%d step":"%d steps"):(n==1?"%d krok":n%10>=2&&n%10<=4&&(n%100<12||n%100>14)?"%d kroki":"%d kroków");
        snprintf(b,sizeof b,fmt,n);
      }
      label(159,349,21,b,soft);pill(307,349,130,42,a.manual?a.tr("Pozycja","Position"):a.tr("Koryguj","Adjust"),panel,cyan);
    }
  }
  void test(App&a){
    char b[64];
    if(a.page==KEYS){
      label(233,55,21,a.tr("Hasło Wi-Fi","Wi-Fi password"),paper);
      snprintf(b,sizeof b,"%d / 63",a.used);
      pill(233,94,226,42,b,panel,soft,17);
      label(233,128,17,a.used?a.tr("Do wyłączenia zegarka","Cleared on restart"):a.tr("Puste dla sieci otwartej","Leave blank for open Wi-Fi"),cyan);
      for(int i=0;i<30;i++){
        char k[]={keys[a.bank][i],0};
        if(*k&&*k!=' ')pill(83+60*(i%6),166+42*(i/6),55,39,k,panel,paper,25);
      }
      pill(117,378,76,46,mode[(a.bank+1)%4],panel,cyan,17);
      pill(202,378,84,46,a.tr("Spacja","Space"),panel,paper,17);
      pill(277,378,56,46,"<",panel,gold);
      pill(343,378,64,46,"OK",mint,ink);
      label(233,427,17,a.tr("Anuluj","Cancel"),soft);
      if(a.used&&a.ms-a.typed<800){char v[]={a.key[a.used-1],0};label(301,94,21,v,gold);}
      return;
    }
    header(a);
    label(233,86,25,a.net,paper,285);
    label(233,128,17,a.tr("TEST ŁĄCZA   /   Mb/s","SPEED TEST   /   Mbps"),cyan,344,1);
    int values[]={a.down,a.up};
    for(int i=0;i<2;i++){
      int x=143+180*i;Col c=i?cyan:mint;
      label(x,184,21,i?a.tr("Wysyłanie","Upload"):a.tr("Pobieranie","Download"),soft);
      if(values[i]<0)strcpy(b,"--");else snprintf(b,sizeof b,a.tr("%d,%02d","%d.%02d"),values[i]/100,values[i]%100);
      label(x,236,32,b,c);
      int dy=i?-1:1;
      stroke(x,151-dy*7,x,151+dy*6,2.5,c);
      for(int j=-1;j<=1;j+=2)stroke(x,151+dy*6,x+j*5,151+dy,2.5,c);
    }
    box(232,172,2,82,line);
    const char* status[]={a.tr("Cloudflare  /  ok. 1,5 MB","Cloudflare  /  ~1.5 MB"),a.tr("Łączenie z Wi-Fi","Connecting to Wi-Fi"),a.tr("Synchronizacja czasu","Syncing time"),a.tr("Pobieranie","Download"),a.tr("Wysyłanie","Upload"),a.tr("Test zakończony","Test complete"),a.tr("Sprawdź hasło i sieć","Check Wi-Fi and password"),a.tr("Brak czasu z sieci","Time sync failed"),a.tr("Błąd pobierania","Download failed"),a.tr("Błąd wysyłania","Upload failed"),a.tr("Przerwano","Cancelled"),a.tr("Za mało pamięci","Low memory")};
    label(233,289,21,status[a.phase],a.phase>=6?gold:soft);
    if(a.running){
      box(106,335,254,10,line,5);box(106,335,lim(a.progress*254/100,10,254),10,cyan,5);
      pill(233,391,156,50,a.tr("Przerwij","Cancel"),panel,paper);
    }else{
      pill(233,348,222,56,a.haveKey?(a.phase?a.tr("Powtórz test","Test again"):a.tr("Uruchom test","Start test")):a.tr("Podaj hasło","Enter password"),mint,ink);
      if(a.haveKey){pill(174,405,106,45,a.tr("Hasło","Password"),panel,cyan,17);pill(292,405,107,45,a.tr("Wróć","Back"),panel,paper,17);}
      else label(233,410,21,a.tr("Wróć","Back"),soft);
    }
  }

  void paint(App &a){
    for(int i=0;i<466*466;i++)p[i]=ink;
    if(a.page==KEYS||a.page==SPEED){test(a);return;}
    if(a.page==GAUGE){gauge(a);controls(a);return;}
    if(a.page==MAP||a.page==EDIT){map(a);if(a.page==MAP){controls(a);ring(a.sig,false);}return;}
    header(a);
    if(a.page==CHOOSE){
      label(233,89,32,a.tr("Wybierz sieć","Select Wi-Fi"),paper);label(233,126,17,a.nets>3?a.tr("2,4 GHz   /   Przewiń","2.4 GHz   /   Scroll"):a.tr("WI-FI   /   2,4 GHz","WI-FI   /   2.4 GHz"),cyan,300,2);
      for(int i=0;i<3&&a.offset+i<a.nets;i++){
        int y=183+68*i;
        box(66,y-30,334,60,panel,26);wifi(103,y,mint);label(242,y,21,a.names[a.offset+i],paper,219);
        stroke(364,y-6,370,y,3,soft);stroke(370,y,364,y+6,3,soft);
      }
      if(!a.nets)label(233,235,21,a.tr("Brak widocznych sieci","No networks found"),soft);
      pill(159,385,126,46,a.tr("Odśwież","Refresh"),panel,cyan);language(a,300,385);
      if(a.nets>3){
        
        box(411,168,4,161,line,2);box(411,168+a.offset*161/a.nets,4,483/a.nets,mint,2);
      }
    }else if(a.page==SEARCH||a.page==CAL){
      bool cal=a.page==CAL;int n=cal?a.calPct:int(a.ms/32%100);
      for(int i=0;i<100;i++)polar(i*3.6f,207,217,4,cal?(i<n?mint:line):mix(line,mint,((i+100-n)%100)*255/100));
      wifi(233,119,mint);label(233,186,32,cal?a.tr("Kalibracja","Calibrating"):a.tr("Radar Wi-Fi","Wi-Fi Radar"),paper);
      label(233,240,21,cal?(a.imu?a.tr("Trzymaj poziomo, bez ruchu","Hold flat and still"):a.tr("Brak czujnika ruchu","Motion sensor unavailable")):a.tr("Szukam sieci 2,4 GHz","Looking for 2.4 GHz Wi-Fi"),soft);
      label(233,277,21,cal?a.tr("Góra ekranu wskazuje przód","Point the top edge forward"):"",soft);
      if(cal)pill(233,352,198,54,a.tr("Tryb ręczny","Manual mode"),panel,cyan);
      else label(233,330,21,a.en?"by globsoctech.com":"Autor: globsoctech.com",mint);
    }else if(a.page==OPTIONS){
      label(233,85,17,a.en?"by globsoctech.com":"Autor: globsoctech.com",soft);
      language(a,233,130);
      const char *v[]={a.tr("Dźwięk wyłączony","Sound off"),a.tr("Dźwięk cichy","Low volume"),a.tr("Dźwięk średni","Medium volume"),a.tr("Dźwięk głośny","High volume")};
      pill(233,187,300,48,v[a.vol],panel,mint);
      pill(233,242,300,48,!a.imu?a.tr("Brak czujnika","No motion sensor"):a.manual?a.tr("Kroki ręczne","Manual position"):a.tr("Kroki automatyczne","Auto step tracking"));
      pill(233,297,300,48,a.tr("Nowa mapa","New map"),panel,gold);
      pill(233,352,270,48,a.tr("Zmień sieć","Change network"),panel,cyan);
      label(233,407,21,a.tr("Wróć","Back"),soft);
    }else{
      label(233,148,32,a.tr("Nowa mapa?","New map?"),paper);
      label(233,205,21,a.tr("Poprzednie punkty znikną.","Current readings will be lost."),soft);
      pill(233,278,234,58,a.tr("Zacznij od nowa","Start over"),gold,ink);
      pill(233,354,180,56,a.tr("Anuluj","Cancel"));
    }
  }
};
}

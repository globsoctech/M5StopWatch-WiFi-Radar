#pragma once
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
namespace wave {
constexpr float rad=0.01745329252f;
template<class T> T lim(T v,T lo,T hi){return v<lo?lo:v>hi?hi:v;}
struct Signal {
  int r=0,hist[45]={},n=0,miss=0;
  float avg=0;
  void sample(int s){
    if(s>=0||s< -110){ if(++miss>=3){r=0;n=0;avg=0;}return; }
    miss=0;avg=r?avg*.54f+s*.46f:s;r=lroundf(avg);
    if(n==45){memmove(hist,hist+1,44*sizeof(int));n--;}
    hist[n++]=r;
  }
  int trend() const{
    if(n<6)return 0;
    int delta=hist[n-1]+hist[n-2]-hist[n-5]-hist[n-6];
    return delta>=6?1:delta<=-6?-1:0;
  }
  float strength()const{return r?lim((r+90)/50.f,0.f,1.f):0;}
  int period()const{return int(1350-1210*strength());}
  int pitch()const{return int(520+1420*strength());}
};
struct Tile{int16_t x,y;float mean;int count;};
struct Track{
  Tile t[500];int count=0,best=-1,steps=0;
  float x=0,y=0,yaw=0;
  int ix()const{return lroundf(x);}
  int iy()const{return lroundf(y);}
  void clear(){count=steps=0;best=-1;x=y=yaw=0;}
  void walk(){x+=sinf(yaw*rad);y-=cosf(yaw*rad);steps++;}
  void record(int db){
    if(!db)return;
    int j=0;
    for(;j<count;j++)if(t[j].x==ix()&&t[j].y==iy())break;
    if(j==count){
      if(count==500)return;
      t[count++]={(int16_t)ix(),(int16_t)iy(),0,0};
    }
    Tile &a=t[j]; a.mean+=(db-a.mean)/lim(++a.count,1,12);
    best=-1;
    for(int k=0;k<count;k++)
      if(t[k].count>=2&&(best<0||t[k].mean>t[best].mean))best=k;
  }
};
struct Motion{
  float bias=0,acc=0,base=1;
  int still=0; bool ready=false,armed=false;
  uint32_t last=0,low=0;
  bool update(float ax,float ay,float az,float gx,float gy,float gz,float dt,uint32_t now,Track& tr){
    float g=sqrtf(ax*ax+ay*ay+az*az);
    if(g<.25f||g>3.f)return false;
    float z=(ax*gx+ay*gy+az*gz)/g;
    if(!ready){
      if(fabsf(g-1)>.075f||fabsf(gx)+fabsf(gy)+fabsf(gz)>9){still=0;bias=0;return false;}
      bias+=z;
      if(++still>=80){bias/=still;ready=true;base=g;last=now;}
      return false;
    }
    float drift=z-bias;
    if(fabsf(g-1)<.02f && fabsf(drift)<.75f)bias+=.004f*drift;
    if(fabsf(drift)>.65f)tr.yaw-=drift*lim(dt,0.f,.08f);
    if(tr.yaw>180)tr.yaw-=360;if(tr.yaw< -180)tr.yaw+=360;
    float f=lim(26*dt,.05f,.95f);
    base+=(g-base)*lim(dt*2.5f,0.f,.3f);
    acc+=f*(g-base-acc);
    if(acc<-.047f&&!armed){armed=true;low=now;}
    if(armed&&now-low>470)armed=false;
    if(armed&&acc>.065f&&now-low>35&&now-last>315){
      armed=false;last=now;tr.walk();return true;
    }
    return false;
  }
};
struct Scale{
  float cx,cy,unit;
  void fit(const Track& t){
    int x0=t.ix(),x1=x0,y0=t.iy(),y1=y0;
    for(int i=0;i<t.count;i++){
      int x=t.t[i].x,y=t.t[i].y;
      if(x<x0)x0=x;if(x>x1)x1=x;if(y<y0)y0=y;if(y>y1)y1=y;
    }
    cx=(x0+x1)*.5f;cy=(y0+y1)*.5f;
    unit=fminf(30,fminf(320.f/(1+x1-x0),174.f/(1+y1-y0)));
  }
  int X(int x)const{return 233+lroundf((x-cx)*unit);}
  int Y(int y)const{return 218+lroundf((y-cy)*unit);}
  int gridX(int x)const{return lroundf((x-233)/unit+cx);}
  int gridY(int y)const{return lroundf((y-218)/unit+cy);}
};
enum Page {SEARCH,CHOOSE,CAL,GAUGE,MAP,EDIT,OPTIONS,RESET,SPEED,KEYS};
static const char* const keys[]={"abcdefghijklmnopqrstuvwxyz    ","ABCDEFGHIJKLMNOPQRSTUVWXYZ    ","1234567890!@#$%^&*()-_=+[]{};:",R"KEY(,.?/|~`<>'"\!@#$%^&*()01234567)KEY"};
static const char* const mode[]={"abc","ABC","123","#+="};
struct App{
  bool en=false;
  const char *tr(const char* pl,const char* english)const{return en?english:pl;}
  int languageAt(int x,int y)const{
    int mid=page==CHOOSE?300:233,cy=page==CHOOSE?385:130;
    if((page!=CHOOSE&&page!=OPTIONS)||y<cy-24||y>cy+24||x<mid-67||x>mid+67)return -1;
    return x>=mid?1:0;
  }
  char key[65]={};int used=0,bank=0;uint32_t typed=0;
  bool haveKey=false;
  volatile bool running=false,cancel=false;
  volatile int phase=0,progress=0,down=-1,up=-1;
  void forget(){memset(key,0,sizeof key);haveKey=false;bank=used=0;phase=0;down=up=-1;}

  Page page=SEARCH,back=GAUGE; Signal sig;Track track;Motion motion;Scale scale;
  char names[36][33]={},net[33]={};
  int channels[36]={},nets=0,offset=0,battery=-1,vol=0,calPct=0;
  bool charging=false,imu=false,manual=false,speaker=true;
  uint32_t ms=0; int editX=0,editY=0;float editYaw=0;
  void edit(){
    scale.fit(track);editX=track.ix();editY=track.iy();editYaw=track.yaw; page=EDIT;
  }
  void apply(){
    track.x=editX;track.y=editY;track.yaw=editYaw;
    motion.armed=false;motion.acc=0;motion.last=ms;page=MAP;
  }
  void reset(){track.clear();motion=Motion();sig=Signal();manual=!imu;page=CAL;}
};
}

#include <M5Unified.h>
#include <WiFi.h>
#include <Preferences.h>
#include <esp_wifi.h>
#include <time.h>
#include "view.h"
using namespace wave;
App app;
View ui;
#include "link.h"

bool dirty=true,scanning=false,chooseScan=false,needList=true,waiting=false,dimmed=false;
int chan=0,offsetX=0,offsetY=0,rememberVol=1;
uint32_t nextScan=0,lastPaint=0,lastTouch=0,lastMotion=0,beep=0,batt=0,calStart=0,alive=0,settle=0;
bool active(){return app.page==GAUGE||app.page==MAP;}
void displayNow(){
  ui.paint(app);
  M5.Display.pushImage(offsetX,offsetY,466,466,reinterpret_cast<const lgfx::rgb565_t*>(ui.p));
  M5.Display.display();lastPaint=millis();dirty=false;
}
void calibrate(){
  app.motion=Motion();app.page=CAL;app.calPct=0;calStart=app.ms;dirty=true;
}
void startList(){
  app.forget();app.page=SEARCH;app.offset=app.nets=0;app.net[0]=0;
  app.track.clear();app.sig=Signal();needList=true;nextScan=app.ms;dirty=true;
}
void choose(int index){
  if(index<0||index>=app.nets)return;
  strcpy(app.net,app.names[index]);chan=app.channels[index];app.reset();
  if(app.manual)app.page=GAUGE;else calibrate();
  nextScan=app.ms;dirty=true;
}
void receive(int n){
  int best=-120,ch=chan;
  for(int i=0;i<n;i++){
    String name=WiFi.SSID(i);
    if(!name.length()||name.length()>32)continue;
    if(chooseScan){
      int j=0;while(j<app.nets&&name!=app.names[j])j++;
      if(j<app.nets||j>=36)continue;
      name.toCharArray(app.names[j],33);app.channels[j]=WiFi.channel(i);app.nets++;
    }else if(name==app.net&&WiFi.RSSI(i)>best){
      best=WiFi.RSSI(i);ch=WiFi.channel(i);
    }
  }
  WiFi.scanDelete();
  if(chooseScan){needList=false;app.page=CHOOSE;}
  else{
    chan=ch;app.sig.sample(best);
    if(active()&&best>=-110&&int32_t(app.ms-settle)>=0)
      app.track.record(best);
  }
  dirty=true;
}
void network(){
  if(scanning){
    int n=WiFi.scanComplete();
    if(n==WIFI_SCAN_RUNNING)return;
    scanning=false;
    if((chooseScan&&needList)||(!chooseScan&&!needList&&active()))receive(n);
    else WiFi.scanDelete();
    nextScan=app.ms+(needList?0:100);
  }
  if(waiting){
    waiting=false;
    if(!app.cancel){
      if(xTaskCreate(internetTask,"speed",12288,nullptr,1,nullptr)!=pdPASS){app.running=false;app.phase=11;}
    }else {app.running=false;app.phase=10;}
    return;
  }
  if(app.running||(!needList&&!active())||int32_t(app.ms-nextScan)<0)return;
  chooseScan=needList;
  const bool all=needList||app.sig.miss>=3;
  int code=WiFi.scanNetworks(true,false,true,all?165:235,all?0:chan,needList?nullptr:app.net);
  if(code==WIFI_SCAN_RUNNING)scanning=true;
  else {receive(code);nextScan=app.ms+800;}
}
void pollMotion(){
  auto&a=app;uint32_t now=a.ms;
  if(now-lastMotion<10)return;
  float dt=(now-lastMotion)*.001f;lastMotion=now;
  if((!active()&&a.page!=CAL)||a.manual)return;
  if(a.page==CAL&&now-calStart>10000){a.manual=true;a.page=GAUGE;dirty=true;return;}
  int16_t raw[6];
  if(!M5.In_I2C.readRegister(0x68,0x0c,(uint8_t*)raw,12,400000))return;
  if(a.motion.update(raw[0]/8192.f,raw[1]/8192.f,raw[2]/8192.f,
          raw[3]/16.384f,raw[4]/16.384f,raw[5]/16.384f,dt,now,a.track)){
    dirty=true;lastTouch=now;
  }
  if(a.page==CAL){
    a.calPct=a.motion.still*100/80;
    if(a.motion.ready){a.page=GAUGE;dirty=true;}
  }
}
void volume(int v){
  app.vol=v;if(v)rememberVol=v;
  if(v){
    app.speaker=M5.Speaker.begin();if(!app.speaker){app.vol=0;return;}
    M5.Speaker.setVolume(v==1?52:v==2?94:145);
    M5.Speaker.tone(920,55);beep=app.ms;
  }else if(M5.Speaker.isPlaying())M5.Speaker.stop();
}
void touch(int x,int y,int dx,int dy,bool A,bool B){
  auto&a=app;dirty=true;
  bool tap=!A&&!B;
  if(a.page==SEARCH)return;
  const int lang=a.languageAt(x,y);
  if(tap && abs(dy)<18 && lang>=0){
    if(a.en!=bool(lang)){
      a.en=lang;
      Preferences prefs;
      if(prefs.begin("radar",false)){prefs.putBool("english",a.en);prefs.end();}
    }
    return;
  }
  if(a.page==CHOOSE){
    if(A||B||abs(dy)>24){
      int move=A?-1:B?1:dy>0?-1:1;
      a.offset=lim(a.offset+move,0,a.nets>3?a.nets-3:0);
    }else if(y>=361&&y<=409&&x>=96&&x<=222)startList();
    else if(y>=152&&y<349&&x>56&&x<410)choose(a.offset+(y-152)/68);
    return;
  }
  if(a.page==CAL){if(B||(tap&&y>308)){a.manual=true;a.page=GAUGE;}return;}
  if(active()){
    if(A||(tap&&y>=375&&x<181)){volume(a.vol?0:rememberVol);return;}
    if(B||abs(dx)>54||(tap&&y>=375&&x<=286)){a.page=a.page==MAP?GAUGE:MAP;return;}
    if(y>=375||y<=105){a.back=a.page;a.page=OPTIONS;return;}
    if(a.page==GAUGE&&y>=320&&x>=221){a.page=SPEED;return;}
    if(a.page==MAP&&(y>320||a.manual)){a.edit();return;}
    a.page=a.page==GAUGE?MAP:GAUGE;return;
  }
  if(a.page==EDIT){
    if(B||y>=384){a.apply();settle=a.ms+260;}
    else if(A){a.page=MAP;}
    else if(y>=323){a.editYaw+=x<233?-90:90;}
    else if(y>=112&&x>=46&&x<=420){a.editX=a.scale.gridX(x);a.editY=a.scale.gridY(y);}
    return;
  }
  if(a.page==OPTIONS){
    if(B||y>380){a.page=a.back;return;}
    if(A||(y>=161&&y<215))volume((a.vol+1)%4);
    else if(y>=215&&y<270){
      if(a.imu){a.manual=!a.manual;if(!a.manual)calibrate();}
    }else if(y>=270&&y<325)a.page=RESET;
    else if(y>=325)startList();
    return;
  }
  if(a.page==RESET){
    if(tap&&y>240&&y<315){a.reset();if(a.manual)a.page=GAUGE;else calibrate();}
    else a.page=OPTIONS;return;
  }
  if(a.page==SPEED){
    if(a.running){if(B||y>345)a.cancel=true;return;}
    if(B||(y>380&&(!a.haveKey||x>=233))){a.page=GAUGE;a.sig=Signal();nextScan=a.ms;return;}
    if((y>=315&&y<=380)||y>380){
      if(!a.haveKey||y>380){a.forget();a.page=KEYS;}
      else {a.running=true;a.cancel=false;a.progress=0;a.up=a.down=-1;a.phase=1;waiting=true;}
    }
    return;
  }
  if(a.page==KEYS){
    if(B||y>405){a.forget();a.page=SPEED;return;}
    if(A){a.bank=(a.bank+1)%4;return;}
    char c=0;
    if(y>351){
      if(x<159)a.bank=(a.bank+1)%4;
      else if(x<246)c=' ';
      else if(x<309){if(a.used)a.key[--a.used]=0;}
      else {a.haveKey=true;a.page=SPEED;}
    }else if(y>=145&&x>=53&&x<413){
      int i=(y-145)/42*6+(x-53)/60;
      if(i<int(strlen(keys[a.bank]))&&keys[a.bank][i]!=' ')c=keys[a.bank][i];
    }
    if(c&&a.used<63){a.key[a.used++]=c;a.key[a.used]=0;a.typed=a.ms;}
  }
}
void input(){
  static int sx,sy,ex,ey;static bool down=false,skip=false;
  M5.update();auto d=M5.Touch.getDetail();
  bool A=M5.BtnA.wasPressed(),B=M5.BtnB.wasPressed();
  if(d.isPressed()){
    ex=d.x-offsetX;ey=d.y-offsetY;
    if(!down){sx=ex;sy=ey;down=true;skip=dimmed||app.page==SEARCH;}
    lastTouch=app.ms;
  }
  if(A||B){lastTouch=app.ms;if(!dimmed)touch(0,0,0,0,A,B);}
  if(down&&!d.isPressed()){
    down=false;
    if(!skip)touch(ex,ey,ex-sx,ey-sy,false,false);
  }
  bool dim=app.ms-lastTouch>90000&&!app.running;
  if(dim!=dimmed){dimmed=dim;M5.Display.setBrightness(dim?25:165);}
}
void usb(){
  // Only accept a Wi-Fi key when the password keyboard is open, via USB.
  static char buf[144]; static size_t used=0;
  while(Serial.available()){
    int c=Serial.read();if(c=='\r')continue;
    if(c!='\n'){if(used<sizeof(buf)-1)buf[used++]=c;continue;}
    buf[used]=0;
    if(!strcmp(buf,"RADAR?"))Serial.printf("RADAR1 LCD=%dx%d IMU=%d\n",M5.Display.width(),M5.Display.height(),app.imu);
    if(!strncmp(buf,"KEY ",4)&&app.page==KEYS&&used<=67){
      app.forget();strcpy(app.key,buf+4);app.used=used-4;app.haveKey=true;
      app.page=SPEED;dirty=true;Serial.println("RADAR_KEY_OK");
    }
    memset(buf,0,sizeof buf);used=0;
  }
}
void setup(){
  Serial.begin(115200);delay(280);
  auto cfg=M5.config();cfg.fallback_board=m5::board_t::board_M5StopWatch;
  cfg.internal_imu=true;cfg.internal_rtc=false;cfg.internal_mic=false;
  M5.begin(cfg);M5.Display.setBrightness(165);M5.Display.fillScreen(0);
  offsetX=(M5.Display.width()-466)/2;offsetY=(M5.Display.height()-466)/2;
  ui.p=(Col*)ps_malloc(466*466*sizeof(Col));
  if(!ui.p||offsetX<0||offsetY<0){
    M5.Display.drawString("LCD / PSRAM",164,210);
    while(true){Serial.println("RADAR ERROR LCD/PSRAM");delay(1000);}
  }
  Preferences prefs;
  if(prefs.begin("radar",false)){app.en=prefs.getBool("english",false);prefs.end();}
  displayNow();
  auto &bus=M5.In_I2C;
  if(bus.readRegister8(0x68,0,400000)==0x24){
    auto wr=[&](int reg,int value){bus.writeRegister8(0x68,reg,value,400000);delay(4);};
    wr(0x7c,0);wr(0x7d,6);wr(0x41,1);wr(0x40,0xa8);wr(0x43,0);wr(0x42,0xe8);delay(90);
    app.imu=bus.readRegister8(0x68,0x7d,400000)==6;
  }
  WiFi.persistent(false);WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(false);
  esp_wifi_set_country_code("NO",true); // Norway and Poland both use 2.4 GHz channels 1–13
  WiFi.disconnect(false,true);WiFi.setSleep(false);
  app.battery=M5.Power.getBatteryLevel();app.charging=M5.Power.isCharging();lastTouch=millis();
}
void loop(){
  app.ms=millis();input();usb();pollMotion();network();
  if(active()&&app.sig.r&&app.vol&&!app.sig.miss&&app.ms-beep>=uint32_t(app.sig.period())){
    M5.Speaker.tone(app.sig.pitch(),44);beep=app.ms;
  }
  if(app.ms-batt>12000&&!M5.Speaker.isPlaying()){
    int v=M5.Power.getBatteryLevel();if(v>=0&&v<=100)app.battery=v;app.charging=M5.Power.isCharging();batt=app.ms;dirty=true;
  }
  if(app.ms-alive>3000){
    Serial.printf("RADAR1 LCD=%dx%d IMU=%d READY\n",M5.Display.width(),M5.Display.height(),app.imu);
    alive=app.ms;
  }
  bool anim=app.page==CAL||app.page==SEARCH||app.page==KEYS||app.running||app.page==SPEED;
  if((dirty&&app.ms-lastPaint>45)||(anim&&app.ms-lastPaint>150))displayNow();
  delay(3);
}

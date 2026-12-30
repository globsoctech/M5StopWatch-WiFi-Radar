#include "../src/view.h"
#include <cassert>
#include <initializer_list>
#include <cstdlib>
using namespace wave;
static App a; static Col pixels[466*466];static View v={pixels};
void render(Page page,const char *name){
 a.page=page;v.paint(a);
 FILE *f=fopen(name,"wb");fprintf(f,"P6\n466 466\n255\n");
 for(int j=0;j<466;j++)for(int i=0;i<466;i++){
 int c=pixels[j*466+i];if((j-233)*(j-233)+(i-233)*(i-233)>232*232)c=rgb(0x15202e);
 fputc((c>>11)*255/31,f);fputc(((c>>5)&63)*255/63,f);fputc((c&31)*255/31,f);
 }fclose(f);
}
int main(int argc,char**){
 a.en=argc>1;
 for(Page page:{CHOOSE,OPTIONS}){
   a.page=page;int x=page==CHOOSE?300:233,y=page==CHOOSE?385:130;
   assert(a.languageAt(x-35,y)==0 && a.languageAt(x+35,y)==1 && a.languageAt(x,y-40)==-1);
 }
 assert(a.page==OPTIONS && a.languageAt(233,188)==-1);
 assert(strcmp(a.tr("PL","EN"),argc>1?"EN":"PL")==0);

 for(int k=0;k<4;k++)assert(strlen(keys[k])>=30);
 a.charging=true;a.imu=true;a.ms=1700;a.battery=82;a.vol=2;strcpy(a.net,a.en?"Home 2.4G":"Dom 2.4G");
 strcpy(a.names[0],a.en?"Home 2.4G":"Dom 2.4G");strcpy(a.names[1],a.en?"Studio":"Pracownia");strcpy(a.names[2],a.en?"Guest Wi-Fi":"Wi-Fi dla gości");a.nets=5;
 render(CHOOSE,"list.ppm");render(CAL,"cal.ppm");render(SEARCH,"scan.ppm");
 for(int i=0;i<25;i++)a.sig.sample(-79+i*1.41+sin(i)*6);
 a.sig.r=-48;
 render(GAUGE,"meter.ppm");
 for(int x=-6;x<=6;x++)for(int y=-3;y<=3;y++){
 if((x< -3&&y< -1)||(x==1&&y<2)||(x>3&&y>1)||(y<0&&x<1&&x> -3)|| (x==0&&y==3))continue;
 a.track.x=x;a.track.y=y;
 int h=-41-4*sqrt((x-4)*(x-4)+(y+2)*(y+2));
 a.track.record(h);a.track.record(h);a.track.steps++;
 }
 a.track.x=2;a.track.y=-1;a.track.yaw=40;render(MAP,"map.ppm");
 a.edit();render(EDIT,"edit.ppm");
 render(RESET,"reset.ppm");render(OPTIONS,"options.ppm");render(KEYS,"keys.ppm");
 a.down=823;a.up=314;a.haveKey=true;a.phase=5;render(SPEED,"speed.ppm");
 a.sig.sample(-120);a.sig.sample(-120);a.sig.sample(-120);assert(!a.sig.r);
 a.sig.sample(-88);int delay=a.sig.period();for(int i=0;i<10;i++)a.sig.sample(-41);assert(a.sig.period()<delay);
 Track t={};Motion m={};for(int i=0;i<100;i++)m.update(0,0,1,0,0,.4,.01,i*10,t);
 assert(m.ready&&t.steps==0);
 for(int i=0;i<500;i++)m.update(0,0,1-.13*sinf(i*rad*7.2f),0,0,.4,.01,1000+i*10,t);
 printf("steps=%d, y=%.1f\n",t.steps,t.y);assert(t.steps==10);
 for(int i=0;i<100;i++)m.update(0,0,1,0,0,-89.6,.01,6000+i*10,t);
 assert(fabsf(t.yaw-90)<.1);t.walk();assert(t.ix()==1);
 t.record(-65);t.record(-67);t.walk();t.record(-44);assert(t.best==0);t.record(-45);assert(t.best==1);
 for(int i=0;i<650;i++){t.walk();t.record(-80);}assert(t.count==500);
 puts("OK");
}

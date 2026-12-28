// The sticks' dead zone (bozo/native_sticks.h, issue #18): with the game's own dead zone the native axis is 11FA00's
// arithmetic exactly; with a smaller one small pushes count and a full push still gives the game's full value.
#include "native_sticks.h"
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
static int failures=0;
static void check(bool ok,const char *what,int got){if(!ok){std::fprintf(stderr,"FAIL %s (got %d)\n",what,got);++failures;}}
static int game(int raw,int centre,int zone,int limit){   // 11fa80..11faf4
    int v=raw-0x80-centre;const int size=v<0?-v:v;
    if(size<zone)v=0;else v=v>0?v-zone:v+zone;
    if(v>limit)v=limit;if(v<-limit)v=-limit;return v;
}
int main(){
    for(int centre:{0,3,-4})for(int raw=0;raw<256;++raw){const int got=vp2s::stickAxis(uint8_t(raw),int8_t(centre),32,80,32);
        if(got!=game(raw,centre,32,80)){check(false,"game dead zone = 11FA00",got);break;}}
    int a=vp2s::stickAxis(0x81,0,32,80,0);check(a==1,"off: one step counts",a);
    a=vp2s::stickAxis(0x80+10,0,32,80,0);check(a==8,"off: 10 of 128",a);
    a=vp2s::stickAxis(0x80,0,32,80,0);check(a==0,"off: centre",a);
    a=vp2s::stickAxis(0xff,0,32,128,0);check(a==95,"off: full push as the game's (127 - 32)",a);
    a=vp2s::stickAxis(0,0,32,128,0);check(a==-96,"off: full push left as the game's (-128 + 32)",a);
    a=vp2s::stickAxis(0xff,0,32,80,13);check(a==80,"13: full push clamped",a);
    a=vp2s::stickAxis(0x80+12,0,32,80,13);check(a==0,"13: inside the zone",a);
    a=vp2s::stickAxis(0x80+14,0,32,80,13);check(a==1,"13: just past it",a);
    a=vp2s::stickAxis(0x85,5,32,80,0);check(a==0,"trim: the port's centre",a);
    const auto ranged=[](int x,int y,int percent){uint8_t a=uint8_t(x),b=uint8_t(y);vp2s::rangedStick(a,b,percent);return int(a)<<8|b;};
    for(int raw=0;raw<256;++raw)if(const int got=ranged(raw,255-raw,100);got!=(raw<<8|(255-raw))){check(false,"range 100: as it is",got);break;}
    for(int percent:{50,60,70,80,90,100})check(ranged(0x80,0x80,percent)==0x8080,"range: the centre stays",ranged(0x80,0x80,percent));
    a=ranged(0x80-77,0x80,60);check(a==0x0080,"range 60: 60% left is all the way",a);
    a=ranged(0x80+77,0x80,60);check(a==0xff80,"range 60: 60% right is all the way",a);
    a=ranged(0x80-70,0x80,70)>>8;check(a==0x80-100,"range 70: 70 of 128 is 100, past the field's 92",a);
    a=ranged(0x80+40,0x80-40,80);check(a==((0x80+50)<<8|(0x80-50)),"range 80: the direction is kept",a);
    a=ranged(0,0xff,50);check(a==0x00ff,"range 50: a full push stays full",a);
    if(failures)return 1;std::puts("sticks: ok");return 0;
}

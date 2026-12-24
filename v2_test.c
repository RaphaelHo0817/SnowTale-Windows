#include "draw.h"
#include <assert.h>
#include <stdio.h>
static Scene d;static U pixels[800*600];
static void setup(void){
 init(&d,800,600,560,pixels);cfg[SEASON]=0;cfg[WIN]=cfg[GROUND]=cfg[PETS]=cfg[BALL]=1;
 roof(&d,1,0,800,560);roof(&d,1001,100,500,300);prune(&d);
 for(int k=0;k<100;k++)d.roof[1].h[k]=12;
}
int main(void){
 setup();
 Body*b=&d.pet[0];Mood*m=&d.mood[0];b->x=240;b->y=260;b->vy=100;
 for(int k=0;k<20;k++)motion(&d,.01);
 assert(m->support==1001);float x=b->x,y=b->y;
 roof(&d,1001,130,530,320);assert(b->x==x+30&&b->y==y+20);
 roof(&d,1,0,800,560);prune(&d);assert(m->support==1001);
 roof(&d,1,0,800,560);prune(&d);assert(m->support==0&&b->vy>0);
 setup();d.pet[0].x=85;d.pet[0].y=d.floor-24;d.mood[0].climb=1001;d.mood[0].climbSide=-1;d.mood[0].climbStage=1;
 for(int k=0;k<650 && d.mood[0].climb;k++)motion(&d,.01);
 assert(d.mood[0].support==1001 && d.mood[0].climb==0);
 setup();d.lag=.03;sweep(&d,145,296);sweep(&d,190,296);
 assert(d.held>=0);int n=d.held;assert(d.physics[n].surface==1001);assert(d.marble[n].r>5);
 assert(d.roof[1].h[(180-100)/4]==0);float by=d.marble[n].y;
 roof(&d,1001,120,520,315);assert(d.marble[n].y==by+15);
 setup();d.lag=.1;for(int k=0;k<55;k++)sweep(&d,60,70);assert(d.cursor_snow>0);
 sweep(&d,80,70);assert(d.cursor_snow==0);
 for(int season=0;season<6;season++){setup();cfg[SEASON]=season;for(int k=0;k<35;k++){update(&d,.03);render(&d,0);}}
 puts("PASS window landing and movement, surface snowball, cursor snow, six seasonal render paths");
}

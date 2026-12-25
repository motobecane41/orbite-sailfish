// Orbite — SPDX-License-Identifier: GPL-3.0-or-later
#include "arcade.h"
#include <SDL.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include "font.h"

#define PI 3.14159265f
#define LW 360
#define MAXVOICES 12
#define STEP (1.f/120)
#define LENGTH 120
#define NLUNES 12
#define TOTAL (NLUNES*LENGTH)
static SDL_Renderer *ren;
#include "base.h"

typedef SDL_Color Color;
static const Color ice={90,250,247,255}, gold={255,210,94,255}, rose={255,88,150,255};
enum Mode {TITLE, RUN, FALL, PAUSE, LOST, WON, GUIDE};
enum Tile {HOLE, ROAD, BOOST, SPRING, SLOW, FINISH, GEM, TAKEOFF, SPIKE, PORTAL};
#include "course.h"
static enum Mode mode;
static float H=780, horizon, ground, pos, side, speed, height, vz, clockTime, fallTime;
static float effect, elapsed, best, roll, flash;
static int sector, lives, checkpoint, lastPad, left, right, jump, quitting;
static char *prefs;
static struct {SDL_FingerID id; int dir;} fingers[10];
static int keys[2], mouse;

static float records[3];
static int shards, shield, collected, focused=1;
static unsigned char taken[TOTAL+1];
static float rescue, warp;
static int endlessLives(void) {return difficulty==CRUISE || practice>=0;}

static void resetBall(void)
{
  pos=checkpoint; side=height=vz=effect=roll=flash=0;
  speed=3.6f; lastPad=-1; mode=RUN; jump=0; rescue=warp=0;
}

static void saveBest(void)
{
  if (practice>=0 || (best && elapsed>=best)) return;
  records[difficulty]=best=elapsed;
  if (!prefs) return;
  FILE *fp=fopen(prefs,"w");
  if (fp) {fprintf(fp,"%.3f %.3f %.3f\n",records[0],records[1],records[2]); fclose(fp);}
}

static void update(float dt)
{
  clockTime+=dt;
  if (!focused) return;
  if (mode==FALL) {
    fallTime+=dt;
    height-=dt*(1+12*fallTime);
    if (fallTime>.67f) {
      if (endlessLives() || --lives) resetBall();
      else mode=LOST;
    }
    return;
  }
  if (mode!=RUN) return;
  elapsed+=dt;
  if (rescue>0) rescue-=dt;
  if (warp>0) warp-=dt;
  if (flash>0) flash-=dt;
  if (effect) effect=copysignf(fmaxf(0,fabsf(effect)-dt),effect);
  float pace=4.9f+.68f*SDL_min(sector,5)+.28f*SDL_max(0,sector-5);
  float target=pace*(difficulty==CRUISE?.84f:difficulty==EXPERT?1.13f:1)
               +(effect>0?1.65f:effect<0?-1.2f:0);
  speed+=(target-speed)*dt*3;
  pos+=speed*dt;
  roll+=speed*dt*2.9f;
  side=SDL_clamp(side+(right-left)*dt*4.4f,-2.f,2.f);
  if (pos>=finishRow()) {
    pos=finishRow(); mode=WON; saveBest();
    tone(523,1046,.4,0,.24,1); tone(1046,1568,.45,.2,.2,1);
    return;
  }
  if (pos>=(sector+1)*LENGTH) {
    sector++; checkpoint=sector*LENGTH;
    if (difficulty!=EXPERT) lives=SDL_min(lives+1,maxLives());
    flash=2;
    tone(523,1046,.4,0,.24,1); tone(1046,1568,.45,.2,.2,1);
  }
  int row=(int)pos, lane=(int)floorf(side+2.5f);
  if (row/30*30>checkpoint) {
    checkpoint=row/30*30; flash=1; tone(659,988,.35,0,.22,1);
  }
  if (jump && height<=0 && vz<=0) {
    vz=7.6f; tone(290,940,.29,0,.22,1);
  }
  jump=0;
  vz-=18*dt; height+=vz*dt;
  enum Tile t=tile(row,lane);
  if (t==GEM && !taken[row] && height<.85f) {
    taken[row]=1; collected++;
    if (!shield && ++shards==5) {shield=1; shards=0;}
    tone(820,shield?1640:1140,.14,0,.15,1);
  }
  if (height>0) return;
  height=vz=0;
  if (t==HOLE || t==SPIKE) {
    if (shield) {
      shield=0; rescue=1.2f; vz=11.2f;
      tone(180,1200,.45,0,.24,1);
      return;
    }
    mode=FALL; fallTime=0; tone(360,48,.65,0,.24,0); return;
  }
  if (row==lastPad) return;
  if (t==PORTAL) {
    side=entrance(sector,row%LENGTH/30)-2;
    warp=.55f;
    tone(330,1700,.36,0,.2,1);
  } else if (t==SPRING) {vz=10.5f; tone(380,1400,.48,0,.22,1);}
  else if (t==BOOST || t==SLOW) {
    effect=t==BOOST?1.5f:-.65f;
    tone(480,t==BOOST?1280:135,.32,0,.21,1);
  } else return;
  lastPad=row;
}

static void controls(void)
{
  int l=keys[0]||mouse<0, r=keys[1]||mouse>0;
  for (int i=0;i<10;i++) {l|=fingers[i].dir<0; r|=fingers[i].dir>0;}
  if (l && r && !(left && right)) jump=1;
  left=l; right=r;
}

static void press(void)
{
  if (mode==PAUSE) {mode=RUN; jump=0;}
  else if (mode==TITLE || mode==WON || mode==LOST) {
    checkpoint=startRow(); sector=checkpoint/LENGTH;
    lives=maxLives(); elapsed=0; shards=shield=collected=0;
    memset(taken,0,sizeof taken); resetBall();
  }
}

static void menu(void)
{
  mode=TITLE; sector=SDL_max(practice,0); pos=sector*LENGTH;
  side=height=roll=0; shield=0; jump=0;
  memset(taken,0,sizeof taken);
  memset(fingers,0,sizeof fingers); keys[0]=keys[1]=mouse=0;
  controls();
}

static void choose(int course,int delta)
{
  if (course) practice=(practice+1+delta+NLUNES+1)%(NLUNES+1)-1;
  else difficulty=(difficulty+delta+3)%3;
  best=records[difficulty]; menu(); tone(500,740,.1,0,.13,1);
}

// Menu taps are consumed here and never turn into steering or jump input.
static int tap(float x,float y)
{
  if (mode==TITLE) {
    float offset=y-(H-220);
    if (offset>=173) mode=GUIDE;
    else if (offset>=0 && offset<104) choose(offset>=52,x<180?-1:1);
    else if (offset>=106 && offset<152) press();
    return 1;
  }
  if (mode==GUIDE) {menu();return 1;}
  if (mode==RUN && y<68 && x>302) {
    mode=PAUSE; jump=0; return 1;
  }
  if (mode==PAUSE || mode==WON || mode==LOST) {
    float offset=y-H*.37f;
    if (offset>=132 && offset<190) menu();
    else if (offset>=78 && offset<132) press();
    return 1;
  }
  return mode!=RUN;
}

static void event(SDL_Event e)
{
  if (e.type==SDL_QUIT) quitting=1;
  if (e.type==SDL_WINDOWEVENT) {
    if (e.window.event==SDL_WINDOWEVENT_FOCUS_LOST) {
      focused=0;
      if (mode==RUN) mode=PAUSE;
      memset(fingers,0,sizeof fingers); keys[0]=keys[1]=mouse=jump=0;
      if (audio) SDL_PauseAudioDevice(audio,1);
    }
    if (e.window.event==SDL_WINDOWEVENT_FOCUS_GAINED) {
      focused=1;
      if (audio) SDL_PauseAudioDevice(audio,0);
    }
  }
  if (e.type==SDL_FINGERDOWN && !tap(e.tfinger.x*LW,e.tfinger.y*H)) {
    for (int i=0;i<10;i++) if (!fingers[i].dir) {
      fingers[i].id=e.tfinger.fingerId;
      fingers[i].dir=e.tfinger.x < arcade_option("ARCADE_SPLIT",50,35,65)/100.f ? -1 : 1;
      break;
    }
  }
  if (e.type==SDL_FINGERUP)
    for (int i=0;i<10;i++) if (fingers[i].id==e.tfinger.fingerId) fingers[i].dir=0;
  if ((e.type==SDL_MOUSEBUTTONDOWN || e.type==SDL_MOUSEBUTTONUP) && e.button.which!=SDL_TOUCH_MOUSEID) {
    mouse=0;
    if (e.type==SDL_MOUSEBUTTONDOWN && !tap(e.button.x,e.button.y))
      mouse=e.button.x<180?-1:1;
  }
  if ((e.type==SDL_KEYDOWN || e.type==SDL_KEYUP) && !e.key.repeat) {
    int down=e.type==SDL_KEYDOWN;
    SDL_Keycode k=e.key.keysym.sym;
    if (down && k==SDLK_ESCAPE) quitting=1;
    else if (down && (k==SDLK_m || mode==GUIDE)) menu();
    else if (down && mode==TITLE && k==SDLK_h) mode=GUIDE;
    else if (down && mode==TITLE && (k==SDLK_LEFT || k==SDLK_RIGHT))
      choose(0,k==SDLK_LEFT?-1:1);
    else if (down && mode==TITLE && (k==SDLK_UP || k==SDLK_DOWN))
      choose(1,k==SDLK_UP?-1:1);
    else if (k==SDLK_LEFT || k==SDLK_RIGHT) keys[k==SDLK_RIGHT]=down;
    else if (down && k==SDLK_p && mode==RUN) mode=PAUSE;
    else if (down && mode==RUN && k==SDLK_SPACE) jump=1;
    else if (down && (k==SDLK_SPACE || k==SDLK_RETURN || k==SDLK_p)) press();
  }
  controls();
}

#include "scenery.h"

// The camera follows part of the lateral motion, keeping the outer lanes visible.
static float scaleAt(float z) { return 66*4.2f/(4.2f+z); }
static float roadY(float s) { return horizon+(ground-horizon)*s/66; }
static float bend;
static float roadX(float x,float s) {
  float depth=SDL_max(0.f,1.f-s/66);
  return 180+(x-side*.43f)*s+bend*depth*depth;
}

static void track(void)
{
  const Moon *m=moons+sector;
  bend=sector? (24+sector*3)*sinf(pos*.083f+sector) : 0;
  Color rail=mix(m->rim,WHITE,.44f);
  Color pavement=mix(m->sky,m->rim,.21f);
  for (int row=(int)pos+54;row>=(int)pos-3;--row) {
    float z=row-pos, near=scaleAt(z), far=scaleAt(z+1);
    float y=roadY(near), t=roadY(far);
    if (t>H) continue;
    float fog=SDL_clamp((z-5)/45,0.f,1.f);
    for (int lane=0;lane<5;++lane) {
      enum Tile type=tile(row,lane);
      if (type==HOLE) continue;
      Color c=(row+lane)%2?mix(pavement,rgb(20,25,76),.35f):pavement;
      if (type==PORTAL) c=rgb(162,61,249);
      if (type==TAKEOFF) c=rgb(238,179,44);
      if (type==SPIKE) c=rgb(159,29,69);
      if (type==BOOST) c=rgb(240,60,127);
      if (type==SPRING) c=rgb(15,197,196);
      if (type==SLOW) c=rgb(223,130,47);
      if (type==FINISH) c=lane%2?WHITE:rgb(24,22,55);
      c=mix(c,mix(m->sky,m->rim,.45f),fog);
      float a=roadX(lane-2.5f,near), b=roadX(lane-2.5f,far);
      float pad=.018f*near;
      quadG(a+pad,y-pad,a+near-pad,y-pad,b+far-pad,t,b+pad,t,
            mix(c,rgb(6,8,50),.45f),c);
      quad(b,t,b+far,t,b+far,t+pad,b,t+pad,mix(c,ice,.38f));
      for(int d=0;d<2;d++) {
        if (tile(row,lane+2*d-1)!=HOLE) continue;
        float l=a+d*near, r=b+d*far;
        quad(l-pad,y,l+pad,y,r+pad,t,r-pad,t,rail);
      }
      float mid=(a+b)*.5f+(near+far)*.25f, w=(near+far)*.14f;
      if (type==PORTAL) {
        for(int i=0;i<16;++i) {
          float angle=i*PI/8+clockTime*2;
          disc(mid+cosf(angle)*w*1.25f,(y+t)*.5f+sinf(angle)*(y-t)*.35f,
               w*.13f,i%4?WHITE:ice);
        }
      }
      if (type==GEM && !taken[row]) {
        float cy=(y+t)*.5f-w*(1.4f+.18f*sinf(clockTime*5));
        disc(mid,cy,w*.96f,(Color){255,195,32,55});
        quad(mid,cy-w,mid+w*.63f,cy,mid,cy+w,mid-w*.63f,cy,gold);
        tri(mid,cy-w,mid,cy+.45f*w,mid-w*.63f,cy,WHITE);
      }
      if (type==SPIKE) for(int k=-1;k<=1;k++) {
        float sx=mid+k*w;
        tri(sx-w*.54f,(y+t)/2,sx,(y+t)/2-1.6f*w,sx+w*.54f,(y+t)/2,rose);
        tri(sx-w*.54f,(y+t)/2,sx,(y+t)/2-1.6f*w,sx,(y+t)/2,WHITE);
      }
      if (type==TAKEOFF || type==SPRING || type==BOOST || type==SLOW) {
        for(int k=0;k<2;k++) {
          float h=t+(y-t)*(.26f+.31f*k), dy=(y-t)*.14f*(type==SLOW?-1:1);
          quad(mid-w,h+dy,mid,h,mid,h+fabsf(dy),mid-w,h+dy+fabsf(dy),WHITE);
          quad(mid+w,h+dy,mid,h,mid,h+fabsf(dy),mid+w,h+dy+fabsf(dy),WHITE);
        }
      }
    }
    if (row%4==0) for(int d=-1;d<=1;d+=2) {
      float x=roadX(d*2.7f,far);
      box(x,t-far*.55f,far*.055f,far*.55f,rose);
      disc(x,t-far*.55f,far*.07f,WHITE);
    }
  }
}

// Rotate a striped surface about the horizontal axis under a fixed light.
static SDL_Texture *ball;
static void sphere(float x,float y,float radius)
{
  Uint32 pixels[96*96]={0};
  float cs=cosf(roll), sn=sinf(roll);
  for(int j=0;j<96;j++) for(int i=0;i<96;i++) {
    float u=(i-47.5f)/48, v=(j-47.5f)/48, zz=1-u*u-v*v;
    if (zz<=0) continue;
    float z=sqrtf(zz), stripe=fabsf(.36f*u+.933f*(cs*v+sn*z));
    Color c=stripe<.26f?rose:stripe<.34f?rgb(99,28,102):stripe<.43f?gold:WHITE;
    float light=SDL_clamp(.5f*z-.38f*u-.74f*v,0.f,1.f);
    c=mix(rgb(32,13,91),c,.18f+.82f*light);
    if (z<.26f) c=mix(c,ice,1-z/.26f);
    if ((u+.32f)*(u+.32f)+(v+.47f)*(v+.47f)<.024f) c=WHITE;
    pixels[j*96+i]=0xff000000u|(c.r<<16)|(c.g<<8)|c.b;
  }
  SDL_UpdateTexture(ball,NULL,pixels,96*4);
  SDL_FRect r={x-radius,y-radius,2*radius,2*radius};
  SDL_RenderCopyF(ren,ball,NULL,&r);
}

static void button(float y,const char *label,int arrows)
{
  Color c=arrows?ice:gold;
  box(28,y,304,46,(Color){11,13,48,244});
  box(28,y,3,46,c); box(329,y,3,46,c);
  if (arrows) for(int d=-1;d<=1;d+=2) {
    float x=180+d*132;
    tri(x+5*d,y+23,x-3*d,y+15,x-3*d,y+31,c);
  }
  flush(); textC(label,y+16,2,c);
}

static void draw(void)
{
  char line[80];
  SDL_SetRenderDrawColor(ren,6,8,25,255); SDL_RenderClear(ren);
  sky(); track();
  float x=roadX(side,66), y=ground-23-height*59;
  if (mode==TITLE) y=H-258+4*sinf(clockTime*3);
  if (mode!=TITLE && mode!=FALL && tile((int)pos,(int)floorf(side+2.5f))!=HOLE)
    for (int j=-7;j<=7;j++) {
      float w=sqrtf(49-j*j)*(3.6f-height*.4f);
      box(x-w,ground+j,2*w,1,(Color){5,3,32,175});
    }
  if (warp>0 && mode==RUN) {
    for(int i=0;i<20;i++) {
      float r=24+(1-warp/.55f)*80, a=i*PI/10+clockTime*2;
      disc(x+r*cosf(a),y+r*sinf(a),2,(Color){229,145,255,255*warp/.55f});
    }
  }
  if (shield && mode!=FALL) {
    disc(x,y,31,(Color){91,255,255,70});
    for(int i=0;i<32;i++) {
      float a=i*PI/16+clockTime;
      box(x+30*cosf(a),y+30*sinf(a),2,2,ice);
    }
  }
  flush();
  if (mode!=FALL || fallTime<.42f)
    sphere(x,y,mode==FALL?23*(1-fallTime*2):23);
  float by=H-72;
  if (mode==RUN || mode==FALL)
    gradient(0,H-140,LW,140,(Color){5,7,30,0},(Color){5,7,30,235});
  if (mode==RUN || mode==FALL) for (int d=-1;d<=1;d+=2) {
    float cx=180+d*112;
    int on=d<0?left:right;
    disc(cx,by,39,(Color){133,238,255,on?200:65});
    disc(cx,by,37,(Color){20,24,71,on?60:180});
    for(int k=-1;k<=1;k+=2)
      quad(cx+d*13,by,cx-d*3,by+k*16,cx-d*11,by+k*16,cx+d*5,by,on?WHITE:ice);
  }
  flush();
  if (mode==GUIDE) {
    float top=H*.5f-210;
    box(12,top,336,420,(Color){7,9,38,245});flush();
    textC("PILOTAGE",top+24,3,gold);
    textC("1 POUCE / GAUCHE OU DROITE",top+73,2,WHITE);
    textC("2 POUCES / SAUT",top+101,2,WHITE);
    textC("ROSE : TURBO",top+147,2,rose);
    textC("ORANGE : FREIN",top+174,2,rgb(255,154,64));
    textC("TURQUOISE : RESSORT",top+201,2,ice);
    textC("JAUNE : SAUTE LES PICS",top+228,2,gold);
    textC("VIOLET : TELEPORTATION",top+255,2,rgb(215,151,255));
    textC("5 CRISTAUX : 1 BOUCLIER",top+301,2,gold);
    textC("DAMIER : RELAIS",top+328,2,WHITE);
    button(top+361,"RETOUR",0);
  } else if (mode==TITLE) {
    textC("O R B I T E",38,5,rose);
    textC("O R B I T E",35,5,WHITE);
    textC("12 LUNES  /  1440 M",87,2,ice);
    snprintf(line,sizeof line,"NIVEAU   %s",levels[difficulty]);
    button(H-220,line,1);
    if (practice<0) strcpy(line,"COURSE COMPLETE");
    else snprintf(line,sizeof line,"ESSAI  %02d  %s",practice+1,moons[sector].name);
    button(H-168,line,1);
    button(H-114,"DEPART",0);
    if (practice>=0) strcpy(line,"ESSAI / VIES INFINIES");
    else if (best) snprintf(line,sizeof line,"RECORD  %.1f S",best);
    else if (difficulty==EXPERT) strcpy(line,"2 VIES / SANS RECHARGE");
    else if (difficulty==CRUISE) strcpy(line,"VIES INFINIES / SANS PICS");
    else strcpy(line,"4 VIES / 5 OR : BOUCLIER");
    textC(line,H-61,2,WHITE);
    textC("COMMANDES",H-34,2,ice);
  } else {
    box(0,0,LW,70,(Color){5,8,33,185});
    box(16,54,328,4,rgb(55,51,106));
    box(16,54,328*(pos-startRow())/(finishRow()-startRow()),4,ice);
    int parts=practice<0?NLUNES:4;
    for(int i=1;i<parts;i++) box(16+328.f*i/parts,51,2,10,WHITE);
    if(mode==RUN) for(int j=0;j<2;j++) box(321+j*10,21,5,20,ice);
    if(!endlessLives()) for(int i=0;i<lives;i++) disc(165+i*12,31,4,rose);
    flush();
    snprintf(line,sizeof line,"%02d %s",sector+1,moons[sector].name);
    text(line,14,24,2,ice);
    if (endlessLives()) text("INF",162,24,2,rose);
    snprintf(line,sizeof line,"%.1f S",elapsed);
    text(line,299-textWidth(line,2),24,2,WHITE);
    if (mode==RUN) {
      float section=fmodf(pos,30);
      if (manual(sector,((int)pos%LENGTH)/30) && section>=14.8f && section<18)
        textC("SAUTE !",78,3,gold);
      else if (warp>0) textC("PORTAIL",78,2,WHITE);
      else if (rescue>0) textC("SAUVE !",78,3,ice);
      else if (flash>0) textC(checkpoint%LENGTH?"RELAIS":moons[sector].name,78,3,gold);
      else if (effect) textC(effect>0?"TURBO":"FREIN",78,2,WHITE);
      if (pos-startRow()<23) {
        textC("2 POUCES",by-15,2,WHITE); textC("SAUT",by+7,2,ice);
      } else {
        snprintf(line,sizeof line,"OR %d/5",shards);
        textC(shield?"BOUCLIER":line,by-7,2,shield?ice:gold);
      }
    }
  }
  if (mode==WON || mode==LOST || mode==PAUSE) {
    float y0=H*.37f;
    box(0,y0,LW,194,(Color){8,7,38,235}); flush();
    textC(mode==WON?"ARRIVEE !":mode==LOST?"PERDU":"PAUSE",y0+12,4,gold);
    snprintf(line,sizeof line,"%d M / %.1f S / %d OR",(int)pos-startRow(),elapsed,collected);
    textC(line,y0+53,2,WHITE);
    button(y0+80,mode==PAUSE?"REPRENDRE":"REJOUER",0);
    button(y0+134,"MENU",0);
  }
  SDL_RenderPresent(ren);
}

int main(int argc,char **argv)
{
  if (SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER)) return 1;
  SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS,"0");
  SDL_Window *win=SDL_CreateWindow("Orbite",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                                   540,1170,SDL_WINDOW_FULLSCREEN_DESKTOP|SDL_WINDOW_RESIZABLE);
  if (!win) return 1;
  ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
  if (!ren) ren=SDL_CreateRenderer(win,-1,0);
  if (!ren) return 1;
  SDL_SetRenderDrawBlendMode(ren,SDL_BLENDMODE_BLEND);
  ball=SDL_CreateTexture(ren,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,96,96);
  if (!ball) return 1;
  SDL_SetTextureBlendMode(ball,SDL_BLENDMODE_BLEND);
  char *dir=SDL_GetPrefPath("org.orbite","orbite");
  if (dir) {
    prefs=SDL_malloc(strlen(dir)+16); sprintf(prefs,"%srecords-12",dir); SDL_free(dir);
    FILE *fp=fopen(prefs,"r");
    if (fp) {if (fscanf(fp,"%f%f%f",records,records+1,records+2)==3) best=records[difficulty]; fclose(fp);}
  }
  initAudio();
  Uint64 prev=SDL_GetPerformanceCounter();
  float debt=0;
  int oldW=0,oldH=0;
  while (!quitting) {
    int w,h; SDL_GetRendererOutputSize(ren,&w,&h);
    if (w>0 && h>0 && (w!=oldW || h!=oldH)) {
      oldW=w; oldH=h; H=SDL_clamp(roundf(LW*(float)h/w),560,940);
      horizon=H*.345f; ground=H*.708f;
      SDL_RenderSetLogicalSize(ren,LW,(int)H);
    }
    SDL_Event e;
    while (SDL_PollEvent(&e)) event(e);
    Uint64 now=SDL_GetPerformanceCounter();
    debt+=fminf(.1f,(float)(now-prev)/SDL_GetPerformanceFrequency()); prev=now;
    while (debt>=STEP) {update(STEP); debt-=STEP;}
    if (!(SDL_GetWindowFlags(win) & SDL_WINDOW_MINIMIZED)) draw();
    else SDL_Delay(80);
    SDL_Delay(2);
  }
  if (audio) SDL_CloseAudioDevice(audio);
  SDL_free(prefs); free(vb);
  SDL_DestroyTexture(ball); SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); SDL_Quit();
  return 0;
}

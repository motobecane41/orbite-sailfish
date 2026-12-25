#define main game_main
#include "../src/main.c"
#undef main
#include <assert.h>

static int falls, rescues;
static SDL_Surface *surface;
static void capture(const char *file) {
  draw();
  assert(SDL_SaveBMP(surface,file)==0);
}

// Steer with ordinary left/right and jump controls. No teleports and no
// changes to the ball state while the pilot traverses a course.
static void race(int level,int moon,int start)
{
  difficulty=level; practice=moon; menu(); press();
  if(start>=0) {sector=start/LENGTH; checkpoint=start; resetBall();}
  int frame=0, last=-1;
  falls=rescues=0;
  while(mode==RUN && ++frame<50000) {
    int section=(int)pos/30, m=section/4, n=section%4;
    float p=fmodf(pos,30), target=entrance(m,n);
    if(p>=11.5f) target=launch(m,n);
    if(p>=26.7f && (int)pos+4<finishRow())
      target=entrance((section+1)/4,(section+1)%4);
    target-=2;
    left=side>target+.025f; right=side<target-.025f;
    if(manual(m,n) && p>=16.4f && last!=section) {jump=1; last=section;}
    float before=rescue;
    update(STEP);
    if(rescue>before) rescues++;
    if(mode==FALL) falls++;
    if(moon<0 && level==RALLY && start<0) {
      if(pos>117 && pos<117.05f) capture("/tmp/orbite-relay.bmp");
      if(frame==323) capture("/tmp/orbite-game.bmp");
    }
  }
  if(mode!=WON || falls || rescues)
    fprintf(stderr,"level %d moon %d start %d pos %.2f side %.2f speed %.1f mode %d falls %d saves %d\n",
            level,moon,start,pos,side,speed,mode,falls,rescues);
  assert(mode==WON && !falls && !rescues);
  if(moon<0 && start<0)
    printf("%s: %.1f m, %.2f s, %d crystals\n",levels[level],pos,elapsed,collected);
  left=right=0;
}

int main(void)
{
  surface=SDL_CreateRGBSurfaceWithFormat(0,360,792,32,SDL_PIXELFORMAT_ARGB8888);
  ren=SDL_CreateSoftwareRenderer(surface);
  assert(ren);
  SDL_SetRenderDrawBlendMode(ren,SDL_BLENDMODE_BLEND);
  ball=SDL_CreateTexture(ren,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,96,96);
  SDL_SetTextureBlendMode(ball,SDL_BLENDMODE_BLEND);
  H=792; horizon=H*.345f; ground=H*.708f;
  capture("/tmp/orbite-title.bmp");
  tap(180,H-30); assert(mode==GUIDE);
  capture("/tmp/orbite-guide.bmp");
  tap(180,H/2); assert(mode==TITLE);
  tap(300,H-210); assert(difficulty==EXPERT);
  tap(60,H-210); assert(difficulty==RALLY);
  tap(300,H-150); assert(practice==0);
  tap(60,H-150); assert(practice==-1);
  tap(180,H-90); assert(mode==RUN);
  SDL_Event e={.type=SDL_FINGERDOWN};
  e.tfinger.fingerId=3; e.tfinger.x=.2; e.tfinger.y=.85; event(e);
  assert(mode==RUN && left);
  e.tfinger.fingerId=5; e.tfinger.x=.8; event(e);
  update(STEP); assert(height>0 && side==0);
  for(int i=0;i<115;i++) update(STEP);
  assert(height==0 && !jump);
  e.type=SDL_FINGERUP; event(e);
  assert(left && !right);
  e.type=SDL_WINDOWEVENT; e.window.event=SDL_WINDOWEVENT_FOCUS_LOST;
  event(e);
  float paused=pos;
  update(STEP);
  assert(mode==PAUSE && pos==paused && !left && !right);
  e.window.event=SDL_WINDOWEVENT_FOCUS_GAINED; event(e);
  tap(180,H*.37f+100); assert(mode==RUN);
  while(mode==RUN && pos<30) update(STEP);
  assert(mode==FALL);
  for(int i=0;i<85;i++) update(STEP);
  assert(lives==3 && mode==RUN && pos<1);
  shield=1; pos=18; update(STEP);
  assert(mode==RUN && !shield && vz>0 && rescue>0);
  tap(330,25); assert(mode==PAUSE);
  tap(180,H*.37f+155); assert(mode==TITLE);
  // Check a portal, shield charging and one-time pickup after respawn.
  practice=3; menu(); press();
  pos=checkpoint+4; side=2; update(STEP);
  assert(side==-2 && warp>0);
  pos=checkpoint+9; shards=4; update(STEP);
  assert(shield && collected==1);
  resetBall(); pos=checkpoint+9; side=-2; update(STEP);
  assert(collected==1);
  practice=-1; menu(); press();
  for(int m=0;m<NLUNES;m++) {
    sector=m; checkpoint=m*LENGTH; resetBall();
    pos+=2; clockTime=m+1; elapsed=m*14; lives=4;
    char path[80]; snprintf(path,sizeof path,"/tmp/orbite-moon-%02d.bmp",m+1);
    capture(path);
    for(int lane=0;lane<5;lane++)
      assert(tile((m+1)*LENGTH,lane)==FINISH);
  }
  for(int d=0;d<3;d++) {
    difficulty=d; practice=-1; menu(); press();
    for(int row=0;row<TOTAL;row++) for(int lane=0;lane<5;lane++) {
      if (!(row%30) && row) assert(tile(row,lane)==FINISH);
      if (d==CRUISE) assert(tile(row,lane)!=SPIKE);
    }
    lives=1; pos=18; update(STEP);
    for(int i=0;i<85;i++) update(STEP);
    assert(mode==(d==CRUISE?RUN:LOST));
    race(d,-1,-1);
    float record=records[d];
    for(int m=0;m<NLUNES;m++) {
      race(d,m,-1);
      for(int n=1;n<4;n++) race(d,m,m*LENGTH+30*n);
    }
    assert(record==records[d]);
  }
  SDL_DestroyTexture(ball);SDL_DestroyRenderer(ren);SDL_FreeSurface(surface); free(vb);
  return 0;
}

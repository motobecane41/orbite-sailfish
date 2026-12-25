// SPDX-License-Identifier: GPL-3.0-or-later
// Layered procedural skylines, with closer silhouettes moving faster.
static void planet(float x,float y,float r,const Moon *m)
{
  Color shade=mix(m->sky,rgb(4,4,30),.58f);
  for(int j=5;j>0;j--)
    disc(x,y,r+3*j,(Color){m->rim.r,m->rim.g,m->rim.b,13});
  for(int front=0;front<2;front++) {
    if(front) {
      for(int j=-(int)r;j<r;j++) {
        float v=j/r, w=r*sqrtf(1-v*v);
        float bands=.07f*sinf(j*.35f)+.04f*sinf(j*.92f);
        Color c=mix(m->planet,m->rim,SDL_clamp(.45f+.45f*v+bands,0.f,1.f));
        c=mix(c,shade,SDL_clamp(.22f+.65f*v+bands,0.f,1.f));
        box(x-w,y+j,2*w,1.1f,c);
      }
      if(m->scene==ECLIPSE) disc(x+2,y-2,r-2,shade);
      if(m->scene==GLACIER || m->scene==DUNES)
        for(int i=1;i<=7;i++) {
          float u=x+r*.6f*sinf(9*i), v=y+r*.61f*cosf(4*i);
          disc(u,v,r*(.04f+.019f*i),(Color){13,21,75,60});
        }
    }
    if(m->scene!=LAVA && m->scene!=PORT && m->scene!=SPIRES) continue;
    for(int i=0;i<64;i++) {
      float a=i*PI/64+(front?0:PI), b=a+PI/64;
      float tilt=sector%2?.28f:-.28f;
      float u=cosf(a),v=.19f*sinf(a)+tilt*u;
      float h=cosf(b),k=.19f*sinf(b)+tilt*h;
      for(int band=0;band<2;band++) {
        float s=r*(band?1.93f:1.55f), t=s+r*(band?.04f:.22f);
        quad(x+u*s,y+v*s,x+u*t,y+v*t,x+h*t,y+k*t,x+h*s,y+k*s,
             band?m->rim:mix(m->planet,WHITE,.55f));
      }
    }
  }
}

static void sky(void)
{
  const Moon *m=moons+sector;
  Color dark=rgb(5,7,30), back=mix(m->sky,m->rim,.33f);
  gradient(0,0,LW,horizon*.69f,dark,m->sky);
  gradient(0,horizon*.69f,LW,horizon*.31f,m->sky,m->rim);
  gradient(0,horizon,LW,H-horizon,m->sky,dark);
  for(int i=0;i<144;i++) {
    float x=fmodf(i*133.41f+360-side*3+sector*47,360);
    float y=fmodf(i*i*1.347f,horizon*.94f);
    Color c=mix(m->sky,WHITE,.52f+.42f*sinf(i+clockTime*2));
    box(x,y,1.3,1.3,c);
    if(i%15==2) {box(x-2,y,5,1,c);box(x,y-2,1,5,c);}
  }
  if(m->scene==GLACIER || m->scene==SPIRES) {
    for(int k=0;k<2;k++) for(int j=0;j<90;j++) {
      float u=j*.083f+clockTime*.42f+k*2;
      float y=horizon*(.54f+.085f*sinf(u)+.04f*sinf(2.4f*u)+k*.08f);
      Color c=k?m->rim:ice;
      c.a=65+35*sinf(u*4);
      gradient(j*4,y-65,4.1f,65,(Color){c.r,c.g,c.b,0},c);
    }
  }
  float px=(sector%2?108:249)-side*4, py=horizon*.68f;
  planet(px,py,horizon*(sector%3==0?.205f:.165f),m);
  if(sector>=6 || m->scene==GLACIER) {
    float x=360-px+12*cosf(clockTime*.12f);
    disc(x,py-26,15,m->planet); disc(x+4,py-28,13,m->sky);
    disc(x+33,py-4,5,m->rim);
  }
  for(int i=0;i<24;i++) {
    float x=i*18-16-side*3, y=horizon-10-19*(1+sinf(i*13.7f+sector));
    tri(x-38,horizon+6,x,y,x+40,horizon+6,back);
    tri(x-38,horizon+6,x,y,x-5,horizon+6,m->sky);
  }
  Color rock=mix(m->sky,dark,.55f);
  for(int i=0;i<24;i++) {
    float x=i*18-25-side*8, y=horizon-12-(.5f+.5f*sinf(i*4.2f+sector))*56;
    switch(m->scene) {
    case PORT:
      box(x,y,17,horizon+10-y,rock); box(x+5,y-7,1,8,rock);
      box(x+5,y-8,2,2,rose);
      for(int j=0;j<4;j++) if(y+j*7<horizon-6)
        box(x+3,y+4+j*7,(i+j)%3?4:11,2,(i+j)%2?ice:m->rim);
      break;
    case GLACIER: case SPIRES: {
      float p=x+(m->scene==GLACIER?12:-9);
      tri(x-16,horizon+9,p,y,x+18,horizon+9,rock);
      tri(x-16,horizon+9,p,y,x+2,horizon+9,mix(m->sky,m->rim,.52f));
      tri(p,y,p+3,y+14,p-4,y+12,ice);
      if(m->scene==SPIRES) {
        disc(p,y-6,2,gold);
        box(p-.6f,y-28,1.2f,20,(Color){186,203,255,90});
      }
      break;
    }
    case ECLIPSE:
      if(i%4==0) {
        box(x,y-4,5,horizon+10-y,rock);
        for(int k=4;k>0;k--) box(x-k*3,y+k*3,6*k,2,k==1?ice:rock);
        disc(x+2,y-6,2,ice);
      }
      break;
    default:
      if(i%3==0) {
        float h=m->scene==LAVA?y:horizon-10-(horizon-y)*.34f;
        tri(x-58,horizon+8,x,h,x+64,horizon+8,rock);
        tri(x-58,horizon+8,x,h,x+8,horizon+8,m->sky);
        if(m->scene==LAVA) {
          tri(x-7,h+7,x,h,x+10,h+10,m->rim);
          tri(x,h,x+6,h+7,x+12,horizon+3,m->rim);
          for(int k=0;k<6;k++) {
            float lift=fmodf(k*17+clockTime*23+i,42);
            box(x+lift*.28f*sinf(k+i),h-lift,2,2,mix(gold,m->sky,lift/42));
          }
        }
      }
    }
  }
  if(m->scene==DUNES || m->scene==ECLIPSE)
    for(int i=0;i<15;i++) {
      float f=fmodf(i/15.f+pos*.015f,1);
      box(0,horizon+10+f*f*(H-horizon),360,1+f,(Color){m->rim.r,m->rim.g,m->rim.b,63});
    }
  for(int i=0;i<70;i++) {
    float f=fmodf(i*.618034f+pos*.025f,1);
    float x=180+(i%2?1:-1)*f*(190+(i*79)%380);
    box(x,horizon+f*f*(H-horizon),1+f,2+f*6,mix(m->sky,m->rim,f*.7f));
  }
}

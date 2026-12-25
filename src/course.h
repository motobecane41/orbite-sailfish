// SPDX-License-Identifier: GPL-3.0-or-later
// Four sections per moon. Each pair is the entrance and launch lane (0..4).
typedef struct {
  const char *name, *route;
  Color sky, rim, planet;
  int scene;
} Moon;
enum Scene { LAVA, PORT, GLACIER, SPIRES, DUNES, ECLIPSE };
static const Moon moons[NLUNES]={
  {"IO",       "31133113",{55,24,99,255},{255,88,124,255},{255,193,90,255},LAVA},
  {"TITAN",    "13233121",{86,36,82,255},{255,150,62,255},{255,106,65,255},PORT},
  {"TRITON",   "31211323",{22,53,102,255},{56,225,230,255},{156,245,255,255},GLACIER},
  {"EUROPA",   "02133442",{61,41,131,255},{202,148,255,255},{249,159,224,255},SPIRES},
  {"CALLISTO", "42200213",{20,58,87,255},{89,234,167,255},{224,255,161,255},DUNES},
  {"GANYMEDE", "13344220",{79,21,68,255},{255,113,80,255},{255,216,124,255},ECLIPSE},
  {"ENCELADE", "02314213",{22,48,119,255},{125,201,255,255},{221,246,255,255},GLACIER},
  {"MIMAS",    "42022431",{51,18,81,255},{249,86,199,255},{126,145,255,255},PORT},
  {"OBERON",   "20024224",{13,64,76,255},{73,247,205,255},{149,255,184,255},SPIRES},
  {"PHOBOS",   "31021342",{87,33,58,255},{255,109,66,255},{255,211,113,255},LAVA},
  {"CHARON",   "24422002",{39,27,105,255},{183,117,255,255},{130,190,255,255},DUNES},
  {"LUNA",     "02421331",{16,41,82,255},{102,198,251,255},{200,241,255,255},ECLIPSE}
};

enum Difficulty { CRUISE, RALLY, EXPERT };
static const char *levels[]={"BALADE","RALLYE","EXPERT"};
static int difficulty=RALLY, practice=-1;
static int startRow(void) {return practice<0?0:practice*LENGTH;}
static int finishRow(void) {return practice<0?TOTAL:startRow()+LENGTH;}
static int maxLives(void) {return difficulty==EXPERT?2:4;}
static int entrance(int m,int n) {return moons[m].route[2*n]-'0';}
static int launch(int m,int n) {return moons[m].route[2*n+1]-'0';}
static int manual(int m,int n) {
  return difficulty!=CRUISE && m>=2 && (m+n)%(difficulty==EXPERT?2:3)==0;
}

static enum Tile tile(int row, int lane)
{
  if (lane<0 || lane>4) return HOLE;
  if (row<0 || row>TOTAL || (practice>=0 && row>finishRow())) return ROAD;
  if (row%30==0 && row) return FINISH;
  int m=row/LENGTH, n=row%LENGTH/30, i=row%30;
  int a=entrance(m,n), b=launch(m,n);
  int wide=difficulty==CRUISE || (difficulty==RALLY && m<2);
  if (i<4 || i>26) return ROAD;
  // The purple portal is a precision alternative to taking the turbo.
  if (m>=3 && i==4 && lane==4-a && lane!=a) return PORTAL;
  if (i==4 && lane==a) return BOOST;
  if (i==5 && lane==4-a && a!=2 && m<3) return SLOW;
  // Split bridges, slalom gates and raised teeth alternate across sections.
  if (i>=7 && i<=9+(m>=3)+(m>=8) && abs(lane-a)>wide) {
    if ((m+n)%4==1 && lane==4-a && a!=2) return ROAD;
    return difficulty!=CRUISE && m>=4 && (m+n)%3==1 && i==7 ? SPIKE : HOLE;
  }
  if (i==9 && lane==a) return GEM;
  if (i==13 && lane==a && a!=b) return SLOW;
  if (i==14 && lane==b) return GEM;
  if (i==16 || i==17) {
    if (manual(m,n)) return TAKEOFF;
    if (abs(lane-b)<=(difficulty==CRUISE)) return SPRING;
    if (m>=7 && difficulty!=CRUISE && abs(lane-b)>=3) return HOLE;
  }
  if (manual(m,n)) {
    if (i==18 || (i==19 && m>=6) || (i==20 && difficulty==EXPERT && m>=9))
      return SPIKE;
  } else if (i>=18 && i<18+1+(m>=1)+(m>=3)+(m>=6)+(m>=9)) {
    // Optional outer bridge for a slower route around some jumps.
    if (n==1 && lane==(b<2?4:0) && difficulty!=EXPERT) return SLOW;
    return HOLE;
  }
  if (i>=24 && i<=26 && m>=1) {
    if (abs(lane-b)>(m>=6 && difficulty!=CRUISE?0:1)) return HOLE;
    if (i==26 && lane==b) return GEM;
  }
  return ROAD;
}

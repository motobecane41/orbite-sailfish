/* SDL geometry, bitmap text and synthesizer adapted from Bitume, GPL-3.0-or-later. */
static SDL_Vertex *vb;
static int nv, cap;

static void
vtx(float x, float y, SDL_Color c)
{
  if (nv == cap) {
    cap = cap ? cap * 2 : 8192;
    vb = realloc(vb, cap * sizeof *vb);
  }
  vb[nv].position.x = x;
  vb[nv].position.y = y;
  vb[nv].color = c;
  vb[nv].tex_coord.x = vb[nv].tex_coord.y = 0;
  nv++;
}

static void
tri(float x1, float y1, float x2, float y2, float x3, float y3, SDL_Color c)
{
  vtx(x1, y1, c); vtx(x2, y2, c); vtx(x3, y3, c);
}

/* quad: four corners in order */
static void
quad(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, SDL_Color c)
{
  tri(x1, y1, x2, y2, x3, y3, c);
  tri(x1, y1, x3, y3, x4, y4, c);
}

static void
box(float x, float y, float w, float h, SDL_Color c)
{
  quad(x, y, x + w, y, x + w, y + h, x, y + h, c);
}

/* vertical gradient rectangle */
static void
gradient(float x, float y, float w, float h, SDL_Color top, SDL_Color bottom)
{
  vtx(x, y, top); vtx(x + w, y, top); vtx(x + w, y + h, bottom);
  vtx(x, y, top); vtx(x + w, y + h, bottom); vtx(x, y + h, bottom);
}

/* quad with a vertical colour gradient: corners 1,2 bottom, 3,4 top */
static void
quadG(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4,
      SDL_Color bottom, SDL_Color top)
{
  vtx(x1, y1, bottom); vtx(x2, y2, bottom); vtx(x3, y3, top);
  vtx(x1, y1, bottom); vtx(x3, y3, top); vtx(x4, y4, top);
}

static void
disc(float cx, float cy, float r, SDL_Color c)
{
  int i, n = 20;
  for (i = 0; i < n; i++) {
    float a0 = 2 * PI * i / n, a1 = 2 * PI * (i + 1) / n;
    tri(cx, cy, cx + cosf(a0) * r, cy + sinf(a0) * r, cx + cosf(a1) * r, cy + sinf(a1) * r, c);
  }
}

static void
flush(void)
{
  if (nv) SDL_RenderGeometry(ren, NULL, vb, nv, NULL, 0);
  nv = 0;
}

static SDL_Color
mix(SDL_Color a, SDL_Color b, float k)  /* k=0: a, k=1: b */
{
  SDL_Color c;
  c.r = (Uint8)(a.r + (b.r - a.r) * k);
  c.g = (Uint8)(a.g + (b.g - a.g) * k);
  c.b = (Uint8)(a.b + (b.b - a.b) * k);
  c.a = 255;
  return c;
}

static SDL_Color
rgb(int r, int g, int b)
{
  SDL_Color c = { (Uint8)r, (Uint8)g, (Uint8)b, 255 };
  return c;
}

static void
rect(float x, float y, float w, float h)
{
  SDL_FRect r = { x, y, w, h };
  SDL_RenderFillRectF(ren, &r);
}

static float
textWidth(const char *s, float sc)
{
  return (float)strlen(s) * 6 * sc - sc;
}

static void
textRaw(const char *s, float x, float y, float sc)
{
  for (; *s; s++, x += 6 * sc) {
    const char *g = font_glyph(*s);
    int i;
    if (!g) continue;
    for (i = 0; i < 35; i++)
      if (g[i] == '#') rect(x + (i % 5) * sc, y + (i / 5) * sc, sc, sc);
  }
}

static void
text(const char *s, float x, float y, float sc, SDL_Color c)
{
  SDL_SetRenderDrawColor(ren, 0, 0, 0, 190);
  textRaw(s, x + 1, y + 1, sc);
  SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
  textRaw(s, x, y, sc);
}

static void
textC(const char *s, float y, float sc, SDL_Color c)
{
  text(s, (LW - textWidth(s, sc)) / 2, y, sc, c);
}

static const SDL_Color WHITE = { 245, 245, 245, 255 };
typedef struct { float f0, f1, dur, t, delay, vol, phase; int wave, on; } voice_t;
static voice_t voices[MAXVOICES];
static SDL_AudioDeviceID audio;
static int audioRate = 44100;
static const signed char MELODY[64] = {
  74,0,81,77,0,76,72,0, 69,-1,74,0,77,76,0,72,
  70,0,77,74,0,72,69,0, 65,-1,69,72,0,74,76,0,
  74,0,81,77,0,84,81,0, 77,-1,74,0,81,79,0,77,
  76,0,72,79,0,76,72,0, 69,-1,73,76,0,81,73,0
};
static const signed char ROOTS[8] = {38,41,34,41,38,34,36,33};

typedef struct { float freq, phase, t, dur, vol; int wave; } mvoice_t;
static mvoice_t mLead, mBass, mDrum;
static int musicOn = 1;
static int musicStep;
static float musicClock;

static float
midiFreq(int n)
{
  return 440.0f * powf(2.0f, (n - 69) / 12.0f);
}

static void
musicTick(void)   /* called every sixteenth note */
{
  int step = musicStep % 128, bar = step / 16, inBar = step % 16;

  if (inBar % 2 == 0) {
    int m = MELODY[step / 2];
    if (m > 0) { mLead.freq = midiFreq(m); mLead.t = 0; mLead.dur = 0.0f; mLead.vol = 0.055f; }
    else if (m == 0) mLead.vol = 0;
    /* a note lasts until the next one: dur 0 means "sustain" */
  }
  {
    static const signed char BASS[16] = { 0, -1, 12, -1, 0, -1, 12, -1, 0, -1, 12, -1, 7, -1, 12, -1 };
    if (BASS[inBar] >= 0) {
      mBass.freq = midiFreq(ROOTS[bar] + BASS[inBar]);
      mBass.t = 0; mBass.dur = 0.11f; mBass.vol = 0.09f;
    }
  }
  if (inBar == 0 || inBar == 8 || inBar == 10) { mDrum.wave = 0; mDrum.t = 0; mDrum.dur = 0.12f; mDrum.vol = 0.16f; }
  else if (inBar == 4 || inBar == 12) { mDrum.wave = 2; mDrum.t = 0; mDrum.dur = 0.12f; mDrum.vol = 0.07f; }
  else if (inBar % 2 == 0) { mDrum.wave = 3; mDrum.t = 0; mDrum.dur = 0.03f; mDrum.vol = 0.03f; }
  musicStep++;
}

static float
musicSample(float dt)
{
  float s = 0, k, x;

  musicClock += dt;
  while (musicClock >= 60.0f / 126 / 4) { musicClock -= 60.0f / 126 / 4; musicTick(); }

  /* lead: square with 25 % duty, slight vibrato, soft decay */
  if (mLead.vol > 0) {
    float vib = 1 + 0.004f * sinf(mLead.t * 30);
    mLead.phase += mLead.freq * vib * dt;
    mLead.phase -= floorf(mLead.phase);
    x = mLead.phase < 0.25f ? 1 : -0.33f;
    s += x * mLead.vol * (0.55f + 0.45f * expf(-mLead.t * 6));
    mLead.t += dt;
  }
  /* bass: triangle, short notes */
  if (mBass.t < mBass.dur) {
    k = mBass.t / mBass.dur;
    mBass.phase += mBass.freq * dt;
    mBass.phase -= floorf(mBass.phase);
    s += (4 * fabsf(mBass.phase - 0.5f) - 1) * mBass.vol * (1 - k * k);
    mBass.t += dt;
  }
  /* drums: kick (falling sine), snare and hi-hat (noise) */
  if (mDrum.t < mDrum.dur) {
    k = mDrum.t / mDrum.dur;
    if (mDrum.wave == 0) {
      mDrum.phase += (150 - 110 * k) * dt;
      mDrum.phase -= floorf(mDrum.phase);
      x = sinf(mDrum.phase * 2 * PI);
    }
    else
      x = (float)rand() / RAND_MAX * 2 - 1;
    s += x * mDrum.vol * (1 - k) * (1 - k);
    mDrum.t += dt;
  }
  return s;
}

static void
audioCallback(void *ud, Uint8 *stream, int len)
{
  float *out = (float *)stream;
  int n = len / (int)sizeof(float), i, v;
  float dt = 1.0f / audioRate;

  (void)ud;
  for (i = 0; i < n; i++) {
    float s = musicOn ? musicSample(dt) : 0;
    for (v = 0; v < MAXVOICES; v++) {
      voice_t *vo = &voices[v];
      float k, f, env, x;
      if (!vo->on) continue;
      if (vo->delay > 0) { vo->delay -= dt; continue; }
      k = vo->t / vo->dur;
      if (k >= 1) { vo->on = 0; continue; }
      f = vo->f0 + (vo->f1 - vo->f0) * k;
      vo->phase += f * dt;
      vo->phase -= floorf(vo->phase);
      env = (1 - k) * (1 - k);
      if (vo->t < 0.004f) env *= vo->t / 0.004f;
      if (vo->wave == 0) x = vo->phase < 0.5f ? 1 : -1;
      else if (vo->wave == 1) x = 4 * fabsf(vo->phase - 0.5f) - 1;
      else x = (float)rand() / RAND_MAX * 2 - 1;
      s += x * env * vo->vol;
      vo->t += dt;
    }
    if (s > 1) s = 1;
    if (s < -1) s = -1;
    out[i] = s;
  }
}

static void
tone(float f0, float f1, float dur, float delay, float vol, int wave)
{
  int v;
  if (!audio) return;
  SDL_LockAudioDevice(audio);
  for (v = 0; v < MAXVOICES; v++) if (!voices[v].on) break;
  if (v == MAXVOICES) v = 0;
  voices[v].f0 = f0; voices[v].f1 = f1; voices[v].dur = dur; voices[v].t = 0;
  voices[v].delay = delay; voices[v].vol = vol; voices[v].wave = wave;
  voices[v].phase = 0; voices[v].on = 1;
  SDL_UnlockAudioDevice(audio);
}

static void
initAudio(void)
{
  SDL_AudioSpec want, have;
  if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) return;
  SDL_zero(want);
  want.freq = 44100; want.format = AUDIO_F32SYS; want.channels = 1;
  want.samples = 512; want.callback = audioCallback;
  audio = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
  if (!audio) return;
  audioRate = have.freq;
  SDL_PauseAudioDevice(audio, 0);
}


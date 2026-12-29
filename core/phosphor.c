/* Phosphor Saver - shared renderer (C99). A port of the render loop and playlist in
   web/index.html; the shaders and shot table come from shaders.h, which
   shaders/gen.js generates from that page. */
#include "glapi.h"
#include "phosphor.h"
#include "../shaders/shaders.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#  define X(ret, name, args) ret (APIENTRY *ph_##name) args = 0;
PH_GL_FUNCS(X)
#  undef X
static void *ph_proc(const char *n) {
  void *p = (void *)wglGetProcAddress(n);
  if (!p || p == (void *)1 || p == (void *)2 || p == (void *)3 || p == (void *)-1) {
    char ext[96]; snprintf(ext, sizeof ext, "%sEXT", n);          /* older drivers: EXT framebuffer names */
    p = (void *)wglGetProcAddress(ext);
    if (p == (void *)1 || p == (void *)2 || p == (void *)3 || p == (void *)-1) p = 0;
  }
  return p;
}
int ph_gl_load(void) {
  int ok = 1;
#  define X(ret, name, args) ph_##name = (ret (APIENTRY *) args) ph_proc(#name); if (!ph_##name) ok = 0;
  PH_GL_FUNCS(X)
#  undef X
  return ok;
}
#else
int ph_gl_load(void) { return 1; }
#endif

#define NLEVELS 5
#define MAXQ 256
#define MAXGROUP 4

typedef struct { GLuint tex, fbo; int w, h; } target;
typedef struct { float ent, flipx, panx, pany, z0, hue, zoom, driftx, drifty, pace, gain, focus, bloom, dust; int fixed; } look_t;
typedef struct { int shot; double d, start, scale; look_t look; } item_t;
typedef struct { int n, idx[MAXGROUP], pending; } group_t;

struct ph {
  GLuint scene[PH_NSCENES], down, comp, vbo;
  target chain[NLEVELS];
  int have_chain, W, H, fill, ordered;
  double pw, ph_, px, py;
  uint32_t session; int cycle, last_scene;
  group_t groups[PH_NSHOTS]; int ngroups, black_shot;
  item_t q[MAXQ]; int qn; double q_end;
  long last_frame;
  char err[512];
};

/* ---- GL helpers ---------------------------------------------------------- */
static GLuint compile(ph_t *p, GLenum type, const char *src, const char *what) {
  GLuint s = glCreateShader(type); GLint ok = 0;
  glShaderSource(s, 1, &src, 0); glCompileShader(s);
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    if (!p->err[0]) {
      char log[360] = ""; glGetShaderInfoLog(s, sizeof log, 0, log);
      snprintf(p->err, sizeof p->err, "shader '%s': %s", what, log);
    }
    glDeleteShader(s); return 0;
  }
  return s;
}
static GLuint program(ph_t *p, const char *fs, const char *what) {
  GLuint v = compile(p, GL_VERTEX_SHADER, PH_VERT, "vertex"), f = compile(p, GL_FRAGMENT_SHADER, fs, what), pr;
  GLint ok = 0;
  if (!v || !f) return 0;
  pr = glCreateProgram();
  glAttachShader(pr, v); glAttachShader(pr, f);
  glBindAttribLocation(pr, 0, "a");
  glLinkProgram(pr);
  glGetProgramiv(pr, GL_LINK_STATUS, &ok);
  glDeleteShader(v); glDeleteShader(f);
  if (!ok) {
    if (!p->err[0]) { char log[360] = ""; glGetProgramInfoLog(pr, sizeof log, 0, log); snprintf(p->err, sizeof p->err, "link '%s': %s", what, log); }
    glDeleteProgram(pr); return 0;
  }
  return pr;
}
static void u1(GLuint pr, const char *n, double v) { glUniform1f(glGetUniformLocation(pr, n), (GLfloat)v); }
static void u2(GLuint pr, const char *n, double a, double b) { glUniform2f(glGetUniformLocation(pr, n), (GLfloat)a, (GLfloat)b); }

static void make_target(target *t, int w, int h) {
  t->w = w; t->h = h;
  glGenTextures(1, &t->tex); glBindTexture(GL_TEXTURE_2D, t->tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glGenFramebuffers(1, &t->fbo); glBindFramebuffer(GL_FRAMEBUFFER, t->fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t->tex, 0);
}
static void free_chain(ph_t *p) {
  int i;
  if (!p->have_chain) return;
  for (i = 0; i < NLEVELS; i++) { glDeleteTextures(1, &p->chain[i].tex); glDeleteFramebuffers(1, &p->chain[i].fbo); }
  p->have_chain = 0;
}

/* ---- playlist ------------------------------------------------------------
   Shots are grouped (a hold plus its flash inserts). Every cycle the groups are
   reshuffled, a few are left out, and each shot gets its own seed, pan, zoom,
   drift, pace, exposure, mirror, hue shift and length. */
static double rnd(uint32_t *a) {                       /* mulberry32, same stream as the page */
  uint32_t t;
  *a += 0x6D2B79F5u; t = *a;
  t = (t ^ (t >> 15)) * (1u | t);
  t = (t + ((t ^ (t >> 7)) * (61u | t))) ^ t;
  return (double)(t ^ (t >> 14)) / 4294967296.0;
}
static const look_t PLAIN = { 0, 1, 0, 0, 0, 0, .006f, 20.4f, 8.2f, 1, 1, 0, 1, 1, 1 };
/* one shot's look; draws from the random stream in the same order as makeLook() in the page */
static look_t make_look(const ph_shot *sh, uint32_t *r) {
  const double V = PH_VARIATION; look_t L = PLAIN;
  double zr, da, dm, pace, gain, focus, bloom, dust; int out;
#define SR() ((rnd(r) * 2 - 1) * V)
  L.ent = (float)(1 + rnd(r) * 60);
  L.flipx = (PH_CAN_FLIP[sh->scene] && rnd(r) < .5) ? -1.f : 1.f;
  L.panx = (float)((rnd(r) - .5) * 150); L.pany = (float)((rnd(r) - .5) * 50);
  L.z0 = (float)(rnd(r) * .12);
  L.hue = sh->noHue ? 0 : (float)((rnd(r) - .5) * .45);
  L.fixed = 0;
  zr = .07 * (1 + .6 * SR()); out = rnd(r) < .35 * V;               /* how far the shot pushes in over its whole length; sometimes it pulls back instead */
  da = rnd(r) * 6.2832; dm = 22 * (1 + .6 * SR());                  /* how far the picture drifts, in its own direction */
  pace = pow(1.3, SR()); gain = 1 + .12 * SR(); focus = .05 * SR(); bloom = 1 + .3 * SR(); dust = 1 + .6 * SR();
#undef SR
  L.zoom = (float)(out ? -zr : zr);
  if (out) L.z0 += (float)zr;                                       /* start far enough in that pulling back never shows past the frame */
  if (V > 0) { L.driftx = (float)(cos(da) * dm); L.drifty = (float)(sin(da) * dm * .5); }
  L.pace = sh->noHue ? 1 : (float)pace; L.gain = (float)gain; L.focus = sh->noHue ? 0 : (float)focus; L.bloom = (float)bloom; L.dust = (float)dust;
  return L;
}

static void build_groups(ph_t *p) {
  int i;
  p->ngroups = 0; p->black_shot = PH_NSHOTS - 1;
  for (i = 0; i < PH_NSHOTS; i++) {
    const ph_shot *sh = &PH_SHOTS[i];
    group_t *last = p->ngroups ? &p->groups[p->ngroups - 1] : 0;
    if (!strcmp(PH_SCENE_NAME[sh->scene], "black")) { p->black_shot = i; continue; }
    if (last && last->pending && last->n < MAXGROUP) { last->idx[last->n++] = i; last->pending = 0; }
    else if (sh->d < 1 && i + 1 < PH_NSHOTS && PH_SHOTS[i + 1].scene == sh->scene) { group_t *g = &p->groups[p->ngroups++]; g->n = 1; g->idx[0] = i; g->pending = 1; }
    else if (sh->d < 1 && last && last->n < MAXGROUP) last->idx[last->n++] = i;
    else { group_t *g = &p->groups[p->ngroups++]; g->n = 1; g->idx[0] = i; g->pending = 0; }
  }
}
static void push(ph_t *p, int shot, double d, look_t look) {
  item_t *it;
  if (p->qn >= MAXQ) return;
  it = &p->q[p->qn++];
  it->shot = shot; it->d = d; it->start = p->q_end; it->look = look; it->scale = d / PH_SHOTS[shot].d;
  p->q_end += d;
}
static void add_cycle(ph_t *p) {
  uint32_t r = p->session + (uint32_t)p->cycle * 7919u;
  int order[PH_NSHOTS], n = p->ngroups, i, j, k;
  for (i = 0; i < n; i++) order[i] = i;
  if (!p->ordered) {
    int m = 0;
    for (i = n - 1; i > 0; i--) { int t; j = (int)floor(rnd(&r) * (i + 1)); t = order[i]; order[i] = order[j]; order[j] = t; }
    for (i = 0; i < n; i++) if (rnd(&r) > 0.14) order[m++] = order[i];      /* each cycle leaves a few out */
    n = m;
    if (n > 1 && PH_SHOTS[p->groups[order[0]].idx[0]].scene == p->last_scene) {
      int first = order[0]; memmove(order, order + 1, (size_t)(n - 1) * sizeof(int)); order[n - 1] = first;
    }
  }
  for (i = 0; i < n; i++) {
    const group_t *g = &p->groups[order[i]];
    int seen[MAXGROUP], ns = 0; look_t looks[MAXGROUP];
    for (j = 0; j < g->n; j++) {                                            /* shots of one scene in a group share a look */
      const ph_shot *sh = &PH_SHOTS[g->idx[j]];
      double d = sh->d;
      for (k = 0; k < ns; k++) if (seen[k] == sh->scene) break;
      if (k == ns) {
        seen[ns] = sh->scene; looks[ns] = p->ordered ? PLAIN : make_look(sh, &r); ns++;
      }
      if (!p->ordered && sh->d >= 1.8) {                                      /* holds run PH_HOLD_MIN to PH_HOLD_MAX times their listed length; flash inserts keep theirs */
        double k = PH_VARIATION < 0 ? 0 : (PH_VARIATION > 1 ? 1 : PH_VARIATION);
        d = sh->d * (PH_HOLD_MIN + (PH_HOLD_MAX - PH_HOLD_MIN) * (.5 + (rnd(&r) - .5) * k));
        if (d > PH_MAX_SECONDS) d = PH_MAX_SECONDS;
        d = floor(d * PH_FPS + .5) / PH_FPS;
      }
      push(p, g->idx[j], d, looks[k]);
      p->last_scene = sh->scene;
    }
  }
  if (p->ordered || rnd(&r) < .3) push(p, p->black_shot, PH_SHOTS[p->black_shot].d, PLAIN);
  p->cycle++;
}
static double curve(const ph_curve *c, double t) {
  double x = t * PH_CURVE_RATE; int i;
  if (c->n == 1 || x <= 0) return c->v[0];
  if (x >= c->n - 1) return c->v[c->n - 1];
  i = (int)x; x -= i;
  return c->v[i] * (1 - x) + c->v[i + 1] * x;
}

/* ---- public -------------------------------------------------------------- */
ph_t *ph_create(unsigned seed, int ordered, int fill) {
  static const GLfloat tri[6] = { -1, -1, 3, -1, -1, 3 };
  ph_t *p = (ph_t *)calloc(1, sizeof *p);
  int i;
  if (!p) return 0;
  p->session = seed % 1000000000u; p->ordered = ordered; p->fill = fill; p->last_scene = -1; p->last_frame = -1;
  for (i = 0; i < PH_NSCENES; i++) p->scene[i] = program(p, PH_SCENE_SRC[i], PH_SCENE_NAME[i]);
  p->down = program(p, PH_DOWN, "down"); p->comp = program(p, PH_COMP, "composite");
  glGenBuffers(1, &p->vbo); glBindBuffer(GL_ARRAY_BUFFER, p->vbo);
  glBufferData(GL_ARRAY_BUFFER, sizeof tri, tri, GL_STATIC_DRAW);
  build_groups(p);
  return p;
}
const char *ph_error(const ph_t *p) { return p ? p->err : "no renderer"; }

void ph_resize(ph_t *p, int W, int H) {
  double sc; int w, h, i, wide; GLint prev = 0;
  if (W < 2) W = 2;
  if (H < 2) H = 2;
  if (p->have_chain && p->W == W && p->H == H) return;
  p->W = W; p->H = H;
  wide = (double)W / H > 2.4;
  if (wide != (p->fill != 0)) { p->ph_ = H; p->pw = H * 2.4; } else { p->pw = W; p->ph_ = W / 2.4; }
  p->px = (W - p->pw) / 2; p->py = (H - p->ph_) / 2;
  sc = 2400 / p->pw; if (sc > 1) sc = 1;
  w = (int)floor(p->pw * sc + .5); h = (int)floor(p->ph_ * sc + .5);
  if (w < 16) w = 16;
  if (h < 8) h = 8;
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev);
  free_chain(p);
  for (i = 0; i < NLEVELS; i++) { make_target(&p->chain[i], w, h); w >>= 1; h >>= 1; if (w < 2) w = 2; if (h < 2) h = 2; }
  p->have_chain = 1; p->last_frame = -1;
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prev);
}

int ph_draw(ph_t *p, double T, int force) {
  static const char *const TEXN[NLEVELS] = { "uS", "uB1", "uB2", "uB3", "uB4" };
  long gframe; double Tq, t, ts, seed, fo, slow, span, zoom, dx, dy; const item_t *it; const ph_shot *sh; GLuint pr; GLint out_fbo = 0; int k, f;
  if (!p || !p->have_chain || !p->down || !p->comp) return 0;
  if (T < 0) T = 0;
  gframe = (long)floor(T * PH_FPS);
  if (gframe == p->last_frame && !force) return 0;
  p->last_frame = gframe;
  Tq = floor(T * PH_FPS + 1e-4) / PH_FPS;
  while (p->q_end <= Tq + 1) {
    if (p->qn > MAXQ - PH_NSHOTS - 2) break;
    add_cycle(p);
  }
  k = 0;
  while (k < p->qn - 1 && p->q[k].start + p->q[k].d <= Tq + 1e-6) k++;
  if (k) { memmove(p->q, p->q + k, (size_t)(p->qn - k) * sizeof(item_t)); p->qn -= k; }
  if (!p->qn) return 0;
  it = &p->q[0]; sh = &PH_SHOTS[it->shot];
  t = Tq - it->start; if (t < 0) t = 0;
  t /= it->scale;                                        /* shot-local time, normalised to its authored length */
  /* the focus, glow and glitch curves follow the stretched shot; the scene itself keeps moving at its
     own pace however long it is held (the title shot is the exception: it is timed to its length) */
  slow = 1;
  if (sh->noHue) slow = 1 / it->scale;
  else if (PH_SPAN_CAP[sh->scene] > 0 && PH_SPAN_CAP[sh->scene] * sh->d / it->d < 1) slow = PH_SPAN_CAP[sh->scene] * sh->d / it->d;   /* scenes whose shapes would travel out of the picture slow down instead */
  ts = t * it->scale * slow * it->look.pace;
  /* the push in and the drift cover a set distance over the whole shot, however long it is held */
  span = it->d * slow * it->look.pace; if (span < 6) span = 6;
  if (it->look.fixed) { zoom = .006; dx = 1.5; dy = .6; }
  else { zoom = it->look.zoom / span; dx = it->look.driftx / span; dy = it->look.drifty / span; }
  pr = p->scene[sh->scene];
  f = (int)(gframe % 4096);
  seed = 3.1 + sh->scene * 7.77 + it->look.ent;

  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &out_fbo);
  glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_SCISSOR_TEST);
  glBindBuffer(GL_ARRAY_BUFFER, p->vbo);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);

  /* 1. scene */
  glBindFramebuffer(GL_FRAMEBUFFER, p->chain[0].fbo); glViewport(0, 0, p->chain[0].w, p->chain[0].h);
  if (pr) {
    glUseProgram(pr);
    u2(pr, "uRes", p->chain[0].w, p->chain[0].h);
    u1(pr, "uT", ts); u1(pr, "uSeed", seed + sh->seedOff); u1(pr, "uEnt", it->look.ent);
    u2(pr, "uFlip", it->look.flipx, 1); u2(pr, "uPan", it->look.panx, it->look.pany);
    u1(pr, "uZ0", it->look.z0); u1(pr, "uHue", it->look.hue); u1(pr, "uVar", sh->var);
    u1(pr, "uFrame", f); u1(pr, "uZoom", zoom); u2(pr, "uDrift", dx, dy);
    u1(pr, "uGlitch", curve(&sh->c[4], t));
    glDrawArrays(GL_TRIANGLES, 0, 3);
  } else { glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); }

  /* 2. blur pyramid */
  glUseProgram(p->down);
  glActiveTexture(GL_TEXTURE0);
  for (k = 1; k < NLEVELS; k++) {
    const target *src = &p->chain[k - 1], *dst = &p->chain[k];
    glBindFramebuffer(GL_FRAMEBUFFER, dst->fbo); glViewport(0, 0, dst->w, dst->h);
    glBindTexture(GL_TEXTURE_2D, src->tex);
    glUniform1i(glGetUniformLocation(p->down, "uTex"), 0);
    u2(p->down, "uTexel", 1.0 / src->w, 1.0 / src->h);
    u2(p->down, "uSize", dst->w, dst->h);
    glDrawArrays(GL_TRIANGLES, 0, 3);
  }

  /* 3. film composite */
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)out_fbo); glViewport(0, 0, p->W, p->H);
  glUseProgram(p->comp);
  for (k = 0; k < NLEVELS; k++) {
    glActiveTexture(GL_TEXTURE0 + k); glBindTexture(GL_TEXTURE_2D, p->chain[k].tex);
    glUniform1i(glGetUniformLocation(p->comp, TEXN[k]), k);
  }
  u2(p->comp, "uPic", p->pw, p->ph_); u2(p->comp, "uOff", p->px, p->py);
  fo = curve(&sh->c[0], t) + it->look.focus; if (fo < 0) fo = 0;
  u1(p->comp, "uFocus", fo); u1(p->comp, "uBloom", curve(&sh->c[1], t) * it->look.bloom);
  u1(p->comp, "uDust", curve(&sh->c[2], t) * it->look.dust); u1(p->comp, "uGain", curve(&sh->c[3], t) * it->look.gain);
  u1(p->comp, "uFrame", f); u1(p->comp, "uSeed", seed);
  glDrawArrays(GL_TRIANGLES, 0, 3);
  glActiveTexture(GL_TEXTURE0);
  glUseProgram(0);
  return 1;
}

void ph_destroy(ph_t *p) {
  int i;
  if (!p) return;
  free_chain(p);
  for (i = 0; i < PH_NSCENES; i++) if (p->scene[i]) glDeleteProgram(p->scene[i]);
  if (p->down) glDeleteProgram(p->down);
  if (p->comp) glDeleteProgram(p->comp);
  glDeleteBuffers(1, &p->vbo);
  free(p);
}

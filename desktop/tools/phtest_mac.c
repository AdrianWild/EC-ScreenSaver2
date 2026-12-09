/* macOS check tool: renders frames offscreen with the shared renderer and writes BMPs.
   usage: phtest out_prefix seed ordered t1 [t2 ...]   (PH_W / PH_H set the frame size) */
#define GL_SILENCE_DEPRECATION 1
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/phosphor.h"
static void bmp(const char *path, int w, int h, const unsigned char *rgba) {
  FILE *f = fopen(path, "wb"); int row = (w * 3 + 3) & ~3, size = 54 + row * h, y, x;
  unsigned char hd[54] = { 'B', 'M' }; unsigned char *line = calloc(1, row);
  memcpy(hd + 2, &size, 4); hd[10] = 54; hd[14] = 40; memcpy(hd + 18, &w, 4); memcpy(hd + 22, &h, 4); hd[26] = 1; hd[28] = 24;
  fwrite(hd, 1, 54, f);
  for (y = 0; y < h; y++) { for (x = 0; x < w; x++) { const unsigned char *p = rgba + (y * w + x) * 4; line[x * 3] = p[2]; line[x * 3 + 1] = p[1]; line[x * 3 + 2] = p[0]; } fwrite(line, 1, row, f); }
  fclose(f); free(line);
}
int main(int argc, char **argv) {
  CGLPixelFormatAttribute at[] = { kCGLPFAAccelerated, kCGLPFAColorSize, 24, 0 };
  CGLPixelFormatObj pf; GLint n; CGLContextObj cx; GLuint tex, fbo; int W = getenv("PH_W") ? atoi(getenv("PH_W")) : 1920, H = getenv("PH_H") ? atoi(getenv("PH_H")) : 800, i; ph_t *p; unsigned char *px;
  if (argc < 5) return 2;
  if (CGLChoosePixelFormat(at, &pf, &n) || CGLCreateContext(pf, 0, &cx)) { fprintf(stderr, "no GL context\n"); return 1; }
  CGLSetCurrentContext(cx);
  printf("GL %s | GLSL %s | %s\n", glGetString(GL_VERSION), glGetString(GL_SHADING_LANGUAGE_VERSION), glGetString(GL_RENDERER));
  glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
  p = ph_create((unsigned)atoi(argv[2]), atoi(argv[3]), 0);
  if (ph_error(p)[0]) { fprintf(stderr, "ERROR %s\n", ph_error(p)); return 1; }
  ph_resize(p, W, H);
  px = malloc(W * H * 4);
  for (i = 4; i < argc; i++) {
    char path[512]; double T = atof(argv[i]);
    /* walk the playlist forward the way a live run would */
    ph_draw(p, T, 1); glFinish();
    glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px);
    snprintf(path, sizeof path, "%s_%04d.bmp", argv[1], i - 3); bmp(path, W, H, px);
  }
  printf("ok, GL error %d\n", glGetError());
  return 0;
}

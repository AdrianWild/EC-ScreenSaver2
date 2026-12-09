/* Phosphor Saver - Linux / X11 (GLX). Works as an XScreenSaver module and on its own.
     -root                 draw on the root window (XScreenSaver full screen)
     -window-id 0xNNN      draw into an existing window (XScreenSaver, xfce4-screensaver...)
     -fullscreen           own full-screen window; any key or click quits
     (no arguments)        own 1200x500 window
     -ordered              fixed shot order      -fill   crop instead of letterbox
     -seed N               repeatable run */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <GL/glx.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "../core/phosphor.h"

static double now_s(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return ts.tv_sec + ts.tv_nsec * 1e-9; }

int main(int argc, char **argv) {
  Display *d; Window win = 0, root; XVisualInfo *vi = NULL, tmpl; XWindowAttributes wa; GLXContext cx; ph_t *ph;
  int i, n, own = 0, fullscreen = 0, ordered = 0, fill = 0, use_root = 0, running = 1;
  unsigned seed = (unsigned)time(NULL) ^ ((unsigned)getpid() << 12);
  double t0; Atom wm_delete;
  const char *env = getenv("XSCREENSAVER_WINDOW");

  for (i = 1; i < argc; i++) {
    const char *a = argv[i]; if (a[0] == '-' && a[1] == '-') a++;
    if (!strcmp(a, "-root")) use_root = 1;
    else if (!strcmp(a, "-window-id") && i + 1 < argc) win = (Window)strtoul(argv[++i], NULL, 0);
    else if (!strcmp(a, "-fullscreen")) fullscreen = 1;
    else if (!strcmp(a, "-ordered")) ordered = 1;
    else if (!strcmp(a, "-fill")) fill = 1;
    else if (!strcmp(a, "-seed") && i + 1 < argc) seed = (unsigned)strtoul(argv[++i], NULL, 0);
    else if (!strcmp(a, "-window")) ;
    else { fprintf(stderr, "usage: %s [-root | -window-id ID | -fullscreen] [-ordered] [-fill] [-seed N]\n", argv[0]); return 2; }
  }
  d = XOpenDisplay(NULL);
  if (!d) { fprintf(stderr, "phosphor: cannot open display\n"); return 1; }
  root = DefaultRootWindow(d);
  if (!win && env && *env && (use_root || !fullscreen)) win = (Window)strtoul(env, NULL, 0);
  if (!win && use_root) win = root;

  if (win) {                                         /* draw into someone else's window */
    if (!XGetWindowAttributes(d, win, &wa)) { fprintf(stderr, "phosphor: bad window\n"); return 1; }
    tmpl.visualid = XVisualIDFromVisual(wa.visual);
    vi = XGetVisualInfo(d, VisualIDMask, &tmpl, &n);
  } else {
    int attr[] = { GLX_RGBA, GLX_DOUBLEBUFFER, GLX_RED_SIZE, 8, GLX_GREEN_SIZE, 8, GLX_BLUE_SIZE, 8, None };
    XSetWindowAttributes swa; int w = 1200, h = 500;
    own = 1;
    vi = glXChooseVisual(d, DefaultScreen(d), attr);
    if (!vi) { fprintf(stderr, "phosphor: no suitable GLX visual\n"); return 1; }
    if (fullscreen) { w = DisplayWidth(d, DefaultScreen(d)); h = DisplayHeight(d, DefaultScreen(d)); }
    swa.colormap = XCreateColormap(d, root, vi->visual, AllocNone);
    swa.background_pixel = 0; swa.border_pixel = 0;
    swa.event_mask = KeyPressMask | ButtonPressMask | StructureNotifyMask;
    win = XCreateWindow(d, root, 0, 0, (unsigned)w, (unsigned)h, 0, vi->depth, InputOutput, vi->visual,
                        CWColormap | CWBackPixel | CWBorderPixel | CWEventMask, &swa);
    XStoreName(d, win, "Phosphor Saver");
    if (fullscreen) {
      Atom st = XInternAtom(d, "_NET_WM_STATE", False), fs = XInternAtom(d, "_NET_WM_STATE_FULLSCREEN", False);
      char none[8] = { 0 }; XColor c; Pixmap pm = XCreateBitmapFromData(d, win, none, 8, 8);
      memset(&c, 0, sizeof c);
      XChangeProperty(d, win, st, XA_ATOM, 32, PropModeReplace, (unsigned char *)&fs, 1);
      XDefineCursor(d, win, XCreatePixmapCursor(d, pm, pm, &c, &c, 0, 0));
    }
    XMapRaised(d, win);
  }
  if (!vi) { fprintf(stderr, "phosphor: window has no usable visual\n"); return 1; }
  cx = glXCreateContext(d, vi, NULL, True);
  if (!cx || !glXMakeCurrent(d, win, cx)) { fprintf(stderr, "phosphor: cannot create an OpenGL context for this window\n"); return 1; }
  wm_delete = XInternAtom(d, "WM_DELETE_WINDOW", False);
  if (own) XSetWMProtocols(d, win, &wm_delete, 1);

  ph = ph_create(seed, ordered, fill);
  if (!ph || ph_error(ph)[0]) { fprintf(stderr, "phosphor: %s\n", ph_error(ph)); return 1; }
  t0 = now_s();
  while (running) {
    while (own && XPending(d)) {
      XEvent e; XNextEvent(d, &e);
      if (e.type == ClientMessage && (Atom)e.xclient.data.l[0] == wm_delete) running = 0;
      if (fullscreen && (e.type == KeyPress || e.type == ButtonPress)) running = 0;
      if (e.type == KeyPress && XLookupKeysym(&e.xkey, 0) == XK_Escape) running = 0;
    }
    if (!XGetWindowAttributes(d, win, &wa)) break;
    ph_resize(ph, wa.width, wa.height);
    if (ph_draw(ph, now_s() - t0, 0)) glXSwapBuffers(d, win);
    usleep(5000);                                     /* the picture steps at 24 fps */
  }
  ph_destroy(ph);
  glXMakeCurrent(d, None, NULL); glXDestroyContext(d, cx);
  if (own) XDestroyWindow(d, win);
  XCloseDisplay(d);
  return 0;
}

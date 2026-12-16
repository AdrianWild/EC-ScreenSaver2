/* Phosphor Saver - Windows screen saver (.scr). Plain Win32 + WGL, no scrnsave.lib.
     /s           run full screen on every monitor
     /p <hwnd>    preview inside the Screen Saver Settings dialog
     /c           settings (there are none)
     /w           run in a window (for testing) */
#include <windows.h>
#include <GL/gl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../core/phosphor.h"

#define MAXWIN 16
typedef struct { HWND hwnd; HDC dc; HGLRC rc; ph_t *ph; int w, h; } win_t;
static win_t wins[MAXWIN];
static int nwins = 0, g_mode = 's', g_quit = 0, g_have_mouse = 0;
static POINT g_mouse0;
static unsigned g_seed;
static const char CLASS_NAME[] = "PhosphorSaverWindow";

static LRESULT CALLBACK wndproc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
  switch (m) {
  case WM_SETCURSOR: if (g_mode == 's') { SetCursor(NULL); return TRUE; } break;
  case WM_MOUSEMOVE:
    if (g_mode == 's') {
      POINT p; GetCursorPos(&p);
      if (!g_have_mouse) { g_mouse0 = p; g_have_mouse = 1; }
      else if (abs(p.x - g_mouse0.x) > 6 || abs(p.y - g_mouse0.y) > 6) g_quit = 1;
    }
    return 0;
  case WM_KEYDOWN: case WM_SYSKEYDOWN: case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN:
    if (g_mode == 's' || (g_mode == 'w' && m == WM_KEYDOWN && wp == VK_ESCAPE)) g_quit = 1;
    return 0;
  case WM_ACTIVATEAPP: if (g_mode == 's' && !wp) g_quit = 1; return 0;
  case WM_SYSCOMMAND: if (g_mode == 's' && ((wp & 0xFFF0) == SC_SCREENSAVE || (wp & 0xFFF0) == SC_MONITORPOWER)) return 0; break;
  case WM_ERASEBKGND: return 1;
  case WM_PAINT: ValidateRect(h, NULL); return 0;
  case WM_CLOSE: g_quit = 1; return 0;
  case WM_DESTROY: if (g_mode != 's') g_quit = 1; return 0;
  }
  return DefWindowProcA(h, m, wp, lp);
}

static int add_window(HWND parent, DWORD style, DWORD ex, int x, int y, int w, int h) {
  static const PIXELFORMATDESCRIPTOR pfd = { sizeof(PIXELFORMATDESCRIPTOR), 1,
    PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, PFD_MAIN_PLANE, 0, 0, 0, 0 };
  win_t *wn; int pf;
  if (nwins >= MAXWIN) return 0;
  wn = &wins[nwins];
  wn->hwnd = CreateWindowExA(ex, CLASS_NAME, "Phosphor Saver", style, x, y, w, h, parent, NULL, GetModuleHandleA(NULL), NULL);
  if (!wn->hwnd) return 0;
  wn->dc = GetDC(wn->hwnd);
  pf = ChoosePixelFormat(wn->dc, &pfd);
  if (!pf || !SetPixelFormat(wn->dc, pf, &pfd)) return 0;
  wn->rc = wglCreateContext(wn->dc);
  if (!wn->rc || !wglMakeCurrent(wn->dc, wn->rc)) return 0;
  if (!ph_gl_load()) return 0;
  {
    typedef BOOL (WINAPI *swapfn)(int);
    swapfn swap = (swapfn)(void *)wglGetProcAddress("wglSwapIntervalEXT");
    if (swap) swap(1);
  }
  wn->ph = ph_create(g_seed, 0, 0);
  if (!wn->ph || ph_error(wn->ph)[0]) return 0;
  nwins++;
  return 1;
}

static BOOL CALLBACK mon_cb(HMONITOR mon, HDC dc, LPRECT r, LPARAM lp) {
  (void)mon; (void)dc; (void)lp;
  add_window(NULL, WS_POPUP | WS_VISIBLE, WS_EX_TOPMOST, r->left, r->top, r->right - r->left, r->bottom - r->top);
  return TRUE;
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show) {
  WNDCLASSA wc; HWND parent = NULL; const char *c = cmd; LARGE_INTEGER freq, t0; int i;
  (void)prev; (void)show;
  g_mode = 'c';
  while (*c == ' ' || *c == '"') c++;
  if (*c == '/' || *c == '-') {
    char k = (char)(c[1] | 0x20);
    if (k == 's' || k == 'p' || k == 'c' || k == 'w') g_mode = k;
    if (k == 'p' || k == 'c') {
      c += 2; while (*c == ' ' || *c == ':') c++;
      if (*c) parent = (HWND)(INT_PTR)_strtoui64(c, NULL, 10);
    }
  }
  if (g_mode == 'c') {
    MessageBoxA(parent, "Phosphor Saver has no settings.\n\nEach run plays the screens in a new order with new detail.", "Phosphor Saver", MB_OK | MB_ICONINFORMATION);
    return 0;
  }
  if (g_mode == 'p' && !parent) return 0;

  memset(&wc, 0, sizeof wc);
  wc.style = CS_OWNDC; wc.lpfnWndProc = wndproc; wc.hInstance = inst; wc.lpszClassName = CLASS_NAME;
  wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH); wc.hCursor = LoadCursor(NULL, IDC_ARROW);
  RegisterClassA(&wc);
  QueryPerformanceFrequency(&freq); QueryPerformanceCounter(&t0);
  g_seed = (unsigned)(t0.QuadPart ^ GetTickCount() ^ (GetCurrentProcessId() << 12));

  if (g_mode == 'p') {
    RECT r; GetClientRect(parent, &r);
    add_window(parent, WS_CHILD | WS_VISIBLE, 0, 0, 0, r.right, r.bottom);
  } else if (g_mode == 'w') {
    add_window(NULL, WS_OVERLAPPEDWINDOW | WS_VISIBLE, 0, CW_USEDEFAULT, CW_USEDEFAULT, 1200, 540);
  } else {
    EnumDisplayMonitors(NULL, NULL, mon_cb, 0);
    if (nwins) { SetForegroundWindow(wins[0].hwnd); SetFocus(wins[0].hwnd); }
  }
  if (!nwins) {
    if (getenv("PHOSPHOR_SELFTEST")) { FILE *f = fopen(getenv("PHOSPHOR_SELFTEST"), "wb"); if (f) { fprintf(f, "FAILED: %s", wins[0].ph ? ph_error(wins[0].ph) : "no OpenGL 2.1 context"); fclose(f); } return 1; }
    if (g_mode != 'p') MessageBoxA(NULL, "Phosphor Saver needs OpenGL 2.1 with framebuffer objects.\nUpdating the graphics driver usually fixes this.", "Phosphor Saver", MB_OK | MB_ICONWARNING);
    return 1;
  }

  while (!g_quit) {
    MSG msg; LARGE_INTEGER now; double T; int drew = 0;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
      if (msg.message == WM_QUIT) g_quit = 1;
      TranslateMessage(&msg); DispatchMessageA(&msg);
    }
    if (g_mode == 'p' && !IsWindow(parent)) break;
    QueryPerformanceCounter(&now);
    T = (double)(now.QuadPart - t0.QuadPart) / (double)freq.QuadPart;
    for (i = 0; i < nwins; i++) {
      RECT r; win_t *wn = &wins[i];
      if (!IsWindow(wn->hwnd)) { g_quit = 1; break; }
      GetClientRect(wn->hwnd, &r);
      wglMakeCurrent(wn->dc, wn->rc);
      ph_resize(wn->ph, r.right, r.bottom);
      if (ph_draw(wn->ph, T, 0)) { SwapBuffers(wn->dc); drew = 1; }
    }
    if (!drew) Sleep(4);                           /* the picture steps at 24 fps; idle between steps */
    if (g_mode == 'w' && T > 3.0 && getenv("PHOSPHOR_SELFTEST")) {   /* build check: save one frame and quit */
      RECT r; int w, h, row, y; unsigned char *px, hd[54] = { 'B', 'M' }; FILE *f; DWORD size;
      GetClientRect(wins[0].hwnd, &r); w = r.right; h = r.bottom; row = (w * 3 + 3) & ~3; size = 54 + row * h;
      px = (unsigned char *)calloc(1, (size_t)row * h);
      wglMakeCurrent(wins[0].dc, wins[0].rc); ph_draw(wins[0].ph, T, 1);
      glPixelStorei(GL_PACK_ALIGNMENT, 4); glReadPixels(0, 0, w, h, 0x80E0 /* GL_BGR */, GL_UNSIGNED_BYTE, px);
      f = fopen(getenv("PHOSPHOR_SELFTEST"), "wb");
      if (f) {
        memcpy(hd + 2, &size, 4); hd[10] = 54; hd[14] = 40; memcpy(hd + 18, &w, 4); memcpy(hd + 22, &h, 4); hd[26] = 1; hd[28] = 24;
        fwrite(hd, 1, 54, f); for (y = 0; y < h; y++) fwrite(px + (size_t)y * row, 1, row, f);
        fprintf(f, "\nGL %s | %s", (const char *)glGetString(GL_VERSION), (const char *)glGetString(GL_RENDERER)); fclose(f);
      }
      free(px); g_quit = 1;
    }
  }
  for (i = 0; i < nwins; i++) {
    wglMakeCurrent(wins[i].dc, wins[i].rc); ph_destroy(wins[i].ph);
    wglMakeCurrent(NULL, NULL); wglDeleteContext(wins[i].rc);
    if (IsWindow(wins[i].hwnd)) { ReleaseDC(wins[i].hwnd, wins[i].dc); DestroyWindow(wins[i].hwnd); }
  }
  return 0;
}

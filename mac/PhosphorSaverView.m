/* Phosphor Saver - macOS screen saver module (ScreenSaverView hosting an OpenGL view). */
#define GL_SILENCE_DEPRECATION 1
#import <ScreenSaver/ScreenSaver.h>
#import <Cocoa/Cocoa.h>
#import <OpenGL/gl.h>
#include "../core/phosphor.h"

static CFAbsoluteTime gStart = 0;      /* shared by every display so they stay in step */
static unsigned gSeed = 0;

@interface PhosphorSaverView : ScreenSaverView {
  NSOpenGLView *_gl;
  ph_t *_ph;
  BOOL _failed;
}
@end

@implementation PhosphorSaverView

- (instancetype)initWithFrame:(NSRect)frame isPreview:(BOOL)isPreview {
  self = [super initWithFrame:frame isPreview:isPreview];
  if (self) {
    if (gStart == 0) { gStart = CFAbsoluteTimeGetCurrent(); gSeed = arc4random(); }
    NSOpenGLPixelFormatAttribute attrs[] = { NSOpenGLPFAAccelerated, NSOpenGLPFADoubleBuffer, NSOpenGLPFAColorSize, 24, 0 };
    NSOpenGLPixelFormat *pf = [[NSOpenGLPixelFormat alloc] initWithAttributes:attrs];
    if (!pf) {
      NSOpenGLPixelFormatAttribute soft[] = { NSOpenGLPFADoubleBuffer, NSOpenGLPFAColorSize, 24, 0 };
      pf = [[NSOpenGLPixelFormat alloc] initWithAttributes:soft];
    }
    _gl = [[NSOpenGLView alloc] initWithFrame:self.bounds pixelFormat:pf];
    _gl.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    _gl.wantsBestResolutionOpenGLSurface = YES;
    [self addSubview:_gl];
    self.animationTimeInterval = 1.0 / 60.0;
  }
  return self;
}

- (void)dealloc {
  if (_ph) { [[_gl openGLContext] makeCurrentContext]; ph_destroy(_ph); _ph = NULL; }
}

- (void)startAnimation {
  [super startAnimation];
  GLint one = 1;
  [[_gl openGLContext] setValues:&one forParameter:NSOpenGLContextParameterSwapInterval];
}

- (void)drawRect:(NSRect)rect {
  [[NSColor blackColor] setFill];
  NSRectFill(rect);
}

- (void)animateOneFrame {
  NSOpenGLContext *cx = [_gl openGLContext];
  if (!cx || _failed) return;
  [cx makeCurrentContext];
  if (!_ph) {
    _ph = ph_create(gSeed, 0, 0);
    if (!_ph || ph_error(_ph)[0]) {
      NSLog(@"PhosphorSaver: %s", ph_error(_ph));
      _failed = YES;
      glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); [cx flushBuffer];
      return;
    }
  }
  NSRect px = [_gl convertRectToBacking:_gl.bounds];
  ph_resize(_ph, (int)px.size.width, (int)px.size.height);
  if (ph_draw(_ph, CFAbsoluteTimeGetCurrent() - gStart, 0)) [cx flushBuffer];
}

- (BOOL)hasConfigureSheet { return NO; }
- (NSWindow *)configureSheet { return nil; }

@end

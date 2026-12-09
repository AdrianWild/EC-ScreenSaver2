/* macOS check tool: loads the built .saver the way the system does, runs it in a small
   window for a moment and saves what it drew.  usage: savertest path/to.saver out.bmp */
#define GL_SILENCE_DEPRECATION 1
#import <Cocoa/Cocoa.h>
#import <ScreenSaver/ScreenSaver.h>
#import <OpenGL/gl.h>
#import <objc/runtime.h>
int main(int argc, char **argv) {
  @autoreleasepool {
    if (argc < 3) return 2;
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];
    NSBundle *b = [NSBundle bundleWithPath:@(argv[1])];
    NSError *err = nil;
    if (![b loadAndReturnError:&err]) { NSLog(@"load failed: %@", err); return 1; }
    Class cls = [b principalClass];
    printf("principal class: %s, is ScreenSaverView subclass: %d\n", class_getName(cls), [cls isSubclassOfClass:[ScreenSaverView class]]);
    NSRect r = NSMakeRect(80, 80, 960, 400);
    NSWindow *w = [[NSWindow alloc] initWithContentRect:r styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
    ScreenSaverView *v = [[cls alloc] initWithFrame:NSMakeRect(0, 0, 960, 400) isPreview:NO];
    [w setContentView:v]; [w orderFront:nil];
    [v startAnimation];
    NSDate *end = [NSDate dateWithTimeIntervalSinceNow:3.0]; int frames = 0;
    while ([end timeIntervalSinceNow] > 0) {
      [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:1.0 / 60]];
      [v animateOneFrame]; frames++;
    }
    NSOpenGLView *gl = nil;
    for (NSView *s in v.subviews) if ([s isKindOfClass:[NSOpenGLView class]]) gl = (NSOpenGLView *)s;
    [[gl openGLContext] makeCurrentContext];
    NSRect px = [gl convertRectToBacking:gl.bounds]; int W = px.size.width, H = px.size.height;
    unsigned char *buf = malloc(W * H * 4);
    glReadBuffer(GL_FRONT); glReadPixels(0, 0, W, H, GL_BGRA, GL_UNSIGNED_BYTE, buf);
    long sum = 0; for (int i = 0; i < W * H * 4; i += 4) sum += buf[i] + buf[i + 1] + buf[i + 2];
    printf("frames %d, surface %dx%d, mean level %.2f, GL error %d\n", frames, W, H, sum / (3.0 * W * H), glGetError());
    FILE *f = fopen(argv[2], "wb"); int row = (W * 3 + 3) & ~3, size = 54 + row * H; unsigned char hd[54] = { 'B', 'M' };
    memcpy(hd + 2, &size, 4); hd[10] = 54; hd[14] = 40; memcpy(hd + 18, &W, 4); memcpy(hd + 22, &H, 4); hd[26] = 1; hd[28] = 24;
    fwrite(hd, 1, 54, f); unsigned char *line = calloc(1, row);
    for (int y = 0; y < H; y++) { for (int x = 0; x < W; x++) memcpy(line + x * 3, buf + (y * W + x) * 4, 3); fwrite(line, 1, row, f); }
    fclose(f);
    [v stopAnimation]; [w close];
  }
  return 0;
}

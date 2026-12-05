#import <UIKit/UIKit.h>
#import <QuartzCore/QuartzCore.h>
#include "ff_game.h"

extern "C" {
    void ff_set_flag(int id, int on);
    int  ff_copy_snapshot(ff::Entity* out, int maxN);
}

static ff::Entity gBuf[128];
@interface FFDrawView : UIView @end

@implementation FFDrawView {
    CADisplayLink* _link;
}
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    self.backgroundColor = [UIColor clearColor]; self.opaque = NO; self.userInteractionEnabled = NO;
    _link = [CADisplayLink displayLinkWithTarget:self selector:@selector(tick)];
    [_link addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
    return self;
}
- (void)tick { [self setNeedsDisplay]; }
- (void)drawRect:(CGRect)rect {
    ff::Settings& cfg = ff::settings();
    if (!cfg.esp) return;
    int n = ff_copy_snapshot(gBuf, 128);
    CGFloat s = [UIScreen mainScreen].scale;
    CGContextRef ctx = UIGraphicsGetCurrentContext();
    for (int i = 0; i < n; i++) {
        const ff::Entity& e = gBuf[i];
        if (!e.onscreen || e.dead) continue;
        CGFloat hx = e.sx / s, hy = e.sy / s;
        CGFloat fx = e.fsx / s, fy = e.fsy / s;
        if (fx < -50 || fy < -50 || fx > self.bounds.size.width + 50 || fy > self.bounds.size.height + 50) continue;
        CGFloat h = MAX(6.0, fy - hy); CGFloat w = h * 0.42;
        CGRect box = CGRectMake((hx + fx) / 2 - w / 2, hy, w, h);
        [[UIColor redColor] setStroke];
        CGContextStrokeRect(ctx, box);
    }
}
@end

extern "C" void ff_ui_install(void) {
    dispatch_async(dispatch_get_main_queue(), ^{
        UIWindow* win = UIApplication.sharedApplication.windows.firstObject;
        if (!win) return;
        FFDrawView* dv = [[FFDrawView alloc] initWithFrame:win.bounds];
        [win addSubview:dv];
    });
}

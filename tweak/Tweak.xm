#import <UIKit/UIKit.h>
#import <Foundation/Foundation.h>
#import <CoreFoundation/CoreFoundation.h>
#include "ff_game.h"
#include <unistd.h>

extern "C" void ff_worker_start(void);
extern "C" void ff_ui_install(void);
extern "C" void ff_boot(void);

static void darwinCallback(CFNotificationCenterRef center, void *observer, CFStringRef name, const void *object, CFDictionaryRef userInfo) {
    NSString *notifName = (__bridge NSString *)name;
    if ([notifName isEqualToString:@"com.tienanh.ff.hack.enable"]) {
        ff::settings().esp = true;
        ff::settings().box = true;
        ff::settings().name = true;
        ff::settings().aim = true;
    } else if ([notifName isEqualToString:@"com.tienanh.ff.hack.disable"]) {
        ff::settings().esp = false;
        ff::settings().aim = false;
    }
}

static void ff_start_sequence(void) {
    BOOL ok = NO;
    for (int i = 0; i < 120; i++) {
        ff_boot();
        if (ff::resolved()) { ok = YES; break; }
        usleep(1000 * 1000);
    }
    if (!ok) return;
    ff_worker_start();
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(3 * NSEC_PER_SEC)),
                   dispatch_get_main_queue(), ^{ ff_ui_install(); });
}

%ctor {
    CFNotificationCenterAddObserver(CFNotificationCenterGetDarwinNotifyCenter(), NULL, darwinCallback, CFSTR("com.tienanh.ff.hack.enable"), NULL, CFNotificationSuspensionBehaviorDeliverImmediately);
    CFNotificationCenterAddObserver(CFNotificationCenterGetDarwinNotifyCenter(), NULL, darwinCallback, CFSTR("com.tienanh.ff.hack.disable"), NULL, CFNotificationSuspensionBehaviorDeliverImmediately);

    if (objc_getClass("UIApplication")) {
        [[NSNotificationCenter defaultCenter] addObserverForName:UIApplicationDidBecomeActiveNotification
                                                          object:nil
                                                           queue:[NSOperationQueue mainQueue]
                                                      usingBlock:^(NSNotification* n) {
            static dispatch_once_t once;
            dispatch_once(&once, ^{
                dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(5 * NSEC_PER_SEC)),
                               dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
                    ff_start_sequence();
                });
            });
        }];
    }
}

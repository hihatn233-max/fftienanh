#import <UIKit/UIKit.h>
#import <CoreFoundation/CoreFoundation.h>

@interface AppDelegate : UIResponder <UIApplicationDelegate>
@property (strong, nonatomic) UIWindow *window;
@end

@implementation AppDelegate
- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)launchOptions {
    self.window = [[UIWindow alloc] initWithFrame:[UIScreen mainScreen].bounds];
    UIViewController *vc = [[UIViewController alloc] init];
    vc.view.backgroundColor = [UIColor blackColor];

    UIButton *startBtn = [UIButton buttonWithType:UIButtonTypeSystem];
    startBtn.frame = CGRectMake(50, 200, 300, 60);
    [startBtn setTitle:@"BẮT ĐẦU" forState:UIControlStateNormal];
    [startBtn setTitleColor:[UIColor greenColor] forState:UIControlStateNormal];
    startBtn.titleLabel.font = [UIFont boldSystemFontOfSize:24];
    [startBtn addTarget:self action:@selector(startHack) forControlEvents:UIControlEventTouchUpInside];
    [vc.view addSubview:startBtn];

    UIButton *stopBtn = [UIButton buttonWithType:UIButtonTypeSystem];
    stopBtn.frame = CGRectMake(50, 300, 300, 60);
    [stopBtn setTitle:@"DỪNG" forState:UIControlStateNormal];
    [stopBtn setTitleColor:[UIColor redColor] forState:UIControlStateNormal];
    stopBtn.titleLabel.font = [UIFont boldSystemFontOfSize:24];
    [stopBtn addTarget:self action:@selector(stopHack) forControlEvents:UIControlEventTouchUpInside];
    [vc.view addSubview:stopBtn];

    self.window.rootViewController = vc;
    [self.window makeKeyAndVisible];
    return YES;
}
- (void)startHack {
    CFNotificationCenterPostNotification(CFNotificationCenterGetDarwinNotifyCenter(), CFSTR("com.tienanh.ff.hack.enable"), NULL, NULL, true);
    NSArray *schemes = @[@"freefire://", @"com.dts.freefireth://"];
    for (NSString *scheme in schemes) {
        NSURL *url = [NSURL URLWithString:scheme];
        if ([[UIApplication sharedApplication] canOpenURL:url]) {
            [[UIApplication sharedApplication] openURL:url options:@{} completionHandler:nil];
            break;
        }
    }
}
- (void)stopHack {
    CFNotificationCenterPostNotification(CFNotificationCenterGetDarwinNotifyCenter(), CFSTR("com.tienanh.ff.hack.disable"), NULL, NULL, true);
}
@end

#import "Stage.h"
#include <cstdio>
#include <cstdlib>

@interface WP143AppDelegate : NSObject <NSApplicationDelegate,NSWindowDelegate>
@end

@implementation WP143AppDelegate {
    NSWindow *_window;
    WP143Stage *_stage;
    id _activity;
    NSTimeInterval _checkUntil;
}
- (void)applicationDidFinishLaunching:(NSNotification *)note {
    NSMenu *bar = [NSMenu new];
    NSMenuItem *appItem = [bar addItemWithTitle:@"Winter Postcards" action:nil keyEquivalent:@""];
    appItem.submenu = [[NSMenu alloc] initWithTitle:@"Winter Postcards"];
    [appItem.submenu addItemWithTitle:@"About Winter Postcards" action:@selector(orderFrontStandardAboutPanel:) keyEquivalent:@""];
    [appItem.submenu addItem:NSMenuItem.separatorItem];
    [appItem.submenu addItemWithTitle:@"Quit Winter Postcards" action:@selector(terminate:) keyEquivalent:@"q"];
    NSMenuItem *view = [bar addItemWithTitle:@"View" action:nil keyEquivalent:@""];
    view.submenu = [[NSMenu alloc] initWithTitle:@"View"];
    NSMenuItem *fullscreen = [view.submenu addItemWithTitle:@"Toggle Full Screen" action:@selector(toggleFullScreen:) keyEquivalent:@"f"];
    fullscreen.keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagControl;
    NSApp.mainMenu = bar;
    NSRect frame = NSMakeRect(0,0,1000,469);
    NSScreen *screen = NSScreen.mainScreen;
    for (NSScreen *candidate in NSScreen.screens)
        if (NSPointInRect(NSEvent.mouseLocation,candidate.frame)) { screen = candidate; break; }
    _window = [[NSWindow alloc] initWithContentRect:frame
        styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskMiniaturizable
        backing:NSBackingStoreBuffered defer:NO screen:screen];
    _window.title = @"Winter Postcards";
    _window.releasedWhenClosed = NO;
    _window.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary;
    _window.delegate = self;
    _stage = [[WP143Stage alloc] initWithFrame:frame resources:NSBundle.mainBundle.resourceURL preview:NO standalone:YES];
    _window.contentView = _stage;
    [_window center];
    [_window makeKeyAndOrderFront:nil];
    [_window makeFirstResponder:_stage];
    [NSApp activateIgnoringOtherApps:YES];
    NSArray<NSString *> *args = NSProcessInfo.processInfo.arguments;
    if ([args containsObject:@"--garage"]) [_stage control:'G'];
    [_stage startShow];
    BOOL check = [args containsObject:@"--check-window"];
    if (![args containsObject:@"--window"] && !check) [_window toggleFullScreen:nil];
    _activity = [NSProcessInfo.processInfo beginActivityWithOptions:NSActivityUserInitiated|NSActivityIdleDisplaySleepDisabled reason:@"Playing the Winter Postcards show"];
    if (check) {
        _checkUntil = NSProcessInfo.processInfo.systemUptime + 120;
        [self performSelector:@selector(checkWindow) withObject:nil afterDelay:.25];
    }
}
- (void)checkWindow {
    if (_stage.presentedFrame) {
        std::puts("Standalone app presented its first live Metal frame");
        [_window close];
    } else if (_stage.failureReason || NSProcessInfo.processInfo.systemUptime >= _checkUntil) {
        NSLog(@"Window smoke failed: %@",_stage.failureReason ?: @"Timed out waiting for a drawable");
        std::exit(1);
    } else [self performSelector:@selector(checkWindow) withObject:nil afterDelay:.25];
}
- (void)windowWillClose:(NSNotification *)note {
    [_stage stopShow];
    if (_activity) [NSProcessInfo.processInfo endActivity:_activity];
    _activity = nil;
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender { return YES; }
@end

int main() {
    @autoreleasepool {
        NSApplication *app = NSApplication.sharedApplication;
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        __attribute__((objc_precise_lifetime)) WP143AppDelegate *delegate = [WP143AppDelegate new];
        app.delegate = delegate;
        [app run];
        (void)delegate;
    }
}

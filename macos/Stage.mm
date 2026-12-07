#import "Stage.h"
#import <MetalKit/MetalKit.h>
#include "engine/WPShow.hpp"
#include <cstring>
#include <memory>
#include <stdexcept>

@interface WP143Stage () <MTKViewDelegate>
@end

@implementation WP143Stage {
    NSURL *_resources;
    MTKView *_surface;
    NSTextField *_errorLabel;
    std::shared_ptr<wpmac::Show> _show;
    NSTimeInterval _origin;
    BOOL _preview, _standalone, _active, _garage;
    NSUInteger _generation;
    dispatch_queue_t _loader;
    BOOL _presentedFrame;
    NSUserDefaults *_settings;
}

- (instancetype)initWithFrame:(NSRect)frame resources:(NSURL *)resources
                       preview:(BOOL)preview standalone:(BOOL)standalone {
    if ((self = [super initWithFrame:frame])) {
        _resources = resources;
        _preview = preview;
        _standalone = standalone;
        _loader = dispatch_queue_create("com.github.BigSamYork.WinterPostcards.loader", DISPATCH_QUEUE_SERIAL);
        _settings = [[NSUserDefaults alloc] initWithSuiteName:@"com.github.BigSamYork.WinterPostcards"];
        self.wantsLayer = YES;
        self.layer.backgroundColor = NSColor.blackColor.CGColor;
        id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        if (!device) {
            [self reportError:@"Winter Postcards needs a Metal-capable graphics device."];
            return self;
        }
        _surface = [[MTKView alloc] initWithFrame:self.bounds device:device];
        _surface.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        _surface.colorPixelFormat = MTLPixelFormatBGRA8Unorm_sRGB;
        _surface.framebufferOnly = NO;
        _surface.preferredFramesPerSecond = preview ? 15 : 30;
        _surface.paused = YES;
        _surface.enableSetNeedsDisplay = NO;
        _surface.delegate = self;
        [self addSubview:_surface];
    }
    return self;
}

- (void)reportError:(NSString *)message {
    _active = NO;
    _surface.paused = YES;
    NSLog(@"Winter Postcards: %@", message);
    if (!_errorLabel) {
        _errorLabel = [NSTextField wrappingLabelWithString:message];
        _errorLabel.textColor = NSColor.whiteColor;
        _errorLabel.alignment = NSTextAlignmentCenter;
        _errorLabel.translatesAutoresizingMaskIntoConstraints = NO;
        [self addSubview:_errorLabel];
        [NSLayoutConstraint activateConstraints:@[
            [_errorLabel.centerXAnchor constraintEqualToAnchor:self.centerXAnchor],
            [_errorLabel.centerYAnchor constraintEqualToAnchor:self.centerYAnchor],
            [_errorLabel.widthAnchor constraintLessThanOrEqualToAnchor:self.widthAnchor multiplier:.88]
        ]];
    } else _errorLabel.stringValue = message;
}

- (void)startShow {
    if (_active || _errorLabel || !_surface) return;
    const int width = _preview ? 640 : 1920;
    _presentedFrame = NO;
    _active = YES;
    NSUInteger generation = ++_generation;
    NSURL *resources = _resources;
    id<MTLDevice> device = _surface.device;
    __weak WP143Stage *weakSelf = self;
    dispatch_async(_loader, ^{
        @autoreleasepool {
            std::shared_ptr<wpmac::Show> show;
            NSString *error = nil;
            try { show = std::make_shared<wpmac::Show>(device, resources, width, width*600/1280, arc4random()); }
            catch (const std::exception& e) { error = [NSString stringWithUTF8String:e.what()]; }
            dispatch_async(dispatch_get_main_queue(), ^{
                WP143Stage *stage = weakSelf;
                if (!stage || stage->_generation != generation) return;
                if (error) { [stage reportError:error]; return; }
                stage->_show = show;
                show->garage = stage->_garage;
                NSNumber *hold = [stage->_settings objectForKey:@"holdSeconds"];
                NSInteger s = hold.integerValue;
                if (hold && s >= 0 && s <= 90 && s % 10 == 0) show->key(char('0'+s/10));
                stage->_origin = NSProcessInfo.processInfo.systemUptime;
                stage->_surface.paused = !stage->_standalone;
            });
        }
    });
}

- (void)stopShow {
    _active = NO;
    ++_generation;
    _surface.paused = YES;
    _show.reset();
}

- (void)animateFrame {
    if (_active) [_surface draw];
}

- (void)mtkView:(MTKView *)view drawableSizeWillChange:(CGSize)size {}
- (BOOL)presentedFrame { return _presentedFrame; }
- (NSString *)failureReason { return _errorLabel.stringValue; }

- (void)drawInMTKView:(MTKView *)view {
    if (!_active || !_show) return;
    @autoreleasepool {
        id<CAMetalDrawable> drawable = view.currentDrawable;
        if (!drawable) return; // Hidden/minimized or the screensaver host is stopping.
        try {
            _show->frame(NSProcessInfo.processInfo.systemUptime-_origin, drawable.texture);
            if (_standalone) {
                NSString *title = [NSString stringWithUTF8String:_show->status().c_str()];
                if (![self.window.title isEqualToString:title]) self.window.title = title;
            }
            id<MTLCommandBuffer> present = [_show->queue() commandBuffer];
            if (!present) throw std::runtime_error("Unable to submit the display buffer");
            [present presentDrawable:drawable];
            if (!_presentedFrame) {
                __weak WP143Stage *weakSelf = self;
                NSUInteger generation = _generation;
                [present addCompletedHandler:^(id<MTLCommandBuffer> finished) {
                    dispatch_async(dispatch_get_main_queue(), ^{
                        WP143Stage *stage = weakSelf;
                        if (!stage || stage->_generation != generation) return;
                        if (finished.status == MTLCommandBufferStatusCompleted) stage->_presentedFrame = YES;
                        else [stage reportError:finished.error.localizedDescription ?: @"Metal presentation failed"];
                    });
                }];
            }
            [present commit];
        } catch (const std::exception& e) {
            [self reportError:[NSString stringWithUTF8String:e.what()]];
        }
    }
}

- (void)control:(char)key {
    if (key == 'G') {
        _garage = !_garage;
        if (_show) _show->garage = _garage;
    } else if (_show) {
        _show->key(key);
        if (key == 'A') [_settings removeObjectForKey:@"holdSeconds"];
        if (key >= '0' && key <= '9') [_settings setInteger:10*(key-'0') forKey:@"holdSeconds"];
    }
}

- (BOOL)acceptsFirstResponder { return _standalone; }
- (void)keyDown:(NSEvent *)event {
    NSString *s = event.charactersIgnoringModifiers.uppercaseString;
    if (!_standalone || !s.length) { [super keyDown:event]; return; }
    unichar c = [s characterAtIndex:0];
    if (c == NSRightArrowFunctionKey) c = ' ';
    if (c == NSPageDownFunctionKey) c = 'N';
    if (c == 27) { [self.window performClose:nil]; return; }
    if (c < 128 && strchr(" PNYBGA0123456789", int(c))) {
        if (!event.isARepeat) [self control:char(c)];
    } else [super keyDown:event];
}
@end

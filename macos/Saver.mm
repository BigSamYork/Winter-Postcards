#import <ScreenSaver/ScreenSaver.h>
#import "Stage.h"

@interface WP143Saver : ScreenSaverView
@end
@implementation WP143Saver {
    WP143Stage *_stage;
}
- (instancetype)initWithFrame:(NSRect)frame isPreview:(BOOL)preview {
    if ((self = [super initWithFrame:frame isPreview:preview])) {
        self.animationTimeInterval = 1.0 / (preview ? 15 : 30);
        _stage = [[WP143Stage alloc] initWithFrame:self.bounds resources:[NSBundle bundleForClass:WP143Saver.class].resourceURL
            preview:preview standalone:NO];
        _stage.autoresizingMask = NSViewWidthSizable|NSViewHeightSizable;
        [self addSubview:_stage];
    }
    return self;
}
- (void)startAnimation { [super startAnimation]; [_stage startShow]; }
- (void)animateOneFrame { [_stage animateFrame]; }
- (void)stopAnimation { [_stage stopShow]; [super stopAnimation]; }
- (BOOL)hasConfigureSheet { return NO; }
@end

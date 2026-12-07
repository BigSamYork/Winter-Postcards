#import <AppKit/AppKit.h>

@interface WP143Stage : NSView
@property(nonatomic,readonly) BOOL presentedFrame;
@property(nonatomic,readonly) NSString *failureReason;
- (instancetype)initWithFrame:(NSRect)frame resources:(NSURL *)resources
                       preview:(BOOL)preview standalone:(BOOL)standalone;
- (void)startShow;
- (void)stopShow;
- (void)animateFrame;
- (void)control:(char)key;
@end

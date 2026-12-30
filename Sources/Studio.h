#import <Cocoa/Cocoa.h>
#include "Settings.h"
NSColor *adaptive(unsigned light, unsigned dark);
NSColor *tone(unsigned hex);
NSImage *duoImage(int index,int role);
NSImage *symbolImage(NSString *name,CGFloat size);
NSImage *sized(NSImage *source,CGFloat side);
NSCursor *stockCursor(int role);
NSString *seriesTitle(int p);
NSString *roleTitle(int role);
NSString *artTitle(int pose);
NSString *roleIcon(int role);
NSPoint clickPoint(Assignment a,int role);
NSData *importPNG(NSURL *url);
NSTextField *caption(NSView *host, NSString *title, NSRect frame, CGFloat size, NSFontWeight weight, NSColor *color);
@interface StudioCanvas : NSView
@property BOOL pond;
@property BOOL tuxedo;
@end
@interface ArtButton : NSButton
@property BOOL sidebar;
@property BOOL series;
@property BOOL pond;
@property BOOL tuxedo;
@property BOOL chosen;
@property (strong) NSImage *art;
@end
@interface Cafe : NSView
@property BOOL pond;
@property BOOL tuxedo;
@property (strong) NSImage *art;
@property (copy) NSString *poseName;
@property (strong) NSCursor *demo;
@property int points;
@property BOOL nativeMode;
@property BOOL starTip;
- (void)updateCursor;
@end
@interface AnchorView : NSView
@property (strong) NSImage *art;
@property NSPoint anchor;
@end

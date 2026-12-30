#import <AppKit/AppKit.h>

// Only used once at the start of a change, never from a timer or event tap.
// This returns the pointer artwork, not an image of the screen underneath.
CGImageRef copyVisibleArtwork(CGSize *size, CGPoint *hot) {
    @autoreleasepool {
        NSCursor *current=NSCursor.currentSystemCursor;
        if (!current) return NULL;
        *size=current.image.size;
        *hot=current.hotSpot;
        if (size->width<1 || size->height<1 || size->width>512 || size->height>512) return NULL;
        NSRect rect={CGPointZero,*size};
        CGImageRef bitmap=[current.image CGImageForProposedRect:&rect context:nil hints:nil];
        if (!bitmap) return NULL;
        return CGImageRetain(bitmap);
    }
}

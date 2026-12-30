#import "Studio.h"
#import <ImageIO/ImageIO.h>
#include "Pointer.h"
#include <dlfcn.h>

NSColor *tone(unsigned h) {
    return [NSColor colorWithSRGBRed:((h>>16)&255)/255. green:((h>>8)&255)/255. blue:(h&255)/255. alpha:1];
}
static BOOL inDark(NSAppearance *a) {
    return [[a bestMatchFromAppearancesWithNames:@[NSAppearanceNameAqua,NSAppearanceNameDarkAqua]] isEqual:NSAppearanceNameDarkAqua];
}
NSColor *adaptive(unsigned light, unsigned dark){
    return [NSColor colorWithName:nil dynamicProvider:^NSColor *(NSAppearance *a) {
        return tone(inDark(a)?dark:light);
    }];
}
static void fill(NSRect r,CGFloat radius,NSColor *c){
    [c setFill];
    [[NSBezierPath bezierPathWithRoundedRect:r xRadius:radius yRadius:radius] fill];
}
static void strokeRound(NSRect r,CGFloat radius,NSColor *c,CGFloat width){
    NSBezierPath *p=[NSBezierPath bezierPathWithRoundedRect:r xRadius:radius yRadius:radius];
    [c setStroke];p.lineWidth=width;[p stroke];
}
static void oval(CGFloat x, CGFloat y, CGFloat w,CGFloat h,NSColor *c) {
    [c setFill];[[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x,y,w,h)] fill];
}
static void paint(NSImage *im,NSRect dest) {
    [im drawInRect:dest fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:@{NSImageHintInterpolation:@(NSImageInterpolationHigh)}];
}
static NSRect aspect(NSImage *im,CGFloat x,CGFloat y,CGFloat side) {
    NSSize size=im.size;
    CGFloat k=side/MAX(1,MAX(size.width,size.height));
    CGFloat w=round(size.width*k),h=round(size.height*k);
    return NSMakeRect(round(x-w/2),round(y-h/2),w,h);
}
static void textAt(NSString *s,CGFloat x,CGFloat y,CGFloat fontSize,NSFontWeight weight,NSColor *c,BOOL centered) {
    NSDictionary *attrs=@{NSFontAttributeName:[NSFont systemFontOfSize:fontSize weight:weight],NSForegroundColorAttributeName:c};
    NSSize sz=[s sizeWithAttributes:attrs];
    [s drawAtPoint:NSMakePoint(round(x-(centered?sz.width/2:0)),round(y-sz.height/2)) withAttributes:attrs];
}
NSTextField *caption(NSView *host, NSString *title, NSRect frame, CGFloat size, NSFontWeight weight, NSColor *color) {
    NSTextField *label=[NSTextField labelWithString:title];
    label.frame=frame;label.font=[NSFont systemFontOfSize:size weight:weight];label.textColor=color;
    [host addSubview:label];return label;
}
NSString *seriesTitle(int p){
    return @[@"小奶蛙",@"美叽",@"大鼠",@"双鼠搭档",@"黏糕动画",@"黏糕写实"][p];
}
NSString *roleTitle(int r){
    return @[@"普通指针",@"文本选择",@"忙碌等待",@"斜向缩放 ↘",@"左右缩放",@"链接指针",@"上下缩放",@"斜向缩放 ↗"][r];
}
NSString *artTitle(int p) {
    if(p>=PartnerText && p<ArtworkCount)
        return @[@"一起读字",@"同坐泳圈",@"滑滑梯",@"一起躺平",@"分享糖果",@"举高高",@"送你一朵"][p-PartnerText];
    if(p>=CatToon && p<PartnerText)
        return @[@"抱住箭头",@"探头读字",@"蜷起来睡",@"斜趴 ↘",@"双爪扒住",@"肉垫击掌",@"爬竖杆",@"斜趴 ↗",@"乖乖坐",@"翻肚睡"][(p-CatToon)%CatPoseCount];
    if(p>=Frog&&p<CatToon)
        return @[@"抱箭头",@"托腮思考",@"捧腹大笑",@"斜举箭头 ↘",@"拉伸箭头",@"伸手一指",@"爬杆",@"斜举箭头 ↗"][p-Frog];
    if(p==Pair)return @"叠叠乐";
    if(p==SystemShape)return @"系统原样";
    if(p==Imported)return @"自选图片";
    return @[@"伸爪爪", @"刷手机", @"闹脾气", @"困扁了", @"趴一会", @"棒棒糖", @"举高高", @"星星眼",
             @"生闷气", @"斜眼看", @"满头问号", @"戴眼镜", @"躺平了", @"敬个礼", @"哭唧唧", @"送你花"][p];
}
NSString *roleIcon(int i) {
    return @[@"cursorarrow",@"text.cursor",@"hourglass",@"arrow.up.left.and.arrow.down.right",
             @"arrow.left.and.right",@"hand.point.up.left",@"arrow.up.and.down",@"arrow.up.right.and.arrow.down.left"][i];
}
NSImage *sized(NSImage *source,CGFloat side) {
    NSImage *img=[source copy];
    img.size=NSMakeSize(side,side);return img;
}
NSImage *symbolImage(NSString *name,CGFloat size) {
    NSImage *symbol=[NSImage imageWithSystemSymbolName:name accessibilityDescription:nil];
    if(!symbol)symbol=[NSImage imageWithSystemSymbolName:@"textformat" accessibilityDescription:nil];
    return [symbol imageWithSymbolConfiguration:[NSImageSymbolConfiguration configurationWithPointSize:size weight:NSFontWeightMedium]];
}
NSImage *frogImage(int index) {
    static NSImage *cache[PoseCount];
    if(!cache[index]){
        if(index==Mirror){
            NSImage *orig=frogImage(Diagonal);
            cache[index]=[NSImage imageWithSize:orig.size flipped:NO drawingHandler:^BOOL(NSRect r){
                NSAffineTransform *f=[NSAffineTransform transform];[f translateXBy:r.size.width yBy:0];[f scaleXBy:-1 yBy:1];[f concat];
                [orig drawInRect:r];return YES;
            }];
        }else{
            NSURL *url=[NSBundle.mainBundle URLForResource:@(names[Frog+index]) withExtension:@"png"];
            cache[index]=[[NSImage alloc] initWithContentsOfURL:url];
        }
    }
    return cache[index];
}
NSImage *duoImage(int index,int role){
    static NSImage *cache[PoseCount][ArtworkCount];
    if(index<0||index>=ArtworkCount||role<0||role>=PoseCount)return nil;
    if(index>=Frog && index<CatToon)return frogImage(index-Frog);
    if(index>=CatToon){
        if(!cache[0][index]){
            NSURL *url=[NSBundle.mainBundle URLForResource:@(names[index]) withExtension:@"png"];
            if(!url)return nil;
            cache[0][index]=[[NSImage alloc] initWithContentsOfURL:url];
        }
        return cache[0][index];
    }
    if(!cache[role][index]){
        NSURL *url=[NSBundle.mainBundle URLForResource:@(names[index]) withExtension:@"png"];
        if(!url)return nil;
        CGImageSourceRef file=CGImageSourceCreateWithURL((__bridge CFURLRef)url,NULL);
        if(!file)return nil;
        CGImageRef im=CGImageSourceCreateImageAtIndex(file,0,NULL);
        CFRelease(file);
        if(!im)return nil;
        CGImageRef art=pointerArtwork(im,index,role,200);
        CGImageRelease(im);
        if(!art)return nil;
        cache[role][index]=[[NSImage alloc]initWithCGImage:art size:NSMakeSize(100,100)];
        CGImageRelease(art);
    }
    return cache[role][index];
}
NSPoint clickPoint(Assignment a,int role) {
    CGPoint p;
    if(a.pose==Imported)p=CGPointMake(a.x/200.,a.y/200.);
    else if(a.pose<ArtworkCount)p=artworkTip(a.pose,role);
    else return NSZeroPoint;
    return NSMakePoint(MIN(a.points-1,round(a.points*p.x)),MIN(a.points-1,round(a.points*p.y)));
}
// Called before starting the helper. Keep original previews in memory only.
NSCursor *stockCursor(int role){
    static const char *ids[]={"com.apple.coregraphics.Arrow","com.apple.coregraphics.IBeam","com.apple.cursor.4",
                              "com.apple.cursor.34","com.apple.cursor.19","com.apple.cursor.13","com.apple.cursor.23","com.apple.cursor.30"};
    int (*mainID)(void)=dlsym(RTLD_DEFAULT,"CGSMainConnectionID");
    CGError (*copy)(int,const char *,CGSize *,CGPoint *,size_t *,double *,CFArrayRef *)=dlsym(RTLD_DEFAULT,"CGSCopyRegisteredCursorImages");
    const char *(*systemName)(int)=dlsym(RTLD_DEFAULT,"CGSCursorNameForSystemCursor");
    const char *key=ids[role];
    if(systemName && (role==Arrow||role==Text)){
        const char *name=systemName(role==Arrow?100:101);
        if(name && !strcmp(name,role==Arrow?"com.apple.coregraphics.ArrowS":"com.apple.coregraphics.IBeamS"))key=name;
    }
    if(copy && mainID){
        CGSize s={0}; CGPoint hot={0}; size_t count=0; double delay=0;
        CFArrayRef frames=NULL;
        if(copy(mainID(),key,&s,&hot,&count,&delay,&frames)==0 && frames){
            NSImage *im=[[NSImage alloc] initWithSize:s];
            for(id obj in (__bridge NSArray*)frames){
                CGImageRef sheet=(__bridge CGImageRef)obj;
                if(!count || CGImageGetWidth(sheet)>s.width*2.1) continue;
                CGImageRef first=CGImageCreateWithImageInRect(sheet,CGRectMake(0,0,CGImageGetWidth(sheet),CGImageGetHeight(sheet)/count));
                if(!first) continue;
                NSBitmapImageRep *rep=[[NSBitmapImageRep alloc] initWithCGImage:first];
                rep.size=s;[im addRepresentation:rep];CGImageRelease(first);
            }
            CFRelease(frames);
            if(im.representations.count) return [[NSCursor alloc] initWithImage:im hotSpot:hot];
        }
    }
    return role==Text ? NSCursor.IBeamCursor : role==Finger ? NSCursor.pointingHandCursor : NSCursor.arrowCursor;
}
// Normalize a user-selected image to a transparent square and strip metadata.
// No reference to the original file is kept. Reject fully transparent artwork.
NSData *importPNG(NSURL *url){
    CGImageSourceRef src=CGImageSourceCreateWithURL((__bridge CFURLRef)url,NULL);
    if(!src)return nil;
    NSDictionary *opts=@{(__bridge NSString*)kCGImageSourceCreateThumbnailFromImageAlways:@YES,
                         (__bridge NSString*)kCGImageSourceCreateThumbnailWithTransform:@YES,
                         (__bridge NSString*)kCGImageSourceThumbnailMaxPixelSize:@200};
    CGImageRef img=CGImageSourceCreateThumbnailAtIndex(src,0,(__bridge CFDictionaryRef)opts);
    CFRelease(src); if(!img)return nil;
    CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef ctx=CGBitmapContextCreate(NULL,200,200,8,800,cs,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(cs);
    if(!ctx){CGImageRelease(img);return nil;}
    CGFloat w=CGImageGetWidth(img),h=CGImageGetHeight(img),k=200./MAX(w,h);
    CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
    CGContextDrawImage(ctx,CGRectMake((200-w*k)/2,(200-h*k)/2,w*k,h*k),img);
    CGImageRelease(img);
    const uint8_t *data=CGBitmapContextGetData(ctx);
    int solid=0;
    for(int i=3;i<160000;i+=4)if(data[i]>48)solid++;
    if(solid<32){CGContextRelease(ctx);return nil;}
    CGImageRef normalized=CGBitmapContextCreateImage(ctx);CGContextRelease(ctx);
    NSMutableData *png=[NSMutableData data];
    CGImageDestinationRef dest=CGImageDestinationCreateWithData((__bridge CFMutableDataRef)png,CFSTR("public.png"),1,NULL);
    CGImageDestinationAddImage(dest,normalized,NULL);
    bool okay=CGImageDestinationFinalize(dest);
    CGImageRelease(normalized);CFRelease(dest);
    return okay?png:nil;
}

@implementation StudioCanvas
- (BOOL)isFlipped{return YES;}
- (void)drawRect:(NSRect)rect {
    [NSColor.windowBackgroundColor setFill];NSRectFill(rect);
    [NSColor.separatorColor setFill];
    NSRectFillUsingOperation(NSMakeRect(205.5,0,.5,NSHeight(self.bounds)),NSCompositingOperationSourceOver);
    NSRectFillUsingOperation(NSMakeRect(230,312,554,.5),NSCompositingOperationSourceOver);
    NSRectFillUsingOperation(NSMakeRect(230,540,554,.5),NSCompositingOperationSourceOver);
}
@end

@implementation ArtButton
- (BOOL)isFlipped{return YES;}
- (BOOL)acceptsFirstResponder{return YES;}
- (void)drawFocusRingMask {
    [[NSBezierPath bezierPathWithRoundedRect:NSInsetRect(self.bounds,1,1) xRadius:11 yRadius:11] fill];
}
- (NSRect)focusRingMaskBounds{return self.bounds;}
- (void)drawRect:(NSRect)rect {
    CGFloat w=NSWidth(self.bounds),h=NSHeight(self.bounds);
    BOOL contrast=NSWorkspace.sharedWorkspace.accessibilityDisplayShouldIncreaseContrast;
    NSColor *accent=NSColor.controlAccentColor;
    NSColor *ink=NSColor.labelColor;
    if(_sidebar){
        if(_chosen || self.highlighted) {
            NSColor *bg=_chosen ? NSColor.selectedContentBackgroundColor : [NSColor.labelColor colorWithAlphaComponent:.08];
            fill(self.bounds,10,bg);
        }
        if(_chosen)ink=NSColor.alternateSelectedControlTextColor;
        NSImage *sym=symbolImage(roleIcon((int)self.tag),14);
        sym=[sym imageWithSymbolConfiguration:[NSImageSymbolConfiguration configurationWithHierarchicalColor:_chosen?ink:accent]];
        paint(sym,aspect(sym,21,h/2,17));
        textAt(self.title,40,h/2,13,_chosen?NSFontWeightMedium:NSFontWeightRegular,ink,NO);
        paint(_art,aspect(_art,w-24,h/2,28));
        return;
    }
    NSRect r=NSInsetRect(self.bounds,1.3,1.3);
    CGFloat corner=_series?11:13;
    NSColor *paper=NSColor.controlBackgroundColor;
    fill(r,corner,paper);
    if(_chosen||self.highlighted)
        fill(r,corner,[accent colorWithAlphaComponent:self.highlighted?.20:.095]);
    strokeRound(r,corner,_chosen?accent:contrast?NSColor.secondaryLabelColor:NSColor.separatorColor,
                _chosen?2:contrast?1:.55);
    paint(_art,aspect(_art,w/2,_series?22:30,_series?32:47));
    textAt(self.title,w/2,h-15,_series?12:12.5,_chosen?NSFontWeightSemibold:NSFontWeightRegular,ink,YES);
    if(_chosen){
        CGFloat d=_series?12:15, x=w-d-6,y=6;
        oval(x,y,d,d,accent);
        NSBezierPath *check=[NSBezierPath bezierPath];
        [check moveToPoint:NSMakePoint(x+d*.236,y+d*.52)];
        [check lineToPoint:NSMakePoint(x+d*.422,y+d*.70)];
        [check lineToPoint:NSMakePoint(x+d*.75,y+d*.30)];
        check.lineWidth=1.55;check.lineCapStyle=NSLineCapStyleRound;check.lineJoinStyle=NSLineJoinStyleRound;
        [NSColor.alternateSelectedControlTextColor setStroke];[check stroke];
    }
}
@end

@implementation CursorPreview
- (BOOL)isFlipped{return YES;}
- (void)resetCursorRects{
    if(_demo)[self addCursorRect:self.bounds cursor:_demo];
}
- (void)updateCursor {
    [self.window invalidateCursorRectsForView:self];
    [self setNeedsDisplay:YES];
}
- (void)drawRect:(NSRect)dirty{
    BOOL dark=inDark(self.effectiveAppearance);
    BOOL contrast=NSWorkspace.sharedWorkspace.accessibilityDisplayShouldIncreaseContrast;
    CGFloat w=NSWidth(self.bounds),h=NSHeight(self.bounds);
    NSRect frame=NSInsetRect(self.bounds,.5,.5);
    NSColor *ink=NSColor.labelColor,*secondary=contrast?ink:NSColor.secondaryLabelColor;
    NSColor *accent=NSColor.controlAccentColor;
    NSColor *paper=NSColor.controlBackgroundColor;
    [NSGraphicsContext saveGraphicsState];
    [[NSBezierPath bezierPathWithRoundedRect:frame xRadius:16 yRadius:16] addClip];
    [paper setFill];NSRectFill(self.bounds);
    // A subtle dot grid makes a transparent cursor legible in both appearances.
    NSGradient *wash=[[NSGradient alloc] initWithStartingColor:[accent colorWithAlphaComponent:dark?.22:.125]
                                                 endingColor:[accent colorWithAlphaComponent:0]];
    [wash drawFromPoint:NSMakePoint(0,0) toPoint:NSMakePoint(283,0) options:0];
    for(int i=0;i<16;i++){
        NSColor *dot=[ink colorWithAlphaComponent:(1-i/16.)*(dark?.21:.145)];
        for(int j=0;j<10;j++)oval(8+i*12,5+j*12,1.35,1.35,dot);
    }
    [NSGraphicsContext saveGraphicsState];
    NSShadow *shadow=[NSShadow new];shadow.shadowColor=[NSColor.blackColor colorWithAlphaComponent:dark?.3:.12];
    shadow.shadowOffset=NSMakeSize(0,-2);shadow.shadowBlurRadius=4;[shadow set];
    paint(_art,aspect(_art,79,h/2,96));
    [NSGraphicsContext restoreGraphicsState];
    textAt(_poseName,154,h/2-12,17,NSFontWeightSemibold,ink,NO);
    textAt(_starTip?@"点击位置在金色星星的中心":@"将指针移到这里试用",154,h/2+14,12.5,NSFontWeightRegular,secondary,NO);
    [NSColor.separatorColor setFill];
    NSRectFillUsingOperation(NSMakeRect(w-145,17,.5,h-34),NSCompositingOperationSourceOver);
    CGFloat cx=w-72,cy=h/2-9;
    if(_nativeMode)paint(_art,NSMakeRect(round(cx-_art.size.width/2),round(cy-_art.size.height/2),_art.size.width,_art.size.height));
    else paint(_art,aspect(_art,cx,cy,_points));
    textAt(_nativeMode?@"系统大小":[NSString stringWithFormat:@"实际大小 · %d pt",_points],cx,h-13,11.5,NSFontWeightMedium,secondary,YES);
    [NSGraphicsContext restoreGraphicsState];
    strokeRound(frame,16,contrast?secondary:NSColor.separatorColor,.65);
}
@end

@implementation AnchorView
- (BOOL)isFlipped{return YES;}
- (void)resetCursorRects{[self addCursorRect:self.bounds cursor:NSCursor.crosshairCursor];}
- (void)mouseDown:(NSEvent *)event {
    NSPoint p=[self convertPoint:event.locationInWindow fromView:nil];
    self.anchor=NSMakePoint(MAX(0,MIN(199,round(p.x))),MAX(0,MIN(199,round(p.y))));
    [self setNeedsDisplay:YES];
}
- (void)mouseDragged:(NSEvent *)e { [self mouseDown:e]; }
- (void)drawRect:(NSRect)dirty{
    for(int i=0;i<20;i++) for(int j=0;j<20;j++){
        [(i+j)%2?tone(0xE9EAEF):tone(0xFFFFFF) setFill];NSRectFillUsingOperation(NSMakeRect(i*10,j*10,10,10),NSCompositingOperationSourceOver);
    }
    paint(_art,self.bounds);
    NSBezierPath *p=[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(_anchor.x-6,_anchor.y-6,12,12)];
    [p moveToPoint:NSMakePoint(_anchor.x-11,_anchor.y)];[p lineToPoint:NSMakePoint(_anchor.x+11,_anchor.y)];
    [p moveToPoint:NSMakePoint(_anchor.x,_anchor.y-11)];[p lineToPoint:NSMakePoint(_anchor.x,_anchor.y+11)];
    [NSColor.whiteColor setStroke];p.lineWidth=3.5;[p stroke];[tone(0xE23049) setStroke];p.lineWidth=1.6;[p stroke];
}
@end

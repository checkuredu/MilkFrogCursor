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
    return @[@"小奶蛙",@"美叽",@"大鼠",@"双鼠搭档",@"奶牛猫动画",@"奶牛猫写实"][p];
}
NSString *roleTitle(int r){
    return @[@"普通指针",@"文本选择",@"忙碌等待",@"斜向缩放 ↘",@"左右缩放",@"链接指针",@"上下缩放",@"斜向缩放 ↗"][r];
}
NSString *artTitle(int p) {
    if(p>=CatToon && p<ArtworkCount)
        return @[@"抱住箭头",@"探头读字",@"蜷起来睡",@"斜趴 ↘",@"双爪扒住",@"肉垫击掌",@"爬竖杆",@"斜趴 ↗",@"乖乖坐",@"翻肚睡"][(p-CatToon)%CatPoseCount];
    if(p>=Frog&&p<CatToon)
        return @[@"抱箭头",@"托腮思考",@"捧腹大笑",@"斜举箭头 ↘",@"拉伸箭头",@"伸手一指",@"爬杆",@"斜举箭头 ↗"][p-Frog];
    if(p==Pair)return @"双鼠同框";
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
    [adaptive(0xFFFFFF,0x202125) setFill];NSRectFill(self.bounds);
    [(_tuxedo?adaptive(0xFAF7EF,0x302C28):_pond?adaptive(0xF2F7FC,0x222A35):adaptive(0xFDF6F5,0x30282B)) setFill];NSRectFill(NSMakeRect(0,0,209.5,self.bounds.size.height));
    [(_tuxedo?adaptive(0xE9E3D4,0x54483C):_pond?adaptive(0xDAE5F5,0x3D4655):adaptive(0xE8DDDA,0x414247)) setFill];NSRectFill(NSMakeRect(209.5,0,.5,self.bounds.size.height));
    NSRectFill(NSMakeRect(0,self.bounds.size.height-61,self.bounds.size.width,.5));
}
@end

@implementation ArtButton
- (BOOL)isFlipped{return YES;}
- (void)drawRect:(NSRect)rect {
    CGFloat w=self.bounds.size.width,h=self.bounds.size.height;
    BOOL down=self.highlighted;
    NSColor *accent=_tuxedo?adaptive(0x8F441E,0xFFD19F):_pond?adaptive(0x085FCB,0x8DC6FF):adaptive(0xBD355A,0xFFB3BD);
    NSColor *ink=_chosen?accent:adaptive(0x272D38,0xEDEEF2);
    if(_series){
        NSRect r=NSInsetRect(self.bounds,1.2,1.2);
        NSColor *base=_tuxedo?adaptive(0xFFF0D9,0x553821):_pond?adaptive(0xE9F3FF,0x233B57):adaptive(0xFFEDF0,0x502C3A);
        NSColor *border=_tuxedo?adaptive(0xCC6B28,0xF9B264):_pond?adaptive(0x3582ED,0x6BB3FF):adaptive(0xDE5173,0xFF93B1);
        fill(r,13,down?[border colorWithAlphaComponent:.24]:_chosen?base:adaptive(0xF8F8FA,0x2D3036));
        strokeRound(r,13,_chosen?border:adaptive(0xE7E8EC,0x42454B),_chosen?1.8:.7);
        CGFloat size=self.title.length>4?12:13;
        paint(_art,aspect(_art,w/2,21,30));
        textAt(self.title,w/2,h-14,size,_chosen?NSFontWeightSemibold:NSFontWeightMedium,ink,YES);
    }else if(_sidebar){
        if(_chosen||down)
            fill(self.bounds,10,_tuxedo?(down?adaptive(0xFFD8A6,0x6D4626):adaptive(0xFFE7C2,0x5A3C25)):_pond?(down?adaptive(0xD1E1FA,0x2B4D72):adaptive(0xDEEBFF,0x243F5E)):(down?adaptive(0xFFDAE0,0x643040):adaptive(0xFBE2E6,0x5D3344)));
        NSImage *sym=symbolImage(roleIcon((int)self.tag),14);
        sym=[sym imageWithSymbolConfiguration:[NSImageSymbolConfiguration configurationWithHierarchicalColor:_chosen?accent:adaptive(0x697282,0xBFC4CF)]];
        paint(sym,aspect(sym,22,h/2,17));
        textAt(self.title,41,h/2,13.5,_chosen?NSFontWeightSemibold:NSFontWeightRegular,ink,NO);
        paint(_art,aspect(_art,w-26,h/2,28));
    }else {
        NSRect r=NSInsetRect(self.bounds,1,1);
        if(_tuxedo){
            fill(r,12,down?adaptive(0xFFE0AE,0x583827):_chosen?adaptive(0xFFF2DC,0x513823):adaptive(0xFCFAF6,0x33302D));
            strokeRound(r,12,_chosen?adaptive(0xCD6925,0xF8B475):adaptive(0xEAE3D9,0x4D4640),_chosen?1.7:.7);
        }else if(_pond) {
            fill(r,12,down?adaptive(0xE6EFFD,0x304362):_chosen?adaptive(0xEFF6FF,0x253A53):adaptive(0xF8F9FB,0x2D3036));
            strokeRound(r,12,_chosen?adaptive(0x2578F4,0x64A6FF):adaptive(0xE8EAF0,0x404249),_chosen?1.7:.7);
        } else {
        fill(r,12,down?adaptive(0xFFDFE4,0x522C39):_chosen?adaptive(0xFFF0F3,0x4F2C39):adaptive(0xFCF9F8,0x2D3036));
        strokeRound(r,12,_chosen?adaptive(0xDF5273,0xFF95AF):adaptive(0xEFE4E1,0x404249),_chosen?1.7:.7);
        }
        paint(_art,aspect(_art,w/2,30,47));
        textAt(self.title,w/2,66,12.5,_chosen?NSFontWeightSemibold:NSFontWeightRegular,ink,YES);
        if(_chosen){
            oval(w-23,7,16,16,tone(_tuxedo?0xBD5C1D:_pond?0x2174EB:0xD84366));
            NSBezierPath *check=[NSBezierPath bezierPath];
            [check moveToPoint:NSMakePoint(w-18.3,15)];[check lineToPoint:NSMakePoint(w-16,17.3)];[check lineToPoint:NSMakePoint(w-11.8,12.7)];
            check.lineWidth=1.7;check.lineCapStyle=NSLineCapStyleRound;check.lineJoinStyle=NSLineJoinStyleRound;
            [NSColor.whiteColor setStroke];[check stroke];
        }
    }
}
@end

// A small confectionery counter drawn with native paths.
static void spark(CGFloat x,CGFloat y,CGFloat w,NSColor *c){
    NSBezierPath *p=[NSBezierPath bezierPath];
    [p moveToPoint:NSMakePoint(x,y-w)];
    [p curveToPoint:NSMakePoint(x+.72*w,y) controlPoint1:NSMakePoint(x+w*.1,y-.25*w) controlPoint2:NSMakePoint(x+.2*w,y-.1*w)];
    [p curveToPoint:NSMakePoint(x,y+w) controlPoint1:NSMakePoint(x+.2*w,y+.1*w) controlPoint2:NSMakePoint(x+w*.1,y+.25*w)];
    [p curveToPoint:NSMakePoint(x-.72*w,y) controlPoint1:NSMakePoint(x-.1*w,y+.25*w) controlPoint2:NSMakePoint(x-.2*w,y+.1*w)];
    [p curveToPoint:NSMakePoint(x,y-w) controlPoint1:NSMakePoint(x-.2*w,y-.1*w) controlPoint2:NSMakePoint(x-.1*w,y-.25*w)];
    [p closePath];[c setFill];[p fill];
}
static void heart(CGFloat x,CGFloat y,CGFloat k,NSColor *c) {
    NSBezierPath *f=[NSBezierPath bezierPath];
    [f moveToPoint:NSMakePoint(x,y+6*k)];
    [f curveToPoint:NSMakePoint(x,y-3*k) controlPoint1:NSMakePoint(x-14*k,y-3*k) controlPoint2:NSMakePoint(x-4*k,y-10*k)];
    [f curveToPoint:NSMakePoint(x,y+6*k) controlPoint1:NSMakePoint(x+4*k,y-10*k) controlPoint2:NSMakePoint(x+14*k,y-3*k)];
    [c setFill];[f fill];
}
// A hand-drawn miniature pond. All dimensions are in native points.
static void cloud(CGFloat x,CGFloat y,CGFloat k) {
    NSColor *c=[NSColor.whiteColor colorWithAlphaComponent:.8];
    NSBezierPath *p=[NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x,y,k*52,k*12) xRadius:6*k yRadius:6*k];
    [p appendBezierPathWithOvalInRect:NSMakeRect(x+8*k,y-6*k,18*k,17*k)];
    [p appendBezierPathWithOvalInRect:NSMakeRect(x+19*k,y-13*k,26*k,24*k)];
    [c setFill];[p fill];
}
static void lily(CGFloat x,CGFloat y,CGFloat k,BOOL bloom){
    oval(x,y+3*k,42*k,k*10,[tone(0x237F8D) colorWithAlphaComponent:.20]);
    oval(x,y,42*k,k*10,tone(0x5DBDA3));oval(x+2*k,y-1.5*k,39*k,k*9,tone(0x8BDBA8));
    NSBezierPath *leaf=[NSBezierPath bezierPath];[leaf moveToPoint:NSMakePoint(x+20*k,y+4*k)];[leaf lineToPoint:NSMakePoint(x+30*k,y+8*k)];[leaf lineToPoint:NSMakePoint(x+21*k,y+8*k)];[leaf closePath];[tone(0x55B99F) setFill];[leaf fill];
    if (bloom) {
        oval(x+11*k,y-3*k,16*k,8*k,tone(0xFF91A9));
        oval(x+15*k,y-10*k,8*k,14*k,tone(0xFFBAC9));
        oval(x+12*k,y-5*k,12*k,8*k,tone(0xFFF3ED));
        oval(x+16*k,y-3*k,6*k,5*k,tone(0xFFC65A));
    }
}
static void wave(CGFloat x,CGFloat y,CGFloat width,CGFloat alpha) {
    fill(NSMakeRect(x,y,width,1.8),1,[NSColor.whiteColor colorWithAlphaComponent:alpha]);
}
@implementation Cafe
- (BOOL)isFlipped{return YES;}
- (void)resetCursorRects{
    if(_demo)[self addCursorRect:self.bounds cursor:_demo];
}
- (void)updateCursor {
    [self.window invalidateCursorRectsForView:self];
    [self setNeedsDisplay:YES];
}
- (void)drawSill {
    BOOL dark=inDark(self.effectiveAppearance);
    [NSGraphicsContext saveGraphicsState];
    [[NSBezierPath bezierPathWithRoundedRect:self.bounds xRadius:17 yRadius:17] addClip];
    NSColor *paper=adaptive(0xFFF4DF,0x392D29), *sill=adaptive(0xE89D75,0x845145);
    [paper setFill]; NSRectFill(self.bounds);
    NSGradient *day=[[NSGradient alloc] initWithStartingColor:tone(dark?0x26335B:0xA5DADC)
                                                 endingColor:tone(dark?0x7E6882:0xFFF5CA)];
    [day drawInRect:NSMakeRect(0,0,222,112) angle:90];
    oval(26,22,31,31,tone(dark?0xFFF0CC:0xFFF6AC));
    if(dark){
        oval(36,16,30,29,tone(0x45466A));
        spark(74,19,4,tone(0xFFF5DC));spark(21,62,3,tone(0xFFF5DC));
        spark(181,36,5,tone(0xFFF5DC));
    }else{
        cloud(-9,66,.95);cloud(159,47,.83);
    }
    NSColor *trim=adaptive(0xFFFDF5,0x4F4145);
    fill(NSMakeRect(0,71,228,5),1,trim);
    fill(NSMakeRect(61,-4,6,119),1,trim);
    fill(NSMakeRect(168,-4,6,119),1,trim);
    fill(NSMakeRect(0,103,240,10),2,trim);
    fill(NSMakeRect(0,113,239,37),0,sill);
    // A little folded gingham blanket, in the colours of the cat's bed.
    fill(NSMakeRect(18,108,184,52),14,adaptive(0xFFC7B2,0xAD6A6D));
    for(int j=0;j<10;j++)fill(NSMakeRect(26+j*18,109,8,45),3,[trim colorWithAlphaComponent:.34]);
    for(int j=0;j<2;j++)fill(NSMakeRect(18,116+18*j,184,8),2,[trim colorWithAlphaComponent:.38]);
    NSGradient *fade=[[NSGradient alloc] initWithStartingColor:[paper colorWithAlphaComponent:0] endingColor:paper];
    [fade drawFromPoint:NSMakePoint(161,0) toPoint:NSMakePoint(222,0) options:NSGradientDrawsAfterEndingLocation];
    oval(59,113,107,10,[tone(0x5C3421) colorWithAlphaComponent:.13]);
    [NSGraphicsContext saveGraphicsState];
    NSShadow *shadow=[NSShadow new];shadow.shadowColor=[tone(0x4C2A1A) colorWithAlphaComponent:.21];
    shadow.shadowOffset=NSMakeSize(0,-2);shadow.shadowBlurRadius=3;[shadow set];
    paint(_art,aspect(_art,111,65,111));
    [NSGraphicsContext restoreGraphicsState];
    NSColor *soft=adaptive(0x85503B,0xF2C9A7);
    textAt(_poseName,282,57,17,NSFontWeightSemibold,adaptive(0x4C3024,0xFFF4E4),YES);
    textAt(_starTip?@"用爪尖的星星中心点击":@"移到这里试用光标",282,85,12,NSFontWeightRegular,soft,YES);
    oval(390,6,106,106,[NSColor.whiteColor colorWithAlphaComponent:dark?.09:.81]);
    NSBezierPath *circle=[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(390,6,106,106)];
    [adaptive(0xD5AB83,0xAC7D61) setStroke];CGFloat dash[]={3,3};[circle setLineDash:dash count:2 phase:0];circle.lineWidth=1;[circle stroke];
    if(_nativeMode)paint(_art,NSMakeRect(round(443-_art.size.width/2),round(59-_art.size.height/2),_art.size.width,_art.size.height));
    else paint(_art,aspect(_art,443,59,_points));
    textAt(_nativeMode?@"系统大小":[NSString stringWithFormat:@"实际大小 · %d pt",_points],443,127,11.5,NSFontWeightMedium,soft,YES);
    [NSGraphicsContext restoreGraphicsState];
}
- (void)drawPond:(NSRect)dirty{
    BOOL dark=inDark(self.effectiveAppearance);
    [NSGraphicsContext saveGraphicsState];
    NSRect r=self.bounds;
    [[NSBezierPath bezierPathWithRoundedRect:r xRadius:17 yRadius:17] addClip];
    NSGradient *sky=[[NSGradient alloc] initWithStartingColor:tone(dark?0x203557:0xB9E5FF) endingColor:tone(dark?0x567598:0xF6FCF8)];
    [sky drawFromPoint:NSMakePoint(0,0) toPoint:NSMakePoint(0,107) options:NSGradientDrawsAfterEndingLocation];
    oval(34,20,33,33,tone(dark?0xFFF1C9:0xFFF1A5));
    if (dark) {
        oval(44,15,30,30,tone(0x2F4669));
        for (int i=0;i<14;i++){
            double d=i%3==0?2.2:1.3;
            oval(12+(i*37)%231,11+(i*17)%56,d,d,[NSColor.whiteColor colorWithAlphaComponent:.83]);
        }
    } else {cloud(-7,44,1.1);cloud(190,34,.73);}
    oval(-55,72,163,74,tone(dark?0x285966:0x9ADBBF));oval(118,79,166,54,tone(dark?0x1F5365:0x94D6C2));
    oval(192,65,151,86,tone(dark?0x356579:0xB4E1BD));oval(-16,90,115,62,tone(dark?0x184357:0x62C6A2));
    NSGradient *water=[[NSGradient alloc] initWithStartingColor:tone(dark?0x32667F:0xABEBF0) endingColor:tone(dark?0x275477:0x85D5E9)];
    [water drawInRect:NSMakeRect(0,100,r.size.width,56) angle:90];
    wave(5,104,39,.85);wave(56,109,12,.78);wave(180,110,22,.62);wave(193,133,31,.73);
    wave(77,134,21,.65);wave(239,117,52,.65);wave(211,105,30,.75);
    lily(16,121,.94,YES);lily(52,115,.44,NO);lily(208,117,.63,NO);
    NSColor *fade=tone(dark?0x283A4F:0xECF6FF);
    NSGradient *haze=[[NSGradient alloc] initWithStartingColor:[fade colorWithAlphaComponent:0] endingColor:fade];
    [haze drawFromPoint:NSMakePoint(164,0) toPoint:NSMakePoint(325,0) options:NSGradientDrawsAfterEndingLocation];
    oval(79,113,108,14,[NSColor.whiteColor colorWithAlphaComponent:.62]);
    oval(82,114,102,12,[tone(dark?0x317196:0x72CADE) colorWithAlphaComponent:.88]);
    oval(92,114,84,8,[tone(0x225B80) colorWithAlphaComponent:.18]);
    [NSGraphicsContext saveGraphicsState];
    NSShadow *shadow=[NSShadow new];shadow.shadowColor=[tone(0x25556C) colorWithAlphaComponent:.22];shadow.shadowOffset=NSMakeSize(0,-2);shadow.shadowBlurRadius=3;[shadow set];
    CGFloat baseline=[_poseName isEqualToString:artTitle(Frog+Finger)]?76:([_poseName isEqualToString:artTitle(Frog+Horizontal)]?72:65);
    paint(_art,aspect(_art,133,baseline,111));
    [NSGraphicsContext restoreGraphicsState];
    NSColor *navy=adaptive(0x193754,0xF0F6FF);
    NSColor *soft=adaptive(0x496680,0xBACDE1);
    textAt(_poseName,287,57,18,NSFontWeightSemibold,navy,YES);
    textAt(@"移到这里试用光标",287,85,12,NSFontWeightRegular,soft,YES);
    oval(390,6,106,106,[NSColor.whiteColor colorWithAlphaComponent:dark?.09:.78]);
    NSBezierPath *circle=[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(390,6,106,106)];
    [adaptive(0xBDD6ED,0x506E8F) setStroke];CGFloat dash[]={3,3};[circle setLineDash:dash count:2 phase:0];circle.lineWidth=1;[circle stroke];
    if(_nativeMode) paint(_art,NSMakeRect(round(443-_art.size.width/2),round(59-_art.size.height/2),_art.size.width,_art.size.height));
    else paint(_art,aspect(_art,443,59,_points));
    textAt(_nativeMode?@"系统大小":[NSString stringWithFormat:@"实际大小 · %d pt",_points],443,127,11.5,NSFontWeightMedium,soft,YES);
    [NSGraphicsContext restoreGraphicsState];
}
- (void)drawRect:(NSRect)dirty{
    if(_tuxedo){[self drawSill];return;}
    if(_pond){[self drawPond:dirty];return;}
    BOOL dark=inDark(self.effectiveAppearance);
    [NSGraphicsContext saveGraphicsState];
    NSRect r=self.bounds;
    [[NSBezierPath bezierPathWithRoundedRect:r xRadius:17 yRadius:17] addClip];
    NSColor *cream=adaptive(0xFFF3DC,0x412E2D),*milk=adaptive(0xFFF6F2,0x3B292F);
    NSGradient *sky=[[NSGradient alloc] initWithStartingColor:cream endingColor:milk];
    [sky drawInRect:r angle:0];
    NSColor *rose=adaptive(0xF98A8A,0xBB5369),*paper=adaptive(0xFFFDF3,0xF0CAA7);
    NSColor *check=[rose colorWithAlphaComponent:.24];
    for(int i=0;i<9;i++){
        NSColor *c=i%2?paper:rose;
        CGFloat x=-8+i*28;
        fill(NSMakeRect(x,-12,28,24),0,c);
        oval(x,2,28,19,c);
    }
    for(int i=0;i<21;i++)fill(NSMakeRect(i*12,112,6,35),0,check);
    for(int j=0;j<3;j++)fill(NSMakeRect(0,112+j*12,252,6),0,check);
    NSGradient *fade=[[NSGradient alloc] initWithStartingColor:[milk colorWithAlphaComponent:0] endingColor:milk];
    [fade drawFromPoint:NSMakePoint(185,0) toPoint:NSMakePoint(255,0) options:NSGradientDrawsAfterEndingLocation];
    spark(36,56,10,adaptive(0xF2B04C,0xFFC665));spark(176,91,8,adaptive(0xF2B04C,0xFFC665));
    spark(50,94,5,rose);heart(184,42,.95,rose);heart(204,34,.58,rose);
    oval(62,117,96,12,[tone(0x9F3945) colorWithAlphaComponent:.14]);
    [NSGraphicsContext saveGraphicsState];
    NSShadow *shadow=[NSShadow new];shadow.shadowColor=[tone(0xAD483B) colorWithAlphaComponent:.2];shadow.shadowOffset=NSMakeSize(0,-3);shadow.shadowBlurRadius=3;[shadow set];
    paint(_art,aspect(_art,110,73,108));
    [NSGraphicsContext restoreGraphicsState];
    NSColor *navy=adaptive(0x563038,0xFFF3DE);
    NSColor *soft=adaptive(0x8B5861,0xE3BDCB);
    textAt(_poseName,280,57,18,NSFontWeightSemibold,navy,YES);
    textAt(_starTip?@"用金色星星的中心点击链接":@"移到这里试用光标",280,85,12,NSFontWeightRegular,soft,YES);
    oval(390,6,106,106,[NSColor.whiteColor colorWithAlphaComponent:dark?.08:.78]);
    NSBezierPath *circle=[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(390,6,106,106)];
    [adaptive(0xF3BAC3,0x8D5665) setStroke];CGFloat dash[]={3,3};[circle setLineDash:dash count:2 phase:0];circle.lineWidth=1;[circle stroke];
    if(_nativeMode) paint(_art,NSMakeRect(round(443-_art.size.width/2),round(59-_art.size.height/2),_art.size.width,_art.size.height));
    else paint(_art,aspect(_art,443,59,_points));
    textAt(_nativeMode?@"系统大小":[NSString stringWithFormat:@"实际大小 · %d pt",_points],443,127,11.5,NSFontWeightMedium,soft,YES);
    [NSGraphicsContext restoreGraphicsState];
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
        [(i+j)%2?tone(0xE9EAEF):tone(0xFFFFFF) setFill];NSRectFill(NSMakeRect(i*10,j*10,10,10));
    }
    paint(_art,self.bounds);
    NSBezierPath *p=[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(_anchor.x-6,_anchor.y-6,12,12)];
    [p moveToPoint:NSMakePoint(_anchor.x-11,_anchor.y)];[p lineToPoint:NSMakePoint(_anchor.x+11,_anchor.y)];
    [p moveToPoint:NSMakePoint(_anchor.x,_anchor.y-11)];[p lineToPoint:NSMakePoint(_anchor.x,_anchor.y+11)];
    [NSColor.whiteColor setStroke];p.lineWidth=3.5;[p stroke];[tone(0xE23049) setStroke];p.lineWidth=1.6;[p stroke];
}
@end

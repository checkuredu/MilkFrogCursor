// Offline only. Top-left coordinates match the 200-unit import sheet.
#import <Foundation/Foundation.h>
#import <CoreGraphics/CoreGraphics.h>
#import <CoreText/CoreText.h>
#import <ImageIO/ImageIO.h>
#include <math.h>
enum { W=1440,H=948 };
static CGContextRef g;
static CGColorSpaceRef space;
static CGColorRef color(int n){
    CGFloat c[]={((n>>16)&255)/255.,((n>>8)&255)/255.,(n&255)/255.,1};
    return CGColorCreate(space,c);
}
static void box(double x,double y,double w,double h,double radius,int col){
    CGColorRef c=color(col);
    CGContextSetFillColorWithColor(g,c);
    CGPathRef p=CGPathCreateWithRoundedRect(CGRectMake(x,H-y-h,w,h),radius,radius,NULL);
    CGContextAddPath(g,p);CGContextFillPath(g);CGPathRelease(p);CGColorRelease(c);
}
static void label(NSString *s,int x,int y,int px,int col,int align,int width){
    CTFontRef font=CTFontCreateWithName(px>20?CFSTR("PingFangSC-Semibold"):CFSTR("PingFangSC-Regular"),px,NULL);
    CGColorRef ink=color(col);
    NSAttributedString *a=[[NSAttributedString alloc] initWithString:s attributes:@{
      (__bridge NSString*)kCTFontAttributeName:(__bridge id)font,
      (__bridge NSString*)kCTForegroundColorAttributeName:(__bridge id)ink}];
    CTLineRef ln=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)a);
    double w=CTLineGetTypographicBounds(ln,NULL,NULL,NULL),k=fmin(1,width/fmax(1,w));
    CGContextSaveGState(g);
    CGContextTranslateCTM(g,x-align*w*k*.5,H-y-px*.35*k);
    CGContextScaleCTM(g,k,k);CGContextSetTextPosition(g,0,0);CTLineDraw(ln,g);CGContextRestoreGState(g);
    CFRelease(ln);CGColorRelease(ink);CFRelease(font);
}
static BOOL save(CGImageRef image,NSString *path){
    CGImageDestinationRef dst=CGImageDestinationCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:path],CFSTR("public.png"),1,NULL);
    if(!dst)return NO;
    CGImageDestinationAddImage(dst,image,NULL);
    BOOL ok=CGImageDestinationFinalize(dst);CFRelease(dst);return ok;
}
static void draw(CGImageRef img,int x,int y,int d){
    CGContextDrawImage(g,CGRectMake(x-d/2,H-y-(d+1)/2,d,d),img);
}
static void tip(int x,int y){
    for(int i=0;i<2;i++) {
        int w=i?2:4, col=i?0xE6274F:0xFFFFFF;
        box(x-10,y-w/2,20,w,1,col);box(x-w/2,y-10,w,20,1,col);
    }
}
static void fail(NSString *s){fprintf(stderr,"%s\n",s.UTF8String);exit(2);}
static CGImageRef load(NSString *path,NSString *out,int tx,int ty){
    NSString *n=path.lastPathComponent;
    CGImageSourceRef src=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:path],NULL);
    if(!src || !CGImageSourceGetType(src) || !CFEqual(CGImageSourceGetType(src),CFSTR("public.png")) || CGImageSourceGetCount(src)!=1)
        fail([n stringByAppendingString:@"  需要单帧 PNG"]);
    NSDictionary *m=CFBridgingRelease(CGImageSourceCopyPropertiesAtIndex(src,0,NULL));
    int d=[m[(__bridge NSString*)kCGImagePropertyPixelWidth] intValue];
    if(d<12 || d>2048 || [m[(__bridge NSString*)kCGImagePropertyPixelHeight] intValue]!=d ||
        [m[(__bridge NSString*)kCGImagePropertyOrientation] intValue]>1)
        fail([n stringByAppendingString:@"  请导出正向的 12–2048 像素正方形，建议 200–512"]);
    CGImageRef image=CGImageSourceCreateImageAtIndex(src,0,NULL);
    if(!image || CGImageSourceGetStatusAtIndex(src,0)!=kCGImageStatusComplete)fail([n stringByAppendingString:@"  解码失败"]);
    CFRelease(src);
    CGContextRef ctx=CGBitmapContextCreate(NULL,d,d,8,d*4,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    if(!ctx)fail(@"无法分配位图");
    CGContextDrawImage(ctx,CGRectMake(0,0,d,d),image);CGImageRelease(image);
    unsigned char *bytes=CGBitmapContextGetData(ctx);
    int visible=0,clear=0,edge=0,near=0;
    for(int y=0;y<d;y++)for(int x=0;x<d;x++){
        int a=bytes[4*(y*d+x)+3];
        clear+=a==0;
        if(a<80)continue;
        visible++;
        edge+=(x==0||y==0||x==d-1||y==d-1);
        near+=hypot((x+.5)*200/d-tx,(y+.5)*200/d-ty)<=5;
    }
    if(!visible||!clear)fail([n stringByAppendingString:@"  需要可见主体和全透明背景"]);
    CGContextRef reduced=CGBitmapContextCreate(NULL,200,200,8,800,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    if(!reduced)fail(@"无法分配导入测试画布");
    CGImageRef original=CGBitmapContextCreateImage(ctx);
    CGContextSetInterpolationQuality(reduced,kCGInterpolationHigh);
    CGContextDrawImage(reduced,CGRectMake(0,0,200,200),original);
    CGImageRelease(original);
    unsigned char *test=CGBitmapContextGetData(reduced);
    int solid=0;
    for(int i=3;i<160000;i+=4)solid+=test[i]>48;
    CGContextRelease(reduced);
    if(solid<32)fail([n stringByAppendingString:@"  缩小后主体过少，请增加可见面积"]);
    int len=([n isEqualToString:@"Text.png"])?20:25;printf("%s  %d px   [%d,%d]  %dpt (%d,%d)%s%s%s\n",n.UTF8String,d,tx,ty,len,
        MIN(len-1,(int)round(tx*len/200.)),MIN(len-1,(int)round(ty*len/200.)),
        d<200?"  注意：100 pt 下可能模糊":"",edge?"  注意：检查贴边或裁切":"",
        near?"":"  注意：准星落在透明区，请检查是否有意留空");
    CGImageRef clean=CGBitmapContextCreateImage(ctx);CGContextRelease(ctx);
    if(!save(clean,[out stringByAppendingPathComponent:n]))fail(@"无法写入临时文件");
    return clean;
}
int main(int argc,char **argv){@autoreleasepool {
    if(argc!=3)return 2;
    NSString *dir=@(argv[1]),*out=@(argv[2]);
    NSData *json=[NSData dataWithContentsOfFile:[out stringByAppendingPathComponent:@"render.json"]];
    NSArray *data=[NSJSONSerialization JSONObjectWithData:json options:0 error:NULL];
    if([data[1] count]!=8)return 3;
    space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    g=CGBitmapContextCreate(NULL,W,H,8,W*4,space,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGContextSetInterpolationQuality(g,kCGInterpolationHigh);
    int ink=0x192D3F,muted=0x516576,teal=0x006C64;
    box(0,0,W,H,0,0xF0F4F6);
    label(data[0],40,51,43,ink,0,540);
    label(@"爪爪光标   /   角色校样",W-40,50,23,teal,2,400);
    label(@"红色准星标记点击位置    ·    坐标从左上角起算，范围 0–199    ·    下排对照浅色与深色背景",40,103,20,muted,0,1350);
    for(int i=0;i<8;i++){
        NSArray *row=data[1][i];
        NSString *path=[dir stringByAppendingPathComponent:[row[0] stringByAppendingString:@".png"]];
        int x=36+346*(i%4),y=142+390*(i/4),u=[row[3] intValue],v=[row[4] intValue];
        box(x,y,330,374,20,0xFFFFFF);
        label(row[1],x+20,y+32,23,ink,0,146);
        label(row[2],x+310,y+32,18,teal,2,137);
        if(![[NSFileManager defaultManager] fileExistsAtPath:path]){
            label(@"待补图",x+165,y+175,21,muted,1,130);continue;
        }
        CGImageRef img=load(path,out,u,v);
        box(x+20,y+58,290,214,14,0xEFF3F6);
        draw(img,x+165,y+165,200);
        tip(x+65+u,y+65+v);
        label(row[0],x+20,y+295,17,muted,0,155);
        label([NSString stringWithFormat:@"(%d, %d)",u,v],x+310,y+295,17,muted,2,120);
        for(int dark=0;dark<2;dark++){
            int left=x+20+148*dark;
            box(left,y+313,142,48,10,dark?0x223248:0xF1F3F5);
            draw(img,left+23,y+337,12);draw(img,left+62,y+337,i==1?20:25);draw(img,left+112,y+337,40);
        }
        CGImageRelease(img);
    }
    label(@"底部按 12、25、40 像素绘制，文本中档为 20 像素。请在 App 中复核实际尺寸。",40,928,17,muted,0,1360);
    CGImageRef final=CGBitmapContextCreateImage(g);
    BOOL ok=save(final,[out stringByAppendingPathComponent:@"preview.png"]);
    CGImageRelease(final);CGContextRelease(g);CGColorSpaceRelease(space);
    return ok?0:4;
}}

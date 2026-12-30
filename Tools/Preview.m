#import <Foundation/Foundation.h>
#import <CoreText/CoreText.h>
#define UNIT_TEST 1
#include "../Sources/Session.c"

static int width=1480, height=1560;
static CGContextRef paper;
static CGColorRef rgb(int h) {
    CGFloat values[]={((h>>16)&255)/255.,((h>>8)&255)/255.,(h&255)/255.,1};
    CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGColorRef color=CGColorCreate(space,values);CGColorSpaceRelease(space);return color;
}
static void box(int x,int y,int w,int h,int radius,int hex) {
    CGColorRef color=rgb(hex);CGContextSetFillColorWithColor(paper,color);CGColorRelease(color);
    CGPathRef round=CGPathCreateWithRoundedRect(CGRectMake(x,height-y-h,w,h),radius,radius,NULL);
    CGContextAddPath(paper,round);CGContextFillPath(paper);CGPathRelease(round);
}
static void text(NSString *s,int x,int y,CGFloat size,int color,int weight,BOOL center){
    CGColorRef ink=rgb(color);
    CTFontRef font=CTFontCreateWithName(weight==2?CFSTR("PingFangSC-Semibold"):weight?CFSTR("PingFangSC-Medium"):CFSTR("PingFangSC-Regular"),size,NULL);
    NSDictionary *style=@{(__bridge NSString *)kCTFontAttributeName:(__bridge id)font,
                          (__bridge NSString *)kCTForegroundColorAttributeName:(__bridge id)ink};
    NSAttributedString *attr=[[NSAttributedString alloc]initWithString:s attributes:style];
    CTLineRef line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)attr);
    double w=CTLineGetTypographicBounds(line,NULL,NULL,NULL);
    CGContextSetTextPosition(paper,round(x-(center?w/2:0)),round(height-y-size*.36));
    CTLineDraw(line,paper);
    CFRelease(line);CFRelease(font);CGColorRelease(ink);
}
static void display(const char *path,int index,int role,int x,int y,int side){
    Cursor item={0};
    Assignment a={index,side/2,100,100,0,0};
    if(!makeArtwork(path,"",role,a,&item))exit(2);
    CGImageRef shape=(CGImageRef)CFArrayGetValueAtIndex(item.images,1);
    CGContextDrawImage(paper,CGRectMake(x-side/2,height-y-side/2,side,side),shape);
    discard(&item);
}
int main(int argc,char **argv){@autoreleasepool {
    BOOL pair=argc==4&&!strcmp(argv[3],"--pair");
    BOOL duo=argc==4&&!strcmp(argv[3],"--duo");
    BOOL cat=argc==4&&!strcmp(argv[3],"--cats");
    if(argc!=3&&!pair&&!duo&&!cat)return 1;
    if(pair){width=1200;height=704;}
    if(cat){width=1554;height=1200;}
    if(duo){width=1370;height=593;}
    CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    paper=CGBitmapContextCreate(NULL,width,height,8,4*width,space,(CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(space);
    int ink=0x40272d,rose=0xb73953,mute=0x855960;
    box(0,0,width,height,0,0xfffaf6);
    if(pair){
        box(0,0,width,height,0,0xF5F5F7);
        text(@"双鼠搭档",38,49,36,0x1D1D1F,2,NO);
        text(@"爪爪光标",218,52,24,0x64646B,1,NO);
        text(@"角色原作   @美叽和大鼠（砂糖仙贝）",774,51,23,0x45454C,1,NO);
        int sequence[]={Arrow,Text,Finger,Busy,Horizontal,Vertical,Diagonal,Mirror};
        NSArray *titles=@[@"叠叠乐",@"一起读字",@"分享糖果",@"同坐泳圈",@"一起躺平",@"举高高",@"滑滑梯",@"送你一朵"];
        NSArray *captions=@[@"普通指针",@"文本选择",@"链接指针",@"忙碌等待",@"左右缩放",@"上下缩放",@"斜向缩放 ↘",@"斜向缩放 ↗"];
        for(int i=0;i<8;i++){
            int x=32+287*(i%4), y=98+291*(i/4);
            box(x,y,275,278,22,0xFFFFFF);
            display(argv[1],partnerPose(sequence[i]),sequence[i],x+138,y+105,178);
            text(titles[i],x+138,y+216,24,0x1D1D1F,2,YES);
            text(captions[i],x+138,y+248,19,0x636367,0,YES);
        }
    }else if(cat){
        box(0,0,width,height,0,0xFFFCF6);
        text(@"黏糕",44,57,45,0x242735,2,NO);
        text(@"爪爪光标   /   2.1",width-245,59,23,0x565B68,1,NO);
        int roles[]={Arrow,Text,Finger,Busy,CatSit,Horizontal,Vertical,Diagonal,Mirror,CatNap};
        NSArray *actions=@[@"普通指针",@"文本选择",@"链接指针",@"忙碌等待",@"乖乖坐 · 可选",@"左右缩放",@"上下缩放",@"斜向缩放 ↘",@"斜向缩放 ↗",@"翻肚睡 · 可选"];
        for(int r=0;r<2;r++){
            int top=112+r*534,accent=r?0x306A68:0xA15328;
            box(26,top,width-52,516,36,r?0xDFEFEC:0xFFEBCF);
            text(r?@"写实版":@"动画版",171,top+54,32,accent,2,YES);
            NSString *portrait=[NSString stringWithFormat:@"%s/../Art/Cats/%@Portrait.png",argv[1],r?@"Photo":@"Toon"];
            CGImageSourceRef src=CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:portrait],NULL);
            if(!src)return 6;
            CGImageRef im=CGImageSourceCreateImageAtIndex(src,0,NULL);
            CGFloat h=379,w=h*CGImageGetWidth(im)/CGImageGetHeight(im);
            CGColorRef shadow=rgb(r?0xB8DAD6:0xF7D1AD);
            CGContextSetFillColorWithColor(paper,shadow);CGColorRelease(shadow);
            CGContextFillEllipseInRect(paper,CGRectMake(60,height-top-477,222,21));
            CGContextDrawImage(paper,CGRectMake(171-w*.5,height-top-467,w,h),im);
            CFRelease(src);CGImageRelease(im);
            for(int j=0;j<CatPoseCount;j++){
                int x=305+241*(j%5),y=top+17+246*(j/5);
                box(x,y,229,236,22,r?0xF6FBFA:0xFFFBF4);
                display(argv[1],(r?CatPhoto:CatToon)+roles[j],roles[j]<PoseCount?roles[j]:(roles[j]==CatSit?Arrow:Busy),x+114,y+102,178);
                text(actions[j],x+114,y+211,20,j%5==4?accent:0x343644,1,YES);
            }
        }
    }else if(duo) {
        int sequence[]={Arrow,Text,Finger,Busy,Horizontal,Vertical};
        NSArray *captions=@[@"普通指针",@"文本选择",@"链接指针",@"忙碌等待",@"左右缩放",@"上下缩放"];
        text(@"爪爪光标",46,44,36,ink,2,NO);
        text(@"美叽和大鼠",246,46,27,rose,1,NO);
        text(@"角色原作   @美叽和大鼠（砂糖仙贝）",937,46,23,rose,1,NO);
        for(int i=0;i<6;i++)text(captions[i],246+196*i,110,24,mute,1,YES);
        for(int row=0;row<2;row++){
            int y=143+221*row;
            box(26,y,width-52,204,27,row?0xe9effa:0xffe9ed);
            text(row?@"大鼠":@"美叽",88,y+100,34,row?0x3b4e71:rose,2,YES);
            box(141,y+25,2,154,1,row?0xcbd6e7:0xf6cdd6);
            for(int i=0;i<6;i++)display(argv[1],(row?Dashu:Meiji)+sequence[i],sequence[i],246+i*196,y+102,178);
        }
    } else {
    box(0,0,width,291,0,0xffebdf);
    for(int i=0;i<36;i++){
        int color=i%2?0xfffcf1:0xf98a8a;
        box(-16+i*42,-40,42,76,21,color);
    }
    text(@"爪爪光标",58,114,52,ink,2,NO);
    text(@"6 个系列  ·  52 款造型",60,180,27,rose,1,NO);
    text(@"双鼠原作  @美叽和大鼠（砂糖仙贝）",60,232,20,rose,1,NO);
    NSArray *labels=@[@"小奶蛙",@"美叽",@"大鼠",@"双鼠搭档",@"黏糕动画",@"黏糕写实"];
    int focus[]={Frog,Meiji,Dashu,Pair,CatToon,CatPhoto};
    NSArray *titles=@[@"伸爪爪",@"刷手机",@"闹脾气",@"困扁了",@"趴一会",@"棒棒糖",@"举高高",@"星星眼",
       @"生闷气",@"斜眼看",@"满头问号",@"戴眼镜",@"躺平了",@"敬个礼",@"哭唧唧",@"送你花",@"叠叠乐",
       @"抱箭头",@"托腮思考",@"捧腹大笑",@"斜举箭头",@"拉伸箭头",@"伸手一指",@"爬杆",@"斜举箭头",
       @"抱住箭头",@"探头读字",@"蜷起来睡",@"斜趴 ↘",@"双爪扒住",@"肉垫击掌",@"爬竖杆",@"斜趴 ↗",@"乖乖坐",@"翻肚睡",
       @"抱住箭头",@"探头读字",@"蜷起来睡",@"斜趴 ↘",@"双爪扒住",@"肉垫击掌",@"爬竖杆",@"斜趴 ↗",@"乖乖坐",@"翻肚睡",
       @"一起读字",@"同坐泳圈",@"滑滑梯",@"一起躺平",@"分享糖果",@"举高高",@"送你一朵"];
    for(int i=0;i<6;i++){
        display(argv[1],focus[i],Arrow,471+178*i,136,152);
        text(labels[i],471+178*i,244,23,ink,1,YES);
    }
    int order[]={Arrow,Text,Finger,Busy,Horizontal,Vertical,Diagonal,Mirror};
    NSArray *roles=@[@"普通指针",@"文本选择",@"链接指针",@"忙碌等待",@"左右缩放",@"上下缩放",@"斜向缩放 ↘",@"斜向缩放 ↗"];
    text(@"默认搭配",105,341,21,mute,1,YES);
    for(int j=0;j<8;j++)text(roles[j],244+159*j,341,21,mute,1,YES);
    int heads[]={Frog,Meiji,Dashu,Pair,CatToon,CatPhoto};
    int swatches[]={0xe7f6ff,0xfdecf0,0xeef1f9,0xffefdd,0xFFEBCF,0xDFEFEC};
    int colors[]={0x1669ae,0xb93752,0x3d4665,0x804C31,0xA15328,0x306A68};
    for(int row=0;row<ProfileCount;row++){
        int y=380+194*row;
        box(36,y,1408,178,24,swatches[row]);
        text(labels[row],105,y+87,row<3?31:row<4?26:22,colors[row],2,YES);
        box(171,y+30,2,118,1,row==1?0xf4cbd2:0xd9dded);
        for(int j=0;j<8;j++){
            int role=order[j],p=row==3?profilePose(PairProfile,role):heads[row]+role,x=244+159*j;
            display(argv[1],p,role,x,y+70,110);
            text(titles[p],x,y+145,21,ink,1,YES);
        }
    }
    }
    CGImageRef img=CGBitmapContextCreateImage(paper);
    NSURL *file=[NSURL fileURLWithPath:@(argv[2])];
    CGImageDestinationRef dest=CGImageDestinationCreateWithURL((__bridge CFURLRef)file,CFSTR("public.png"),1,NULL);
    if(!dest)return 3;
    CGImageDestinationAddImage(dest,img,NULL);
    bool ok=CGImageDestinationFinalize(dest);
    CFRelease(dest);CGImageRelease(img);CGContextRelease(paper);return ok?0:4;
}}

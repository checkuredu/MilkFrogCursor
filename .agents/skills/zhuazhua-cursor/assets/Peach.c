// Original 8-pose sample. 100 x 100 units, y down. Outputs 400 px.
// Compile with -framework CoreGraphics -framework ImageIO -framework CoreFoundation.
// Run inside an empty output folder. Copy character.json from example/.
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
static CGContextRef g;
enum {ink=0x272036, black=0x19192b, peach=0xffa38c, blush=0xf6626a, leaf=0x21bc8a, white=0xffffff, cream=0xffdfb6};
static void paint(int c, int line, double w) {
    CGContextSetRGBFillColor(g,(c>>16)/255.,(c>>8&255)/255.,(c&255)/255.,1);
    CGContextSetRGBStrokeColor(g,(line>>16)/255.,(line>>8&255)/255.,(line&255)/255.,1);
    CGContextSetLineWidth(g,w);
    CGContextDrawPath(g,w?kCGPathFillStroke:kCGPathFill);
}
static void oval(double x,double y,double w,double h,int c,double s) {
    CGContextAddEllipseInRect(g,CGRectMake(x-w/2,y-h/2,w,h));paint(c,ink,s);
}
static void M(double x,double y){CGContextMoveToPoint(g,x,y);}
static void L(double x,double y){CGContextAddLineToPoint(g,x,y);}
static void C(double a,double b,double c,double d,double e,double f){CGContextAddCurveToPoint(g,a,b,c,d,e,f);}
static void line(double w){CGContextSetLineWidth(g,w);CGContextSetRGBStrokeColor(g,.14,.095,.15,1);CGContextStrokePath(g);}
static void tilt(double x,double y,double a){CGContextSaveGState(g);CGContextTranslateCTM(g,x,y);CGContextRotateCTM(g,a*M_PI/180);}
static void paw(double x,double y,double a){
    tilt(x,y,a);oval(0,0,14,12,cream,2.1);M(-2,3);L(-2,5);M(2,3);L(2,5);line(1.1);CGContextRestoreGState(g);
}
static void face(double x,double y,double angle,double k,int mood) {
    tilt(x,y,angle);CGContextScaleCTM(g,k,k);
    M(-1,-20);C(-5,-32,5,-37,16,-35);C(15,-25,9,-20,-1,-20);paint(leaf,ink,2.4);
    M(-2,-20);C(-4,-30,-14,-30,-20,-28);C(-18,-17,-11,-16,-2,-20);paint(0x95d962,ink,2.4);
    M(0,-18);C(31,-30,48,23,5,24);C(-41,28,-38,-17,-14,-21);
    C(-7,-23,4,-18,6,-12);paint(peach,ink,2.8);
    M(-22,11);C(-9,19,14,15,25,4);C(20,27,-12,27,-22,11);paint(0xffc89e,0,0);
    oval(-17,-12,8,4,0xffead3,0);
    for(int i=-1;i<=1;i+=2){
        oval(18*i,6,10,6,blush,0);
        if(mood==1 || (mood==2&&i==1)){
            double a=i*11;M(a-4,1);C(a-2,4,a+2,4,a+4,1);line(2.4);
        }else{oval(11*i,-1,5.6,8,ink,0);oval(11*i-.8,-2.4,1.9,2.3,white,0);}
    }
    if(mood==1)oval(0,6,4,4,ink,0);
    else if(mood==3){M(-5,4);L(5,4);C(5,13,-4,13,-5,4);paint(0xd24655,ink,2);}
    else {M(-4,4);C(-3,8,3,8,4,4);line(2.1);}
    CGContextRestoreGState(g);
}
static void rail(double x,double y,double length,double angle,int text){
    tilt(x,y,angle);double w=length/2;
    if(text){
        M(-w,-13);L(-w+6,-13);L(-w+9,-5);L(w-9,-5);L(w-6,-13);L(w,-13);
        L(w,13);L(w-6,13);L(w-9,5);L(-w+9,5);L(-w+6,13);L(-w,13);
    }else{
        M(-w,0);L(-w+16,-14);L(-w+16,-5);L(w-16,-5);L(w-16,-14);L(w,0);
        L(w-16,14);L(w-16,5);L(-w+16,5);L(-w+16,14);
    }
    CGContextClosePath(g);paint(black,white,2.6);CGContextRestoreGState(g);
}
static void pose(int i){
    if(i==0){
        face(65,50,13,.99,0);
        M(5,5);L(5,70);L(22,54);L(38,90);L(51,84);L(36,50);L(48,50);CGContextClosePath(g);
        paint(black,white,2.5);paw(40,52,-12);paw(73,72,8);
    }else if(i==1||i==5){
        face(56,48,i==1?-15:12,1.1,i==1?0:3);rail(i==1?22:23,50,91,90,i==1);
        paw(26,40,-42);paw(27,65,-25);paw(66,73,9);
    }else if(i==2){
        face(58,57,-10,1.11,2);paw(30,35,42);paw(68,80,15);
        M(18,5);L(23,16);L(34,21);L(23,26);L(18,38);L(13,26);L(4.5,21);L(13,16);CGContextClosePath(g);paint(0xffd04b,ink,2.4);
    }else if(i==3){
        int c[]={0xff6568,0xffb538,0x30c48c,0x4f9bf0,0x836be2,0xef69a0};
        oval(50,50,88,88,white,2.1);
        for(int j=0;j<6;j++){double a=j*M_PI/3;M(50,50);CGContextAddArc(g,50,50,42,a,a+M_PI/3+.02,0);paint(c[j],0,0);}
        oval(50,50,60,60,white,2.2);face(49,53,-14,.94,1);paw(33,76,-16);paw(53,78,9);
    }else{
        int a=i==4?0:(i==6?45:-45);
        tilt(i==4?50:(i==6?37:63),i==4?74:63,a);
        face(0,-23,(i==7?10:-6),i==4?1.12:1,i==6?3:(i==4?1:0));
        rail(0,0,i==4?92:88,0,0);paw(-14,-4,8);paw(14,-4,-8);CGContextRestoreGState(g);
    }
}
int main(void){
    const char *files[]={"Arrow.png","Text.png","Finger.png","Busy.png","Horizontal.png","Vertical.png","Diagonal.png","Mirror.png"};
    CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    for(int i=0;i<8;i++){
        if(!access(files[i],F_OK))return 2;
        g=CGBitmapContextCreate(NULL,400,400,8,1600,cs,kCGImageAlphaPremultipliedLast);
        CGContextTranslateCTM(g,0,400);CGContextScaleCTM(g,4,-4);
        CGContextSetLineCap(g,kCGLineCapRound);CGContextSetLineJoin(g,kCGLineJoinRound);
        pose(i);
        CGImageRef mask=CGBitmapContextCreateImage(g);
        CGContextTranslateCTM(g,0,100);CGContextScaleCTM(g,1,-1);
        CGContextSetBlendMode(g,kCGBlendModeDestinationOver);CGContextSetRGBFillColor(g,1,1,1,1);
        for(int t=0;t<16;t++){
            CGRect r=CGRectMake(1.5*cos(t*M_PI/8),1.5*sin(t*M_PI/8),100,100);
            CGContextSaveGState(g);CGContextClipToMask(g,r,mask);CGContextFillRect(g,r);CGContextRestoreGState(g);
        }
        CGImageRelease(mask);
        CGImageRef output=CGBitmapContextCreateImage(g);
        CFURLRef url=CFURLCreateFromFileSystemRepresentation(NULL,(const UInt8*)files[i],strlen(files[i]),0);
        CGImageDestinationRef dst=CGImageDestinationCreateWithURL(url,CFSTR("public.png"),1,NULL);
        CGImageDestinationAddImage(dst,output,NULL);if(!CGImageDestinationFinalize(dst))return 3;
        CFRelease(dst);CFRelease(url);CGImageRelease(output);CGContextRelease(g);
    }
    CGColorSpaceRelease(cs);
    return 0;
}

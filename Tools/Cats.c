// Build-time only. The app installs one 200 px cursor per scene and never
// needs the full-size source sheets. Coordinates are top-left, in 100 pt.
#include "ArtIO.h"
#include "../Sources/Pointer.h"
static const double Rad=M_PI/180.0;
static void lay(CGContextRef c,CGImageRef img,double x,double y,double h,double ax,double ay,double angle){
    double w=h*CGImageGetWidth(img)/CGImageGetHeight(img);
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,x,y);
    CGContextRotateCTM(c,angle*Rad);
    CGContextScaleCTM(c,1,-1);
    CGContextDrawImage(c,CGRectMake(-ax*w,(ay-1)*h,w,h),img);
    CGContextRestoreGState(c);
}
static void resizeBar(CGContextRef c,int role) {
    double d=44.5,t=27.6;
    CGPoint outline[]={{-d,0},{-t,-14},{-t,-5.6},{t,-5.6},{t,-14},
        {d,0},{t,14},{t,5.6},{-t,5.6},{-t,14}};
    CGPoint mid=artworkTip(CatToon+role,role);
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,mid.x*100,mid.y*100);
    CGContextRotateCTM(c,Rad*(role==Vertical?90:role==Diagonal?45:role==Mirror?-45:0));
    darkFigure(c,outline,10);
    CGContextRestoreGState(c);
}
static void arrow(CGContextRef c,CGImageRef img,bool real){
    CGPoint body[]={{5,5},{5,62},{17,51},{34,94},{46,89},{28,46},{43,46}};
    darkFigure(c,body,7);
    if(real)lay(c,img,29.5,78,78,.102,.906,0);
    else lay(c,img,34.5,77,82,.132,.865,0);
    // The arrowhead clears the cheek, and the handle passes under the paw.
    CGContextSaveGState(c);
    CGContextClipToRect(c,CGRectMake(0,0,100,60));
    darkFigure(c,body,7);
    CGContextRestoreGState(c);
}
static void perched(CGContextRef c,CGImageRef img){
    // Extend the arrow tail into a short perch under both white paws.
    CGPoint p[]={{5,5},{5,64},{17.5,52.5},{34.8,94},{83,94},{83,82.5},
                 {43,82.5},{28,47.5},{45,47.5}};
    darkFigure(c,p,9);
    lay(c,img,62,4,81,.50,0,0);
}
static void ibeam(CGContextRef c){
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,-3,0);
    beam(c);
    CGContextRestoreGState(c);
}
static void readText(CGContextRef c,CGImageRef img,bool real){
    ibeam(c);
    lay(c,img,22,47.5,84,real?.092:.044,.5,0);
    // Keep the gap between both paws on the text baseline.
    CGContextSaveGState(c);
    CGRect regions[]={{ {0,0},{100,43} },{ {0,real?61.5:59.5},{100,real?4:7} },{ {0,real?86:83},{100,19} }};
    CGContextClipToRects(c,regions,3);
    ibeam(c);
    CGContextRestoreGState(c);
}
static void shine(CGContextRef c,double x,double y){
    CGContextSaveGState(c);CGContextTranslateCTM(c,x,y);
    CGContextMoveToPoint(c,0,-11.6);
    CGContextAddCurveToPoint(c,2.3,-3.5,3.0,-2.9,10.2,0);
    CGContextAddCurveToPoint(c,3.2,2.2,2.1,3,0,11.6);
    CGContextAddCurveToPoint(c,-2.1,3,-3.2,2.2,-10.2,0);
    CGContextAddCurveToPoint(c,-3.0,-2.9,-2.3,-3.5,0,-11.6);
    CGContextClosePath(c);tint(c,0xFFCB36);
    CGContextSetRGBStrokeColor(c,.1,.066,.08,1);CGContextSetLineWidth(c,2.5);
    CGContextDrawPath(c,kCGPathFillStroke);
    tint(c,0xFF614A);CGContextSetLineWidth(c,2.9);
    CGContextMoveToPoint(c,-7.4,-7.5);CGContextAddLineToPoint(c,-11.4,-11.5);
    CGContextMoveToPoint(c,-1.5,-15);CGContextAddLineToPoint(c,-1.5,-17.5);
    CGContextStrokePath(c);
    CGContextRestoreGState(c);
}
static void highFive(CGContextRef c,CGImageRef img,bool real){
    CGPoint tip=artworkTip((real?CatPhoto:CatToon)+Finger,Finger);
    if(real)lay(c,img,51,51,85,.5,.5,0);
    else lay(c,img,50,49,88,.5,.5,0);
    shine(c,tip.x*100,tip.y*100);
}
static void climbUp(CGContextRef c,CGImageRef img,bool real){
    resizeBar(c,Vertical);
    // Pivot on the line between the two real paws. Never mirror the nose,
    // the long black sleeve on the right or the taller white left sock.
    CGContextSaveGState(c);
    // Round off the portrait at the bottom as it emerges from the rail.
    CGContextMoveToPoint(c,3,0);CGContextAddLineToPoint(c,100,0);
    CGContextAddLineToPoint(c,100,31);
    CGContextAddCurveToPoint(c,79,83,58,93,23,79);
    CGContextAddLineToPoint(c,3,74);CGContextClosePath(c);CGContextClip(c);
    if(real)lay(c,img,27,49,60,.238,.446,21);
    else lay(c,img,27,49.4,68,.144,.465,7);
    CGContextRestoreGState(c);
    CGContextSaveGState(c);
    // The shaft slips behind the paws. Its boundary follows the wrist
    // rather than cutting straight across the middle of the foreleg.
    CGContextMoveToPoint(c,4,26);
    CGContextAddCurveToPoint(c,18,27,19,35,25,34);
    CGContextAddLineToPoint(c,25,65);
    CGContextAddCurveToPoint(c,18,68,19,74,4,75);
    CGContextClosePath(c);
    CGContextAddRect(c,CGRectMake(0,0,100,22));
    CGContextAddRect(c,CGRectMake(0,77.6,100,22.4));
    CGContextClip(c);
    resizeBar(c,Vertical);
    CGContextRestoreGState(c);
}
static void across(CGContextRef c,CGImageRef img,bool real){
    resizeBar(c,Horizontal);
    lay(c,img,50,4.6,real?75:73,.5,0,0);
    // Trace the negative space between the two mittens.
    CGContextMoveToPoint(c,real?40.6:41.5,68.4);
    CGContextAddLineToPoint(c,real?58.8:58.4,68.4);
    CGContextAddQuadCurveToPoint(c,56.8,72,57.6,76.5);
    CGContextAddLineToPoint(c,real?43.3:43.6,76.5);
    CGContextAddQuadCurveToPoint(c,43.5,72,real?40.6:41.5,68.4);
    CGContextClosePath(c);tint(c,0x110f13);CGContextFillPath(c);
}
static void pounce(CGContextRef c,CGImageRef img,int role,bool real){
    resizeBar(c,role);
    if(role==Diagonal){
        if(real)lay(c,img,37,63,68,.451,.79,13.2);
        else lay(c,img,37,63,67,.43,.765,16.2);
    }else{
        if(real)lay(c,img,62,64,70,.423,.85,-59);
        else lay(c,img,61,65,73,.59,.81,-20);
    }
    // Both triangular heads stay in front of the cat at any zoom.
    CGPoint mid=artworkTip(CatToon+role,role);
    CGContextSaveGState(c);
    CGContextTranslateCTM(c,mid.x*100,mid.y*100);
    double rotation=role==Diagonal?M_PI_4:-M_PI_4;
    CGContextRotateCTM(c,rotation);
    CGRect heads[]={{{-49,-17},{21.5,34}},{{27.5,-17},{21.5,34}}};
    CGContextClipToRects(c,heads,2);
    CGContextRotateCTM(c,-rotation);
    CGContextTranslateCTM(c,-mid.x*100,-mid.y*100);
    resizeBar(c,role);
    CGContextRestoreGState(c);
}
static void snooze(CGContextRef c,CGImageRef img){
    const int colors[]={0xFF5860,0xFF982A,0xFFD437,0x60C362,0x29C8C0,0x3896F6,0x745DEA,0xC04FC0};
    tint(c,0x171623);
    CGContextFillEllipseInRect(c,CGRectMake(4,4,92,92));
    for(int i=0;i<8;i++){
        tint(c,colors[i]);
        CGContextMoveToPoint(c,50,50);
        CGContextAddArc(c,50,50,44,i*M_PI_4-.01,(i+1)*M_PI_4+.01,0);
        CGContextClosePath(c);CGContextFillPath(c);
    }
    tint(c,0x171623);CGContextFillEllipseInRect(c,CGRectMake(16,16,68,68));
    tint(c,0xFFEFCE);CGContextFillEllipseInRect(c,CGRectMake(18,18,64,64));
    lay(c,img,50,52,74.*CGImageGetHeight(img)/CGImageGetWidth(img),.5,.5,0);
}
// White keyline on the complete silhouette, including both ends of a resize
// bar. The dark inner edge keeps the white fur legible on light backgrounds.
static void rim(CGContextRef c,CGImageRef img,double r,int color){
    CGContextSaveGState(c);
    CGContextSetBlendMode(c,kCGBlendModeDestinationOver);
    tint(c,color);
    for(int i=0;i<32;i++){
        double a=i*M_PI/16;
        CGRect b=CGRectMake(r*cos(a),r*sin(a),100,100);
        CGContextSaveGState(c);CGContextClipToMask(c,b,img);
        CGContextFillRect(c,b);CGContextRestoreGState(c);
    }
    CGContextRestoreGState(c);
}
static void generate(int pose) {
    char in[128],out[128];
    snprintf(in,sizeof(in),"Art/Cats/%s.png",names[pose]);
    snprintf(out,sizeof(out),"Assets/%s.png",names[pose]);
    CGImageRef im=load(in);
    int role=(pose-CatToon)%CatPoseCount;
    bool photo=pose>=CatPhoto;
    CGContextRef g=canvas(600);
    CGContextScaleCTM(g,6,6);CGContextSaveGState(g);
    CGContextTranslateCTM(g,0,100);CGContextScaleCTM(g,1,-1);
    CGContextSetLineJoin(g,kCGLineJoinRound);CGContextSetLineCap(g,kCGLineCapRound);
    switch(role){
        case Arrow: arrow(g,im,photo); break;
        case Text: readText(g,im,photo); break;
        case Finger: highFive(g,im,photo); break;
        case CatSit: perched(g,im); break;
        case CatNap: case Busy: snooze(g,im); break;
        case Vertical: climbUp(g,im,photo);break;
        case Horizontal: across(g,im,photo);break;
        case Diagonal: case Mirror: pounce(g,im,role,photo);break;
    }
    CGImageRelease(im);
    CGContextRestoreGState(g);
    CGImageRef silhouette=CGBitmapContextCreateImage(g);

    rim(g,silhouette,2.0,0xFFFFFF);
    CGImageRelease(silhouette);
    CGImageRef shape=CGBitmapContextCreateImage(g);
    CGContextRelease(g);
    CGContextRef small=canvas(200);
    CGContextDrawImage(small,CGRectMake(0,0,200,200),shape);
    save(small,out);
    CGImageRelease(shape);CGContextRelease(small);
}
int main(void){
    for(int i=CatToon;i<ArtworkCount;i++)generate(i);
    return 0;
}

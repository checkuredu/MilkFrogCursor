// Compile seven additional two-character cursor designs. The pointer itself
// uses the original Together pose. All coordinates are top-left, in 100 pt.
#include "ArtIO.h"
#include "../Sources/Pointer.h"

static void place(CGContextRef g,int p,CGFloat x,CGFloat y,CGFloat w,CGFloat h,CGFloat angle,bool mirror){
    char name[128];
    snprintf(name,sizeof(name),"Assets/%s.png",names[p]);
    CGImageRef im=load(name);
    CGRect b=contentBounds(p);
    double scale=fmin(w/b.size.width,h/b.size.height);
    CGContextSaveGState(g);
    CGContextTranslateCTM(g,x,y);
    CGContextRotateCTM(g,angle*M_PI/180.);
    CGContextScaleCTM(g,mirror?-scale:scale,-scale);
    CGContextDrawImage(g,CGRectMake(-CGRectGetMidX(b),CGRectGetMidY(b)-CGImageGetHeight(im),
                                    CGImageGetWidth(im),CGImageGetHeight(im)),im);
    CGContextRestoreGState(g);
    CGImageRelease(im);
}

static void partners(CGContextRef g,int role){
    switch(role){
        case Text:
            // The I-beam separates the two readers. The baseline and cap
            // stay continuous behind them, and the centre is unobstructed.
            CGContextSaveGState(g); CGContextTranslateCTM(g,25,0); beam(g); CGContextRestoreGState(g);
            place(g,Dashu+Text,26.5,60,44,54,6,true);
            place(g,Meiji+Text,72.5,38,46,46,-8,false);
            break;
        case Busy:
            floatTube(g,false);
            place(g,Dashu+Busy,69,50,53,66,8,false);
            place(g,Meiji+Busy,32.5,56,51,57,-8,false);
            floatTube(g,true);
            break;
        case Horizontal:
            bar(g,Horizontal);
            place(g,Dashu+Horizontal,66,49,46,45,6,false);
            place(g,Meiji+Horizontal,31,54,52,36,0,false);
            break;
        case Finger: {
            place(g,Dashu+Finger,70,66,53,53,10,true);
            place(g,Meiji+Finger,33,45,57,55,-7,false);
            // Touch the candy at the end of the stick.
            CGPoint q=artworkTip(partnerPose(Finger),Finger);
            drawFlash(g,q.x*100,q.y*100,true);
            break;
        }
        case Vertical:
            bar(g,Vertical);
            place(g,Meiji+Vertical,55,53,80,80,-7,false);
            break;
        case Diagonal:
            bar(g,role);
            place(g,Dashu+Diagonal,66,64,41,40,28,false);
            place(g,Meiji+Diagonal,41,39,46,39,27,false);
            break;
        case Mirror:
            bar(g,role);
            place(g,Dashu+Mirror,31,64,41,44,-25,true);
            place(g,Meiji+Mirror,59,38,45,43,-30,true);
            break;
    }
}
int main(void){
    for(int role=Text;role<PoseCount;role++){
        CGContextRef g=canvas(600);
        CGContextScaleCTM(g,6,6);
        CGContextSaveGState(g);
        CGContextTranslateCTM(g,0,100);CGContextScaleCTM(g,1,-1);
        CGContextSetLineJoin(g,kCGLineJoinRound);CGContextSetLineCap(g,kCGLineCapRound);
        partners(g,role);
        CGContextRestoreGState(g);
        CGImageRef mask=CGBitmapContextCreateImage(g);
        CGContextSetBlendMode(g,kCGBlendModeDestinationOver);
        tint(g,0xFFFFFF);
        for(int i=0;i<24;i++){
            CGFloat a=i*M_PI/12;
            CGRect b=CGRectMake(1.85*cos(a),1.85*sin(a),100,100);
            CGContextSaveGState(g);CGContextClipToMask(g,b,mask);CGContextFillRect(g,b);CGContextRestoreGState(g);
        }
        CGImageRelease(mask);
        CGImageRef result=CGBitmapContextCreateImage(g);
        CGContextRelease(g);
        CGContextRef small=canvas(200);
        CGContextDrawImage(small,CGRectMake(0,0,200,200),result);
        char out[128];
        snprintf(out,sizeof(out),"Assets/%s.png",names[partnerPose(role)]);
        save(small,out);
        CGImageRelease(result);CGContextRelease(small);
    }
    return 0;
}

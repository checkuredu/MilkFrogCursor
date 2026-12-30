// Shared by the settings preview, pointer helper and icon builder. Each
// pose uses original artwork or static native paths. Its glyph and click point
// are selected by role, independently of the expression. No overlay window.
#pragma once
#include <CoreGraphics/CoreGraphics.h>
#include <math.h>
#include "Settings.h"
#include "Hotspots.h"


// 100 pt local coordinates with the origin at the top left. Each hotspot lies
// on the working part of the cursor, independent of the illustration bounds.
static const CGPoint tips[PoseCount] = {
    [Arrow]={5,5},[Text]={25,50},[Busy]={50,72},[Diagonal]={36,64},
    [Horizontal]={50,72},[Vertical]={27,50},[Mirror]={64,64}
};
static inline CGRect contentBounds(int p){
    // Bounds of visible content in the source PNGs. Layout always keeps the
    // original aspect ratio, including the differently sized ears and paws.
    static const CGRect bounds[Frog]={
        {{17,35},{212,170}}, {{37,77},{154,137}}, {{59,48},{146,149}}, {{20,78},{198,144}},
        {{33,73},{181,92}}, {{9,58},{224,166}}, {{39,41},{182,155}}, {{31,51},{168,142}},
        {{22,5},{197,234}}, {{26,5},{193,233}}, {{59,32},{176,183}}, {{60,34},{154,164}},
        {{34,46},{158,148}}, {{39,39},{157,164}}, {{11,5},{214,227}}, {{7,5},{228,229}},
        {{49,35},{147,180}}
    };
    return bounds[p];
}

// Action-specific placement. Faces are the original full PNGs. Fit the paw
// positions, outline and click geometry to the tool without stretching them.
static inline CGRect figure(int p,int role){
    static const CGRect boxes[PoseCount]={
        [Arrow]={{24,12},{73,84}}, [Text]={{25,8},{71,84}},
        [Busy]={{12,6},{76,82}}, [Diagonal]={{14,5},{83,79}},
        [Horizontal]={{10,5},{80,65}}, [Finger]={{13,14},{83,82}},
        [Vertical]={{26,8},{70,84}}, [Mirror]={{3,5},{83,79}}
    };
    CGRect box=boxes[role],c=contentBounds(p);
    if(role==Arrow){
        if(p==Meiji)box=CGRectMake(28,30,69,60);
        if(p==Dashu||p==Dashu+Text)box=CGRectMake(24.5,12.5,69,81);
        if(p==Pair)box=CGRectMake(23.5,10,73,86);
        if(p==Meiji+Busy)box=CGRectMake(29,20,68,73);
        if(p==Dashu+Busy)box=CGRectMake(27,7,69,87);
        if(p==Meiji+Horizontal)box=CGRectMake(23,41,74,45);
    }
    if(role==Horizontal && p==Meiji+Horizontal)box=CGRectMake(12,5,76,65);
    if(role==Text && p==Meiji+Vertical)box=CGRectMake(18,20,78,67);
    if(role==Text && p==Meiji+Finger)box=CGRectMake(19,10,77,80);
    if(role==Vertical && p==Meiji+Finger)box=CGRectMake(21,10,75,80);
    if(role==Vertical && p==Meiji+Vertical)box=CGRectMake(12,22,84,70);
    if(role==Vertical && p==Dashu+Vertical)box=CGRectMake(25,11,72,80);
    if((role==Text || role==Vertical) && p==Dashu+Text)box=CGRectMake(role==Text?19:21,10.5,69,79);
    if(role==Text && p==Meiji+Text)box=CGRectMake(21.5,14.5,73,71);
    if(role==Finger){
        if(p==Meiji+Finger)box=CGRectMake(14,18,82,76);
        if(p==Dashu+Finger)box=CGRectMake(8,14,87,82);
        if(p==Meiji+Arrow)box=CGRectMake(18,9,79,84);
    }
    CGFloat k=fmin(box.size.width/c.size.width,box.size.height/c.size.height);
    CGFloat w=k*c.size.width,h=k*c.size.height;
    CGFloat x=CGRectGetMidX(box)-w/2,y=CGRectGetMidY(box)-h/2;
    if(role==Horizontal)y=(p==Dashu+Horizontal?74:p==Meiji+Horizontal?69:70)-h;
    if(role==Busy)y=89-h;
    if(role==Diagonal||role==Mirror)y=box.origin.y+(box.size.height-h)*.46;
    return CGRectMake(x,y,w,h);
}
// The little flash sits at the existing prop, salute or paw. The same
// coordinates are used in the drawing code and both registered scales.
static inline CGPoint contact(int p) {
    static const CGPoint spot[Frog]={
        {.022,.685},{.055,.408},{.965,.284},{.082,.176},
        {.063,.711},{.047,.235},{.082,.134},{.923,.174},
        {.088,.762},{.135,.767},{.070,.310},{.172,.794},
        {.315,.896},{.200,.160},{.115,.116},{.097,.104},
        {.100,.763}
    };
    CGRect f=figure(p,Finger);CGPoint u=spot[p];
    return CGPointMake(fmax(18,fmin(82,round(f.origin.x+f.size.width*u.x))),
                       fmax(16,fmin(84,round(f.origin.y+f.size.height*u.y))));
}
static inline CGPoint artworkTip(int pose,int role){
    // Partner designs have built-in handles. Always follow the design when remapped.
    if(isPartner(pose)){
        static const CGPoint pairTips[PoseCount]={
            [Arrow]={.05,.05}, [Text]={.50,.50}, [Busy]={.50,.72},
            [Diagonal]={.36,.64}, [Horizontal]={.50,.72}, [Finger]={.18,.24},
            [Vertical]={.27,.50}, [Mirror]={.64,.64}
        };
        return pairTips[pose==Pair?Arrow:pose-PartnerText+1];
    }
    // Cats are complete cursors. Swapping a tile must move its hotspot with it.
    if(pose>=CatToon && pose<PartnerText){
        static const CGPoint catTips[CatPoseCount]={
            [Arrow]={.05,.05},[Text]={.22,.50},[Busy]={.50,.50},
            [Diagonal]={.37,.63},[Horizontal]={.50,.74},
            [Vertical]={.23,.50},[Mirror]={.63,.63},[CatSit]={.05,.05},[CatNap]={.5,.5}
        };
        int cat=(pose-CatToon)%CatPoseCount;
        if(cat==Finger)return pose<CatPhoto?CGPointMake(.18,.275):CGPointMake(.18,.205);
        return catTips[cat];
    }
    if(pose==Frog+Mirror)return CGPointMake(1-hotspots[Diagonal].x,hotspots[Diagonal].y);
    if(pose>=Frog&&pose<CatToon)return hotspots[pose-Frog];
    CGPoint z=role==Finger?contact(pose):tips[role];
    return CGPointMake(z.x/100.,z.y/100.);
}
static inline CGRect sourceRect(CGImageRef im,int p,int role) {
    CGRect c=contentBounds(p),f=figure(p,role);
    CGFloat k=f.size.width/c.size.width;
    return CGRectMake(f.origin.x-k*c.origin.x,f.origin.y-k*c.origin.y,
        k*CGImageGetWidth(im),k*CGImageGetHeight(im));
}
static inline void artLayer(CGContextRef g,CGImageRef im,int p,int role) {
    CGRect r=sourceRect(im,p,role);
    CGContextSaveGState(g);
    double tilt=0;
    if(role==Arrow){
        if(p==Dashu)tilt=8;
        if(p==Dashu+Text)tilt=10;
        if(p==Pair)tilt=5;
    }else if((role==Text||role==Vertical)&&p==Dashu+Text)tilt=6;
    if(tilt!=0){
        CGRect f=figure(p,role);
        CGContextTranslateCTM(g,CGRectGetMidX(f),CGRectGetMidY(f));
        CGContextRotateCTM(g,tilt*M_PI/180.);
        CGContextTranslateCTM(g,-CGRectGetMidX(f),-CGRectGetMidY(f));
    }
    CGContextTranslateCTM(g,r.origin.x,CGRectGetMaxY(r));
    CGContextScaleCTM(g,1,-1);
    CGRect local=CGRectMake(0,0,r.size.width,r.size.height);
    CGContextDrawImage(g,local,im);
    CGContextRestoreGState(g);
}
static inline void pointerPath(CGContextRef g,const CGPoint *pts,int n){
    CGContextBeginPath(g); CGContextAddLines(g,pts,n); CGContextClosePath(g);
}
static inline void darkFigure(CGContextRef g,const CGPoint *pts,int n) {
    pointerPath(g,pts,n);
    CGContextSetRGBFillColor(g,.066,.061,.075,1);
    CGContextSetRGBStrokeColor(g,1,1,1,1);
    CGContextSetLineWidth(g,3.2);
    CGContextDrawPath(g,kCGPathFillStroke);
    pointerPath(g,pts,n);CGContextFillPath(g);
}

#include "Grips.h"
static inline CGImageRef pointerArtwork(CGImageRef im,int p,int role,size_t side) {
    if(!im||p<0||p>=Frog||role<0||role>=PoseCount||side<1)return NULL;
    CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef g=CGBitmapContextCreate(NULL,side,side,8,4*side,space,kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);
    CGColorSpaceRelease(space);
    if(!g)return NULL;
    CGContextSetInterpolationQuality(g,kCGInterpolationHigh);
    CGContextTranslateCTM(g,0,side);CGContextScaleCTM(g,side/100.,-((CGFloat)side/100.));
    CGContextSetLineJoin(g,kCGLineJoinRound);CGContextSetLineCap(g,kCGLineCapRound);
    if(p==Pair)role=Arrow;
    switch(role) {
        case Arrow: carryPointer(g,im,p); break;
        case Text: case Vertical: climb(g,im,p,role); break;
        case Finger: touchLink(g,im,p); break;
        case Busy: swim(g,im,p); break;
        default: pull(g,im,p,role); break;
    }
    // A single outside rim around the whole interaction. Render behind the
    // ink so the paw and the shaft share one silhouette on dark desktops.
    CGImageRef shape=CGBitmapContextCreateImage(g);
    CGContextTranslateCTM(g,0,100);CGContextScaleCTM(g,1,-1);
    CGContextSetBlendMode(g,kCGBlendModeDestinationOver);
    CGContextSetRGBFillColor(g,1,1,1,1);
    for(int j=0;j<10;j++){
        double a=j*M_PI/5;
        CGRect r=CGRectMake(1.85*cos(a),1.85*sin(a),100,100);
        CGContextSaveGState(g);
        CGContextClipToMask(g,r,shape);CGContextFillRect(g,r);
        CGContextRestoreGState(g);
    }
    CGImageRelease(shape);
    CGImageRef out=CGBitmapContextCreateImage(g);
    CGContextRelease(g);return out;
}

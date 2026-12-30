#pragma once
// Pose-specific native cursor symbols. All limbs, even at the contact
// points, belong to the source character. No additional limbs or fingers.
static inline void tint(CGContextRef g,int rgb){
    double r=((rgb>>16)&255)/255.,a=((rgb>>8)&255)/255.,b=(rgb&255)/255.;
    CGContextSetRGBStrokeColor(g,r,a,b,1);CGContextSetRGBFillColor(g,r,a,b,1);
}
static inline void carryPointer(CGContextRef g,CGImageRef im,int p){
    // Each coordinate is on the original pose. The stem passes UNDER
    // that part of the outline while the arrowhead remains free.
    static const CGPoint anchors[Frog]={
        {32,73},{33,69},{39,75},{40,73},{35,76},{33,67},{35,60},{36,71},
        {41.3,81},{38,77},{38,76},{46,77},{43,74},{38,68},{41,78},{36,76},
        {37.2,77}
    };
    CGPoint at=anchors[p];
    const double slope=(at.x-9)/(at.y-5);
    double end=fmin(93,at.y+16);
    double midX=5+slope*44;
    double outerX=fmin(p==Pair?36:39,midX+16);
    double leftX=fmax(5,midX-21);
    double x1=5+(end-5)*slope;
    CGPoint arrow[]={{5,5},{leftX,61},{5+46*slope-6.2,51},
        {x1-6.2,end},{x1+6.2,end-5.4},{5+38*slope+6.2,43},{outerX,43}};
    darkFigure(g,arrow,7);
    artLayer(g,im,p,Arrow);
    if(p==Dashu || p==Dashu+Text || p==Pair){
        // Put the upper part of the arrow in front of the cheek while
        // the dangling forepaw stays in front of the handle.
        CGContextSaveGState(g);
        CGContextClipToRect(g,CGRectMake(0,0,100,48));
        darkFigure(g,arrow,7);
        CGContextRestoreGState(g);
    }
}
static inline void beam(CGContextRef g) {
    CGContextSaveGState(g);CGContextTranslateCTM(g,tips[Text].x-25,0);
    CGPoint path[]={{9,5},{19,5},{25,9},{31,5},{41,5},{41,12},{33,12},{29,16},
      {29,84},{33,88},{41,88},{41,95},{31,95},{25,91},{19,95},{9,95},
      {9,88},{17,88},{21,84},{21,16},{17,12},{9,12}};
    darkFigure(g,path,22);CGContextRestoreGState(g);
}
static inline void bar(CGContextRef g,int role) {
    double angle=role==Vertical?M_PI_2:role==Diagonal?M_PI_4:role==Mirror?-M_PI_4:0;
    double d=44.5,t=d-17;
    CGContextSaveGState(g);CGContextTranslateCTM(g,tips[role].x,tips[role].y);
    CGContextRotateCTM(g,angle);
    CGPoint path[]={{-d,0},{-t,-14},{-t,-5},{t,-5},{t,-14},
        {d,0},{t,14},{t,5},{-t,5},{-t,14}};
    darkFigure(g,path,10);
    CGContextRestoreGState(g);
}
static inline void climb(CGContextRef g,CGImageRef im,int p,int role) {
    if(role==Text)beam(g);else bar(g,role);
    artLayer(g,im,p,role);
}
static inline void pull(CGContextRef g,CGImageRef im,int p,int role) {
    bar(g,role);
    if(role==Horizontal){artLayer(g,im,p,role);return;}
    // Lean onto the sloping shaft. The extreme point of the original
    // silhouette in each direction sets the contact with the slope.
    // Each entry is the centre in cursor space, width and angle in degrees.
    typedef struct {double x,y,width,angle;} Lean;
    static const Lean lean[Frog][2]={
        {{58.38,39.75,77.98,22}, {43.12,36.41,77.82,-20}},  // MeijiArrow
        {{62.10,37.84,70.10,14}, {39.26,33.37,68.14,-9}},  // MeijiText
        {{59.26,38.07,66.65,10}, {36.60,39.04,65.77,-15}},  // MeijiBusy
        {{54.09,40.36,71.18,19}, {46.10,39.00,69.63,-21}},  // MeijiDown
        {{56.29,34.92,92.86,27}, {47.58,35.90,98.03,-28}},  // MeijiHorizontal
        {{55.11,36.10,84.01,15}, {41.64,33.35,72.85,-14}},  // MeijiLink
        {{61.89,44.13,71.12,24}, {42.69,30.42,69.56,-15}},  // MeijiVertical
        {{55.16,33.28,69.17,21}, {37.37,42.45,68.35,-29}},  // MeijiUp
        {{59.71,41.56,59.24,19}, {35.15,44.51,62.35,-19}},  // DashuArrow
        {{64.40,43.57,59.76,21}, {39.74,42.39,57.92,-17}},  // DashuText
        {{60.78,37.58,64.50,9}, {42.94,42.12,68.16,-15}},  // DashuBusy
        {{60.71,44.34,70.11,13}, {38.14,42.95,67.87,-17}},  // DashuDown
        {{57.53,41.72,79.22,13}, {42.46,35.09,68.63,-23}},  // DashuHorizontal
        {{61.51,41.58,66.46,17}, {35.44,38.34,61.01,-12}},  // DashuLink
        {{62.23,40.00,64.73,17}, {39.21,39.41,61.12,-15}},  // DashuVertical
        {{58.27,42.92,67.32,11}, {45.22,38.34,68.19,-17}},  // DashuUp
        {{66.41,40.64,55.35,17}, {35.01,39.77,55.26,-17}},  // Together
    };
    Lean a=lean[p][role==Mirror];
    CGRect f=figure(p,role);
    double k=a.width/f.size.width;
    CGContextSaveGState(g);
    CGContextTranslateCTM(g,a.x,a.y);
    CGContextRotateCTM(g,a.angle*M_PI/180.);
    CGContextScaleCTM(g,k,k);
    CGContextTranslateCTM(g,-CGRectGetMidX(f),-CGRectGetMidY(f));
    artLayer(g,im,p,role);
    CGContextRestoreGState(g);
}
static inline void floatTube(CGContextRef g,bool front) {
    // Draw opposite halves separately to put the character inside the rim.
    const int colors[]={0x208af9,0x1dc5c2,0xffbf31,0xff6a64,0xc04ce2,0x6354e9};
    double x=tips[Busy].x,y=tips[Busy].y,rx=36.5,ry=14.5;
    for(int outline=1;outline>=0;outline--){
        for(int i=front?0:3;i<(front?3:6);i++){
            tint(g,outline?0x412f62:colors[i]);CGContextSetLineWidth(g,outline?15.5:11.5);
            CGContextSetLineCap(g,kCGLineCapButt);
            for(int j=0;j<=16;j++){
                double a=M_PI*(i+(j-.23)/15.62)/3.;
                double px=x+rx*cos(a),py=y+ry*sin(a);
                if(!j)CGContextMoveToPoint(g,px,py);else CGContextAddLineToPoint(g,px,py);
            }
            CGContextStrokePath(g);
        }
    }
    CGContextSetLineCap(g,kCGLineCapRound);
    if(front){
        CGContextSetRGBStrokeColor(g,1,1,1,.74);CGContextSetLineWidth(g,1.9);
        CGContextMoveToPoint(g,38,82.7);CGContextAddQuadCurveToPoint(g,43,83.7,51,83.7);CGContextStrokePath(g);
        CGContextMoveToPoint(g,56,83.6);CGContextAddLineToPoint(g,57.7,83.4);CGContextStrokePath(g);
    }
}
static inline void swim(CGContextRef g,CGImageRef im,int p) {
    // The front lip of the tyre hides the feet. The original paws are
    // visible above it, including the one Meiji throws into the air.
    floatTube(g,false);artLayer(g,im,p,Busy);floatTube(g,true);
}
static inline void drawFlash(CGContextRef g,CGFloat x,CGFloat y,bool pink){
    CGPoint q=CGPointMake(x,y);
    CGContextSaveGState(g);
    CGContextTranslateCTM(g,q.x,q.y);
    if(q.x>50)CGContextScaleCTM(g,-1,1);
    CGContextMoveToPoint(g,0,-10.5);
    CGContextAddCurveToPoint(g,1.8,-3.2,2.8,-2.4,9.2,0);
    CGContextAddCurveToPoint(g,2.8,1.7,1.7,3.3,0,10.5);
    CGContextAddCurveToPoint(g,-2,3.2,-3.2,1.5,-9.2,0);
    CGContextAddCurveToPoint(g,-3.2,-1.8,-1.8,-3.3,0,-10.5);
    CGContextClosePath(g);
    tint(g,0xffcc39);
    CGContextSetRGBStrokeColor(g,.105,.055,.025,1);
    CGContextSetLineWidth(g,2.15);
    CGContextDrawPath(g,kCGPathFillStroke);
    CGContextSetLineWidth(g,2.65);
    tint(g,pink?0xff5259:0xef8317);
    CGContextMoveToPoint(g,-7,-8.5);CGContextAddLineToPoint(g,-10,-11.8);
    CGContextMoveToPoint(g,-11,-5);CGContextAddLineToPoint(g,-13.0,-5.5);
    CGContextStrokePath(g);
    CGContextRestoreGState(g);
}
static inline void touchLink(CGContextRef g,CGImageRef im,int p){
    artLayer(g,im,p,Finger);
    CGPoint q=contact(p);
    drawFlash(g,q.x,q.y,p<Dashu);
}

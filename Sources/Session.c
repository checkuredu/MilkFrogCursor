// This short-lived process owns the in-memory backups. It blocks on a pipe
// whenever the menu is idle. Closing the pipe also handles an unexpected end
// of the menu process. Nothing is installed, and no input events are read.
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <dlfcn.h>
#include <math.h>
#include <signal.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "Settings.h"
#ifdef TRACE_SESSION
#define trace(...) fprintf(stderr,__VA_ARGS__)
#else
#define trace(...) ((void)0)
#endif

typedef struct {
    CGSize size;
    CGPoint hot;
    size_t frames;
    double seconds;
    CFArrayRef images;
} Cursor;
typedef struct {
    const char *key;
    int pose;
    Cursor saved;
    Cursor installed;
} Slot;

// Only change these registered shapes. Leave selection tools, drag badges,
// custom app cursors and the animated system beach ball alone.
#define SLOT(index, kind) {"com.apple.cursor." #index, kind, {0}, {0}}
static Slot slots[] = {
    {"com.apple.coregraphics.Arrow", Arrow, {0}, {0}},
    {"com.apple.coregraphics.IBeam", Text, {0}, {0}},
    SLOT(13, Finger), SLOT(4, Busy),
    SLOT(19, Horizontal), SLOT(23, Vertical),
    SLOT(28, Horizontal), SLOT(32, Vertical),
    SLOT(34, Diagonal), SLOT(30, Mirror),
    SLOT(27, Horizontal), SLOT(38, Horizontal),
    SLOT(31, Vertical), SLOT(36, Vertical),
    SLOT(33, Diagonal), SLOT(35, Diagonal),
    SLOT(29, Mirror), SLOT(37, Mirror),
    SLOT(17, Horizontal), SLOT(18, Horizontal),
    SLOT(21, Vertical), SLOT(22, Vertical)
};
#define COUNT (sizeof(slots)/sizeof(slots[0]))
static int cid;
static CGError (*readShape)(int, const char *, CGSize *, CGPoint *, size_t *, double *, CFArrayRef *);
static CGError (*writeShape)(int, const char *, bool, bool, CGSize, CGPoint, size_t, double, CFArrayRef, int *);
static bool connectToDisplay(void) {
    // Private, optional symbols. Decline to apply if an OS version lacks them.
    int (*mainID)(void) = dlsym(RTLD_DEFAULT, "CGSMainConnectionID");
    readShape = dlsym(RTLD_DEFAULT, "CGSCopyRegisteredCursorImages");
    writeShape = dlsym(RTLD_DEFAULT, "CGSRegisterCursorWithImages");
    if(!mainID || !readShape || !writeShape || !(cid = mainID())) return false;
    // Tahoe has a second pair of named cursor identifiers. The old two
    // still report success on this OS even when the actual artwork is unchanged.
    const char *(*nameFor)(int) = dlsym(RTLD_DEFAULT, "CGSCursorNameForSystemCursor");
    if (nameFor) {
        const char *arrow = nameFor(100);
        if (arrow && !strcmp(arrow, "com.apple.coregraphics.ArrowS"))
            slots[0].key="com.apple.coregraphics.ArrowS";
        const char *text = nameFor(101);
        if (text && !strcmp(text, "com.apple.coregraphics.IBeamS"))
            slots[1].key="com.apple.coregraphics.IBeamS";
    }
    return true;
}

static void discard(Cursor *c) {
    if (c->images) CFRelease(c->images);
    *c = (Cursor){0};
}
static bool readCurrent(const char *key, Cursor *out) {
    Cursor c = {0};
    int err = readShape(cid, key, &c.size, &c.hot, &c.frames, &c.seconds, &c.images);
    if (err != kCGErrorSuccess) { trace("read %s: %d\n",key,err); return false; }
    if (!c.images || !CFArrayGetCount(c.images) || !(c.size.width > 0) || !(c.size.height > 0) || c.frames < 1) {
        discard(&c);
        return false;
    }
    *out = c;
    return true;
}
static bool publish(const char *key, const Cursor *c) {
    int seed = 0;
    int err = writeShape(cid, key, true, false, c->size, c->hot, c->frames, c->seconds, c->images, &seed);
    if(err)trace("publish %s: %d\n",key,err);
    return err == kCGErrorSuccess;
}
static bool sameShape(const Cursor *a, const Cursor *b) {
    return a->images && b->images && a->frames == b->frames &&
           CGSizeEqualToSize(a->size,b->size) && CGPointEqualToPoint(a->hot,b->hot);
}
// Compare rendered pixels at the smallest scale. This also works when
// WindowServer changes the provider's pixel packing or row alignment.
static CFDataRef pixels(CGImageRef image) {
    size_t w=CGImageGetWidth(image), h=CGImageGetHeight(image);
    if (w == 0 || h == 0 || w > 1024 || h > 1024) return NULL;
    CGColorSpaceRef srgb = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef g = CGBitmapContextCreate(NULL, w, h, 8, w*4, srgb, kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);
    CGColorSpaceRelease(srgb);
    if (!g) return NULL;
    CGContextSetBlendMode(g, kCGBlendModeCopy);
    CGContextDrawImage(g, CGRectMake(0,0,w,h), image);
    CFDataRef data = CFDataCreate(NULL, CGBitmapContextGetData(g), w*h*4);
    CGContextRelease(g);
    return data;
}
static bool sameImage(const Cursor *a, const Cursor *b) {
    if (!sameShape(a,b)) return false;
    CFDataRef x=pixels((CGImageRef)CFArrayGetValueAtIndex(a->images,0));
    CFDataRef y=pixels((CGImageRef)CFArrayGetValueAtIndex(b->images,0));
    bool same=x && y && CFEqual(x,y);
    if (x) CFRelease(x);
    if (y) CFRelease(y);
    return same;
}

#ifndef UNIT_TEST
// When the mouse is stationary, changing a named cursor alone doesn't
// always redisplay it. Reselect it only if both the pixels and click point
// match a shape we are about to change and no other app has changed it since.
extern CGImageRef copyVisibleArtwork(CGSize *size, CGPoint *hot);
static int (*currentSeed)(void);
static int (*setProperty)(int,int,CFStringRef,CFTypeRef);
static int (*selectShape)(int,const char *,int *);
static Cursor visible;
static int seedAtStart;
static const char *activeKey;
static void beginChange(void) {
    activeKey=NULL;
    currentSeed=dlsym(RTLD_DEFAULT,"CGSCurrentCursorSeed");
    setProperty=dlsym(RTLD_DEFAULT,"CGSSetConnectionProperty");
    selectShape=dlsym(RTLD_DEFAULT,"CGSSetRegisteredCursor");
    if(!currentSeed || !setProperty || !selectShape || !CGCursorIsVisible()) return;
    seedAtStart=currentSeed();
    CGImageRef bitmap=copyVisibleArtwork(&visible.size,&visible.hot);
    if (!bitmap) return;
    visible.frames=1;
    visible.images=CFArrayCreate(NULL,(const void **)&bitmap,1,&kCFTypeArrayCallBacks);
    trace("display %gx%g @ %g,%g pixels %zux%zu\n",visible.size.width,visible.size.height,
          visible.hot.x,visible.hot.y,CGImageGetWidth(bitmap),CGImageGetHeight(bitmap));
    CGImageRelease(bitmap);
}
static void matchActive(const Slot *s,const Cursor *c) {
    if (activeKey || !sameShape(&visible,c)) return;
    CGImageRef current=(CGImageRef)CFArrayGetValueAtIndex(visible.images,0);
    for(CFIndex i=0;i<CFArrayGetCount(c->images);i++) {
        CGImageRef rep=(CGImageRef)CFArrayGetValueAtIndex(c->images,i);
        if(CGImageGetWidth(rep)!=CGImageGetWidth(current) ||
           CGImageGetHeight(rep)!=CGImageGetHeight(current))continue;
        CFDataRef a=pixels(current), b=pixels(rep);
        if(a && b && CFEqual(a,b)) activeKey=s->key;
        trace("candidate %s, rep %ld, match %d\n",s->key,i,activeKey!=NULL);
        if(a) CFRelease(a);
        if(b) CFRelease(b);
        break;
    }
}
static void endChange(void) {
    discard(&visible);
    if (!activeKey || seedAtStart!=currentSeed() || !CGCursorIsVisible()) return;
    if (setProperty(cid,cid,CFSTR("SetsCursorInBackground"),kCFBooleanTrue)==0) {
        int token=0;
        if (seedAtStart==currentSeed()) selectShape(cid,activeKey,&token);
        setProperty(cid,cid,CFSTR("SetsCursorInBackground"),kCFBooleanFalse);
        trace("refreshed %s\n",activeKey);
    }
}
#else
#define matchActive(s,c) ((void)0)
#endif

#include "Pointer.h"

static CGImageRef render(CGImageRef image, size_t side, bool flip) {
    CGColorSpaceRef color=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGContextRef ctx=CGBitmapContextCreate(NULL, side, side, 8, side*4, color, kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little);
    CGColorSpaceRelease(color);
    if (!ctx) return NULL;
    if (flip) {
        CGContextTranslateCTM(ctx,side,0);
        CGContextScaleCTM(ctx,-1,1);
    }
    CGContextSetBlendMode(ctx,kCGBlendModeCopy);
    CGContextSetInterpolationQuality(ctx,kCGInterpolationHigh);
    CGContextDrawImage(ctx, CGRectMake(0,0,side,side), image);
    CGImageRef out=CGBitmapContextCreateImage(ctx);
    CGContextRelease(ctx);
    return out;
}
static bool makeArtwork(const char *dir,const char *imports,int role,Assignment selection,Cursor *out) {
    int pose=selection.pose, length=selection.points;
    bool custom = pose == Imported;
    if(!custom && (pose<0 || pose>=ArtworkCount))return false;
    int tile = pose;

    bool flip=pose==Frog+Mirror;
    char path[4096];
    int n=custom ? snprintf(path,sizeof(path),"%s/role-%d.png",imports,selection.bank*PoseCount+role)
                 : snprintf(path,sizeof(path),"%s/%s.png",dir,names[tile]);
    if (n<1 || (size_t)n>=sizeof(path)) return false;
    CFURLRef url=CFURLCreateFromFileSystemRepresentation(NULL,(const UInt8 *)path,n,false);
    if(!url) return false;
    CGImageSourceRef src=CGImageSourceCreateWithURL(url,NULL);
    CFRelease(url);
    if(!src) return false;
    CGImageRef composition=CGImageSourceCreateImageAtIndex(src,0,NULL);
    CFRelease(src);
    if(!composition) return false;
    // Only the two mice need a role-specific symbol composed at runtime.
    if(!custom && pose<Frog){
        CGImageRef base=composition;
        composition=pointerArtwork(base,tile,role,200);
        CGImageRelease(base);
        if(!composition) return false;
    }
    CGImageRef reps[2]={render(composition,length,flip),render(composition,length*2,flip)};
    CGImageRelease(composition);
    if(reps[0] && reps[1]){
        double x=custom?selection.x/200.:artworkTip(tile,role).x;
        double y=custom?selection.y/200.:artworkTip(tile,role).y;
        out->hot=CGPointMake(fmin(length-1,round(length*x)),fmin(length-1,round(length*y)));
        out->size=CGSizeMake(length,length);
        out->frames=1;
        out->seconds=0;
        out->images=CFArrayCreate(NULL,(const void **)reps,2,&kCFTypeArrayCallBacks);
    }
    if(reps[0]) CGImageRelease(reps[0]);
    if(reps[1]) CGImageRelease(reps[1]);
    return out->images != NULL;
}

static bool restoreOne(Slot *s) {
    if (!s->saved.images) return true;
    Cursor now={0};
    if (readCurrent(s->key,&now)) {
        // Respect another theme or a system reset that took over while running.
        bool replaced=s->installed.images && !sameImage(&now,&s->installed);
        if (!replaced) matchActive(s,&now);
        discard(&now);
        if (replaced) {
            discard(&s->saved);
            discard(&s->installed);
            return true;
        }
    }
    if (!publish(s->key,&s->saved)) return false;
    bool ok=readCurrent(s->key,&now) && sameShape(&now,&s->saved);
    discard(&now);
    if(ok) {
        discard(&s->saved);
        discard(&s->installed);
    }
    return ok;
}
static bool restoreAll(void) {
    bool success=true;
    for(size_t i=0;i<COUNT;++i) if(!restoreOne(&slots[i])) success=false;
    return success;
}

static bool put(Slot *s, const Cursor *art) {
    Cursor before={0};
    if(!readCurrent(s->key,&before)) return false;
    if (before.frames>24) { discard(&before); return false; }
    bool ours=s->installed.images && sameImage(&before,&s->installed);
    if (ours && sameImage(art,&before)) {discard(&before); return true;}
    matchActive(s,&before);
    // Only retain recoverable originals; never clear the global cursor table.
    if (!ours) {
        discard(&s->saved);
        discard(&s->installed);
        s->saved=before;
    } else discard(&before);
    if(!publish(s->key,art)){
        if(!ours) discard(&s->saved);
        return false;
    }
    discard(&s->installed);
    if(readCurrent(s->key,&s->installed) && sameShape(art,&s->installed)) return true;
    trace("unexpected %s: %gx%g (%g %g) %zu\n",s->key,s->installed.size.width,s->installed.size.height,s->installed.hot.x,s->installed.hot.y,s->installed.frames);
    restoreOne(s);
    return false;
}

// During a slider drag only redraw roles whose size or illustration changed.
static CursorPlan previous;
static unsigned char applyPlan(const char *dir, const char *imports,const CursorPlan *plan) {
    Cursor set[PoseCount]={0};
    bool change[PoseCount]={0};
    unsigned char result=Okay;
    bool clearBackup=false;
    for (int i=0;i<PoseCount;i++){
        Assignment a=plan->role[i];
        if(a.points<MinPoints || a.points>MaxPoints || a.pose>Imported || a.bank>=ProfileCount || a.x>199 || a.y>199) {
            result=CannotApply; goto done;
        }
        change[i]=plan->action==Apply || !previous.action ||
                  memcmp(&a,&previous.role[i],sizeof(a))!=0;
        if(!change[i] || a.pose==SystemShape) continue;
        if(!makeArtwork(dir,imports,i,a,&set[i])) { result=CannotApply; goto done; }
    }
    for (size_t i=0;i<COUNT;i++) {
        Slot *slot=&slots[i];
        int role=slot->pose;
        if(!change[role]) continue;
        if (plan->role[role].pose==SystemShape) {
            if(!restoreOne(slot)) result=CannotRestore;
        } else if(!put(slot,&set[role]) && i==0) {
            result=CannotApply; clearBackup=true; break;
        }
    }
done:
    for(int i=0;i<PoseCount;i++) discard(&set[i]);
    if(result==Okay) previous=*plan;
    else {previous.action=0; if(clearBackup) restoreAll();}
    return result;
}
#ifndef UNIT_TEST
static volatile sig_atomic_t ending;
static void finish(int signalNumber) {
    (void) signalNumber;
    if(!ending) {ending=1; close(STDIN_FILENO);}
}
static bool readPlan(CursorPlan *plan) {
    size_t got=0;
    while(got<sizeof(*plan) && !ending) {
        ssize_t n=read(STDIN_FILENO,((uint8_t*)plan)+got,sizeof(*plan)-got);
        if(n<0 && errno==EINTR) continue;
        if(n<=0) return false;
        got+=n;
    }
    return got==sizeof(*plan);
}
int main(int argc, char **argv) {
    if(argc!=3 || !argv[1][0]) return 2;
    signal(SIGPIPE,SIG_IGN);
    struct sigaction action={0};
    action.sa_handler=finish;
    sigfillset(&action.sa_mask);
    sigaction(SIGHUP,&action,NULL);
    sigaction(SIGTERM,&action,NULL);
    sigaction(SIGINT,&action,NULL);
    bool supported=connectToDisplay();
    CursorPlan plan={0};
    while(!ending && readPlan(&plan) && plan.action!=Stop) {
        unsigned char state=Unsupported;
        if(supported) beginChange();
        if (plan.action==Restore) {
            state=restoreAll()?Okay:CannotRestore;
            previous.action=0;
        } else if(supported && (plan.action==Apply || plan.action==Edit))
            state=applyPlan(argv[1],argv[2],&plan);
        if(supported) endChange();
        if(write(STDOUT_FILENO,&state,1)!=1) break;
    }
    for(int n=0;n<3;n++){
        if(supported) beginChange();
        bool restored=restoreAll();
        if(supported) endChange();
        if(restored) return 0;
        usleep(65000);
    }
    return CannotRestore;
}
#endif

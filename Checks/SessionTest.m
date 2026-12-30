#import <Cocoa/Cocoa.h>
#define UNIT_TEST 1
#include "../Sources/Session.c"
static Cursor original[COUNT];
static BOOL matchesPlan(const char *path,const char *imports, const CursorPlan *plan) {
    int n=0,total=0;
    Cursor art[PoseCount]={0};
    for(int r=0;r<PoseCount;r++)
        if(plan && plan->role[r].pose!=SystemShape && !makeArtwork(path,imports,r,plan->role[r],&art[r]))return NO;
    for(int i=0;i<COUNT;i++){
        if(!original[i].images || original[i].frames>24)continue;
        int role=slots[i].pose;
        Cursor *expected=(!plan || plan->role[role].pose==SystemShape)?&original[i]:&art[role];
        Cursor current={0};
        total++;
        BOOL equal=readCurrent(slots[i].key,&current) && sameImage(&current,expected)
            && CFArrayGetCount(current.images)==CFArrayGetCount(expected->images);
        if (equal)n++;
        else printf("  %s expected %.0f (%.0f,%.0f) got %.0f (%.0f,%.0f)\n",slots[i].key,expected->size.width,expected->hot.x,expected->hot.y,current.size.width,current.hot.x,current.hot.y);
        discard(&current);
    }
    for(int i=0;i<PoseCount;i++)discard(&art[i]);
    printf("%d/%d verified\n",n,total);return n==total && total>0;
}
int main(int argc, char **argv){ @autoreleasepool {
    if(argc!=4)return 2;
    signal(SIGPIPE,SIG_IGN);
    [NSApplication.sharedApplication setActivationPolicy:NSApplicationActivationPolicyProhibited];
    if([NSRunningApplication runningApplicationsWithBundleIdentifier:@"local.zhuazhua.cursor"].count || [NSRunningApplication runningApplicationsWithBundleIdentifier:@"io.github.checkuredu.MilkFrogCursor"].count || [NSRunningApplication runningApplicationsWithBundleIdentifier:@"local.frogcursor.yellow"].count)return 3;
    if(!connectToDisplay())return 4;
    for(int i=0;i<COUNT;i++)readCurrent(slots[i].key,&original[i]);
    NSTask *child=[NSTask new];
    child.executableURL=[NSURL fileURLWithPath:@(argv[1])];
    child.arguments=@[@(argv[2]),@(argv[3])];
    NSPipe *input=[NSPipe pipe], *output=[NSPipe pipe];
    child.standardInput=input;child.standardOutput=output;
    NSError *error=nil;
    if(![child launchAndReturnError:&error]){NSLog(@"%@",error);return 5;}
    int inFD=input.fileHandleForWriting.fileDescriptor,outFD=output.fileHandleForReading.fileDescriptor;
    BOOL (^verify)(CursorPlan,const char*)=^BOOL(CursorPlan plan,const char *caption){
        printf("%s: ",caption);
        unsigned char status=0;
        if(write(inFD,&plan,sizeof(plan))!=sizeof(plan) || read(outFD,&status,1)!=1 || status!=Okay){
            printf("command error %d\n",status);return NO;
        }
        return matchesPlan(argv[2],argv[3],plan.action==Restore?NULL:&plan);
    };
    CursorPlan test=standardPlan(StandardPoints);
    BOOL ok=verify(test,"Default");
    ok=verify(profilePlan(25,DashuProfile),"All Dashu")&&ok;
    ok=verify(profilePlan(25,FrogProfile),"Original frog")&&ok;
    ok=verify(profilePlan(25,MeijiProfile),"All Meiji")&&ok;
    ok=verify(profilePlan(25,PairProfile),"Mixed profile")&&ok;
    for(int cat=ToonProfile;cat<=PhotoProfile;cat++){
        ok=verify(profilePlan(StandardPoints,cat),cat==ToonProfile?"Cat cartoon":"Cat photo")&&ok;
        ok=verify(profilePlan(MinPoints,cat),"Cat smallest")&&ok;
        ok=verify(profilePlan(MaxPoints,cat),"Cat largest")&&ok;
        CursorPlan catMix=profilePlan(31,cat);
        catMix.role[Arrow].pose=profilePose(cat,CatSit);
        catMix.role[Busy].pose=profilePose(cat,CatNap);
        ok=verify(catMix,"Cat seated and napping")&&ok;
        for(int r=0;r<PoseCount;r++){
            int v=profilePose(r%2?ToonProfile:PhotoProfile,(r+1)%PoseCount);
            catMix.role[r].pose=v;
            ok=(readPose(diskPose(v))==v && artProfile(v)==(r%2?ToonProfile:PhotoProfile))&&ok;
        }
        ok=verify(catMix,"Cat alternate style, off-role pose")&&ok;
    }
    for(int p=0;p<=Imported;p++)ok=ok&&readPose(diskPose(p))==p;
    ok=ok&&readPose(-1)==-1&&readPose(Imported+1)==-1;
    test.action=Apply;
    test.role[Text]=(Assignment){Finger,31,0,0,0};
    test.role[Finger]=(Assignment){Text,18,0,0,0};
    test.role[Horizontal]=(Assignment){Vertical,23,0,0,0};
    test.role[Diagonal].pose=SystemShape;
    test.role[Busy].pose=SystemShape;
    ok=verify(test,"Independent and stock")&&ok;
    test.role[Arrow].pose=SystemShape;
    test.role[Diagonal]=(Assignment){Mirror,27,0,0,0};
    test.role[Mirror]=(Assignment){Arrow,19,0,0,0};
    test.role[Vertical]=(Assignment){Imported,33,133,57,1};
    ok=verify(test,"Mixed icons and imported hotspot")&&ok;
    for(int i=0;i<PoseCount;i++)test.role[i].pose=SystemShape;
    ok=verify(test,"All stock")&&ok;
    test=standardPlan(MinPoints);ok=verify(test,"Smallest")&&ok;
    test=standardPlan(MaxPoints);ok=verify(test,"Largest")&&ok;
    test.action=Restore;ok=verify(test,"Pause")&&ok;
    test=standardPlan(25);ok=verify(test,"Resume at 25")&&ok;
    [input.fileHandleForWriting closeFile];[child waitUntilExit];
    printf("Pipe close: ");ok=matchesPlan(argv[2],argv[3],NULL)&&ok;
    return ok && !child.terminationStatus ? 0 : 1;
}}

#pragma once
#include <stdint.h>
#include <stdbool.h>
enum Role { Arrow, Text, Busy, Diagonal, Horizontal, Finger, Vertical, Mirror, PoseCount };
enum Profile { FrogProfile, MeijiProfile, DashuProfile, PairProfile, ToonProfile, PhotoProfile, ProfileCount };
enum { CatSit=PoseCount, CatNap, CatPoseCount };
enum { Meiji=0, Dashu=8, Pair=16, Frog=17, CatToon=Frog+PoseCount, CatPhoto=CatToon+CatPoseCount, PartnerText=CatPhoto+CatPoseCount, ArtworkCount=PartnerText+PoseCount-1, SystemShape=ArtworkCount, Imported, MinPoints=12, MaxPoints=100, StandardPoints=25 };
static const char *const names[ArtworkCount] = {
    "MeijiArrow","MeijiText","MeijiBusy","MeijiDown","MeijiHorizontal","MeijiLink","MeijiVertical","MeijiUp",
    "DashuArrow","DashuText","DashuBusy","DashuDown","DashuHorizontal","DashuLink","DashuVertical","DashuUp",
    "Together","Arrow","Text","Busy","Diagonal","Horizontal","Finger","Vertical","Diagonal",
    "ToonArrow","ToonText","ToonBusy","ToonDown","ToonHorizontal","ToonLink","ToonVertical","ToonUp","ToonPortrait","ToonNap",
    "PhotoArrow","PhotoText","PhotoBusy","PhotoDown","PhotoHorizontal","PhotoLink","PhotoVertical","PhotoUp","PhotoPortrait","PhotoNap",
    "PartnerText","PartnerWait","PartnerDown","PartnerStretch","PartnerLink","PartnerClimb","PartnerUp"
};
static const int sizes[] = {18,22,25,28,32,40,56,76,100};
enum { SizeCount=sizeof(sizes)/sizeof(sizes[0]), Apply=1, Edit, Restore, Stop, Okay=10, Unsupported, CannotRestore, CannotApply };
typedef struct { uint8_t pose, points, x, y, revision, bank; } Assignment;
typedef struct { uint8_t action; Assignment role[PoseCount]; } CursorPlan;
static inline int defaultPoints(int base, int role) {
    if(role!=Text)return base;
    int reduced=base<=22 ? base-2 : ((base*4+5)/10)*2;
    if(base>22&&reduced<20)reduced=20;
    return reduced<MinPoints?MinPoints:reduced;
}
static inline int oldPairPose(int role){
    static const int mix[PoseCount]={Pair,Dashu+Text,Meiji+Busy,Meiji+Diagonal,Meiji+Horizontal,Dashu+Finger,Meiji+Vertical,Dashu+Mirror};
    return mix[role];
}
static inline int partnerPose(int role){return role==Arrow?Pair:PartnerText+role-1;}
static inline bool isPartner(int pose){return pose==Pair||(pose>=PartnerText && pose<ArtworkCount);}
static inline int profilePose(int p,int role){
    if(p==FrogProfile)return Frog+role;
    if(p==ToonProfile)return CatToon+role;
    if(p==PhotoProfile)return CatPhoto+role;
    return p==PairProfile?partnerPose(role):(p==DashuProfile?Dashu:Meiji)+role;
}
static inline int artProfile(int index){
    if(isPartner(index))return PairProfile;
    if(index>=CatPhoto && index<PartnerText)return PhotoProfile;
    if(index>=CatToon && index<CatPhoto)return ToonProfile;
    if(index>=Frog)return FrogProfile;
    return index<Dashu?MeijiProfile:DashuProfile;
}
// The two values after the cat artwork already mean system and imported in 2.0.
static inline int diskPose(int p){
    if(p==SystemShape)return PartnerText;
    if(p==Imported)return PartnerText+1;
    return p>=PartnerText?p+2:p;
}
static inline int readPose(int disk){
    if(disk<0 || disk>ArtworkCount+1)return -1;
    if(disk==PartnerText)return SystemShape;
    if(disk==PartnerText+1)return Imported;
    return disk>=PartnerText+2?disk-2:disk;
}
static inline CursorPlan profilePlan(int base,int profile) {
    CursorPlan plan={.action=Apply};
    for(int i=0;i<PoseCount;i++)plan.role[i]=(Assignment){profilePose(profile,i),defaultPoints(base,i),100,100,0,profile};
    return plan;
}
static inline CursorPlan standardPlan(int base){return profilePlan(base,PairProfile);}

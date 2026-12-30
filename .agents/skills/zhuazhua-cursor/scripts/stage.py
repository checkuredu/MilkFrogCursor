"""Create one independent source preview from a supported, unmodified baseline."""
from hashlib import sha256
import json
from pathlib import Path
import shutil
import tempfile
import unicodedata

ORDER = "Arrow Text Busy Diagonal Horizontal Finger Vertical Mirror".split()

def once(s, old, new):
    if s.count(old)!=1:
        raise ValueError("源码结构与模板不符，改用 references/integration.md。定位 " + old[:55])
    return s.replace(old,new)

def literal(s):
    return "@" + json.dumps(s,ensure_ascii=False)

def width(s):
    return sum(2 if unicodedata.east_asian_width(c) in "WF" else 1 for c in s)

def baseline(src):
    options=json.loads(Path(__file__).with_name("layouts.json").read_text(encoding="utf-8"))
    for version, spec in options.items():
        files=spec["code"]+spec["other"]
        if not all((src/p).is_file() and (src/p).resolve()==src/p for p in files):
            continue
        code={p:(src/p).read_text(encoding="utf-8") for p in spec["code"]}
        if sha256(b"\0".join(v.encode() for v in code.values())).hexdigest()==spec["fingerprint"]:
            return version, spec, code
    raise ValueError("源码不完整、已修改或版本未适配。使用干净的受支持源码副本，或按 references/integration.md 手动接入")

def stage(source, dest, data, temp):
    src=source.resolve(strict=True)
    dest=dest.resolve()
    if src==dest or src in dest.parents or dest.exists() or not dest.parent.is_dir():
        raise ValueError("请在源码目录之外指定一个全新的目录，父目录需存在")
    ver,spec,code=baseline(src)
    legacy=ver=="2.0-6"
    n=int(ver[-1])
    label=literal(data["name"])
    if label in code["Sources/Studio.m"].split("NSString *roleTitle")[0]:
        raise ValueError("已存在同名系列，请另取名称")
    if width(data["name"])>8 or any(width(t["title"])>12 for t in data["roles"].values()):
        raise ValueError("为避免按钮截断，请缩短系列名至 4 个汉字或 8 个半角字符，动作名至 6 个汉字或 12 个半角字符")
    titles=",".join(literal(data["roles"][r]["title"]) for r in ORDER)
    names=",".join('"Guest'+r+'"' for r in ORDER)
    h=code["Sources/Settings.h"]
    h=once(h,"PhotoProfile, ProfileCount","PhotoProfile, GuestProfile, ProfileCount")
    end="CatPhoto+CatPoseCount" if legacy else "PartnerText+PoseCount-1"
    h=once(h,"ArtworkCount="+end,"Guest="+end+", ArtworkCount=Guest+PoseCount")
    h=once(h,"\n};\nstatic const int sizes",",\n    "+names+"\n};\nstatic const int sizes")
    h=once(h,"if(p==FrogProfile)","if(p==GuestProfile)return Guest+role;\n    if(p==FrogProfile)")
    h=once(h,"artProfile(int index){","artProfile(int index){\n    if(index>=Guest && index<ArtworkCount)return GuestProfile;")
    if legacy:
        h=once(h,"index>=CatPhoto && index<ArtworkCount","index>=CatPhoto && index<Guest")
        h=once(h,"static inline int diskPose(int pose){return pose;}","""static inline int diskPose(int pose){
    if(pose==SystemShape)return Guest;
    if(pose==Imported)return Guest+1;
    return pose>=Guest?pose+2:pose;
}""")
        h=once(h,"static inline int readPose(int disk){return disk>=0 && disk<=Imported?disk:-1;}","""static inline int readPose(int disk){
    if(disk<0 || disk>Imported)return -1;
    if(disk==Guest)return SystemShape;
    if(disk==Guest+1)return Imported;
    return disk>=Guest+2?disk-2:disk;
}""")
    else:
        h=once(h,"pose>=PartnerText && pose<ArtworkCount","pose>=PartnerText && pose<Guest")
    code["Sources/Settings.h"]=h
    tips=",\n".join("            [%s]={%d/200.,%d/200.}"%(r,*data["roles"][r]["tip"]) for r in ORDER)
    key="static inline CGPoint artworkTip(int pose,int role){"
    code["Sources/Pointer.h"]=once(code["Sources/Pointer.h"],key,key+"""
    if(pose>=Guest && pose<ArtworkCount){
        static const CGPoint guestTips[PoseCount]={
"""+tips+"""
        };
        return guestTips[pose-Guest];
    }""")
    studio=code["Sources/Studio.m"]
    studio=once(studio,"][p];\n}\nNSString *roleTitle",","+label+"][p];\n}\nNSString *roleTitle")
    key="NSString *artTitle(int p) {"
    studio=once(studio,key,key+"\n    if(p>=Guest && p<ArtworkCount)return @["+titles+"][p-Guest];")
    code["Sources/Studio.m"]=studio
    m=code["Sources/Main.m"]
    m=once(m,"BOOL isCat=_page>=ToonProfile;","BOOL isCat=_page==ToonProfile||_page==PhotoProfile;")
    if legacy:
        m=once(m,"237+87*p,47,84,62","237+round(522.*p/ProfileCount),47,floor(522./ProfileCount)-3,62")
        m=m.replace("a.pose>=CatToon && a.pose<ArtworkCount","a.pose>=CatToon && a.pose<Guest")
        m=m.replace("a.pose>=CatToon&&a.pose<ArtworkCount","a.pose>=CatToon&&a.pose<Guest")
        m=m.replace("_profile>=ToonProfile","(_profile==ToonProfile || _profile==PhotoProfile)")
        m=once(m,"btn.tuxedo=p>=ToonProfile","btn.tuxedo=(p==ToonProfile || p==PhotoProfile)")
    k="    _preview.demo=native?"
    m=once(m,k,"""    if(a.pose>=Guest && a.pose<ArtworkCount){
        _preview.poseName=[NSString stringWithFormat:@"%@ · %@",seriesTitle(GuestProfile),artTitle(a.pose)];
        _preview.starTip=NO;
    }
"""+k)
    code["Sources/Main.m"]=m
    key='cp CREDITS.md "$contents/Resources/"'
    code["build.command"]=once(code["build.command"],key,
        'cp Assets/Guest{'+','.join(ORDER)+'}.png "$contents/Resources/"\n'+key)
    # Preserve disk IDs and test that a substituted image retains its own hotspot.
    key="    int lengths[]"
    assert_code="""    for(int p=Guest;p<ArtworkCount;p++){
        if(artProfile(p)!=GuestProfile || diskPose(p)!=p+2)return 11;
        CGPoint tip=artworkTip(p,p-Guest);
        for(int r=0;r<PoseCount;r++)
            if(!CGPointEqualToPoint(tip,artworkTip(p,r)))return 12;
    }
    if(diskPose(SystemShape)!=OLD_SYSTEM || diskPose(Imported)!=OLD_SYSTEM+1)return 13;
""".replace("OLD_SYSTEM","Guest" if legacy else "PartnerText")
    code["Checks/ArtworkTest.c"]=once(code["Checks/ArtworkTest.c"],key,assert_code+key)
    key="    test=standardPlan(25);"
    code["Checks/SessionTest.m"]=once(code["Checks/SessionTest.m"],key,
        '    ok=verify(profilePlan(25,GuestProfile),"Guest profile")&&ok;\n'+key)
    p=code["Tools/Preview.m"]
    old_count={"2.0-6":45,"2.1-6":52}[ver]
    p=once(p,"height="+str(1560+194*(n-6))+";","height="+str(1560+194*(n-5))+";")
    p=once(p,f"{n} 个系列  ·  {old_count} 款造型",f"{n+1} 个系列  ·  {old_count+8} 款造型")
    p=once(p,"];\n    int focus[]",","+label+"];\n    int focus[]")
    p=p.replace(",CatToon,CatPhoto};",",CatToon,CatPhoto,Guest};")
    pos=p.index("];",p.index("    NSArray *titles=@[@\"伸爪爪\""))
    p=p[:pos]+",\n       "+titles+p[pos:]
    p=once(p,"    for(int i=0;i<6;i++){\n        display(argv[1],focus",
               "    for(int i=0;i<ProfileCount;i++){\n        display(argv[1],focus")
    p=p.replace("471+178*i","460+145*i").replace(",136,152);",",136,126);")
    p=once(p,"0xDFEFEC};","0xDFEFEC,0xF0E9FF};")
    p=once(p,"0x306A68};","0x306A68,0x603696};")
    code["Tools/Preview.m"]=p
    # Only copy the project's known build inputs. No .git, Build, private reference
    # directories or user paths. No code from the source project is run here.
    with tempfile.TemporaryDirectory(dir=dest.parent,prefix=".paw-") as scratch:
        tree=Path(scratch)/"preview"
        tree.mkdir()
        for filename in spec["other"]:
            target=tree/filename
            target.parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(src/filename,target)
        for filename,content in code.items():
            target=tree/filename
            target.parent.mkdir(parents=True,exist_ok=True)
            target.write_text(content,encoding="utf-8")
            if target.suffix in (".command",".zsh"):
                target.chmod(0o755)
        for r in ORDER:
            shutil.copyfile(temp/(r+".png"), tree/"Assets"/("Guest"+r+".png"))
        (tree/"docs").mkdir()
        shutil.copyfile(temp/"preview.png",tree/"docs"/"guest.png")
        with (tree/"CREDITS.md").open("a",encoding="utf-8") as stream:
            stream.write("\n\n## 新增系列\n\n    "+data["name"]+" · "+data["credit"]+"\n")
        with (tree/"使用说明.txt").open("a",encoding="utf-8") as stream:
            stream.write("\n本机预览增加了「"+data["name"]+"」系列。"+data["credit"]+"\n")
        tree.rename(dest)
    print(f"匹配 {ver}，新副本共 {n+1} 个系列。沿用原版应用标识。尚未构建或启动。")

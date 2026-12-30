#import "Studio.h"
#include <poll.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>

static NSString *const appTitle=@"小奶蛙光标";
static const int roleOrder[]={Arrow,Text,Finger,Busy,Horizontal,Vertical,Diagonal,Mirror};
static const int catOrder[]={Arrow,Text,Finger,Busy,CatSit,Horizontal,Vertical,Diagonal,Mirror,CatNap};
static const int artOrder[]={Arrow,Text,Busy,Finger,Horizontal,Vertical,Diagonal,Mirror};
static BOOL validLength(NSInteger p){return p>=MinPoints && p<=MaxPoints;}
@interface FrogDelegate : NSObject <NSApplicationDelegate,NSWindowDelegate,NSTextFieldDelegate>
@end

@implementation FrogDelegate {
    NSStatusItem *_status;
    NSMenuItem *_pause;
    NSMenu *_sizes;
    NSWindow *_window;
    NSPanel *_sheet;
    NSTextField *_heading,*_powerTitle,*_sizeTitle,*_value,*_note;
    NSSwitch *_power;
    NSButton *_independent,*_decrement,*_increment,*_native,*_upload;
    NSSlider *_slider;
    Cafe *_preview;
    ArtButton *_scenes[PoseCount], *_options[CatPoseCount];
    NSCursor *_stock[PoseCount];
    NSImage *_imported[PoseCount];
    AnchorView *_editor;
    NSData *_pendingImage;
    NSTask *_session;
    NSFileHandle *_commands,*_replies;
    dispatch_source_t _term;
    NSTimer *_pending;
    ArtButton *_profiles[ProfileCount];
    NSMenuItem *_quick[ProfileCount];
    NSPopUpButton *_cast;
    NSButton *_hide;
    NSTextField *_credit;
    NSButton *_duet;
    int _base,_role,_profile,_page;
    int _separate[PoseCount];
    CursorPlan _plan;
    BOOL _paused,_asleep,_exiting,_unavailable;
    NSURL *_dataDir;
}

- (NSURL *)imageURL:(int)i {
    return [_dataDir URLByAppendingPathComponent:[NSString stringWithFormat:@"role-%d.png",_profile*PoseCount+i]];
}
- (void)readSettings {
    NSUserDefaults *d=NSUserDefaults.standardUserDefaults;
    NSInteger profile=[d objectForKey:@"ActiveSeries"] ? [d integerForKey:@"ActiveSeries"] : DashuProfile;
    _profile=profile>=0&&profile<ProfileCount?(int)profile:0;
    NSInteger base=[d integerForKey:[NSString stringWithFormat:@"SeriesPoints-%d",_profile]];
    _base=validLength(base)?(int)base:StandardPoints;
    _plan=profilePlan(_base,_profile);
    _dataDir=[[[NSFileManager.defaultManager URLsForDirectory:NSApplicationSupportDirectory inDomains:NSUserDomainMask] firstObject] URLByAppendingPathComponent:NSBundle.mainBundle.bundleIdentifier isDirectory:YES];
    NSArray *rows=[d arrayForKey:[NSString stringWithFormat:@"SeriesScenes-%d",_profile]];
    for(int i=0;i<PoseCount;i++){
        _separate[i]=0;
        _imported[i]=nil;
        if(!_stock[i])_stock[i]=stockCursor(i);
        if([NSFileManager.defaultManager fileExistsAtPath:[self imageURL:i].path]){
            _imported[i]=[[NSImage alloc] initWithContentsOfURL:[self imageURL:i]];
            if(!_imported[i].isValid) _imported[i]=nil;
        }
        if(rows.count!=PoseCount || ![rows[i] isKindOfClass:NSDictionary.class])continue;
        NSDictionary *info=rows[i];
        NSInteger icon=[info[@"icon"] integerValue], points=[info[@"points"] integerValue];
        icon=readPose((int)icon);
        if(icon>=0 && icon<=Imported && (icon!=Imported || _imported[i]))_plan.role[i].pose=(uint8_t)icon;
        if(validLength(points))_separate[i]=(int)points;
        _plan.role[i].x=(uint8_t)MAX(0,MIN(199,[info[@"x"] integerValue]));
        _plan.role[i].y=(uint8_t)MAX(0,MIN(199,[info[@"y"] integerValue]));
    }
    [self resolveSizes];
    [self pickPage];
}
- (void)pickPage {
    int art=_plan.role[_role].pose;
    if(art<ArtworkCount && art!=Pair)_page=artProfile(art);
    else _page=_profile==PairProfile?MeijiProfile:_profile;
}
- (void)switchProfile:(id)control {
    int profile=(int)[control tag];
    if(profile<0 || profile>=ProfileCount || _profile==profile)return;
    [_window makeFirstResponder:nil];
    [_pending invalidate];_pending=nil;
    [self saveSettings];
    [NSUserDefaults.standardUserDefaults setInteger:profile forKey:@"ActiveSeries"];
    [self readSettings];
    [self changed];
}
- (void)swapCharacter:(NSPopUpButton *)control {
    if(!control.selectedItem)return;
    NSInteger page=control.selectedItem.tag;
    if(page<0||page>=ProfileCount||page==PairProfile)return;
    _page=(int)page;
    [self choose:profilePose(_page,_role)];
}
- (void)both:(id)sender { [self choose:Pair]; }
- (void)resolveSizes {
    for(int i=0;i<PoseCount;i++)_plan.role[i].points=_separate[i]?:defaultPoints(_base,i);
}
- (void)saveSettings {
    NSMutableArray *rows=[NSMutableArray array];
    for(int i=0;i<PoseCount;i++){
        Assignment a=_plan.role[i];
        [rows addObject:@{@"icon":@(diskPose(a.pose)),@"points":@(_separate[i]),@"x":@(a.x),@"y":@(a.y)}];
    }
    NSUserDefaults *d=NSUserDefaults.standardUserDefaults;
    [d setInteger:_base forKey:[NSString stringWithFormat:@"SeriesPoints-%d",_profile]];
    [d setInteger:_profile forKey:@"ActiveSeries"];
    [d setObject:rows forKey:[NSString stringWithFormat:@"SeriesScenes-%d",_profile]];
}
- (NSImage *)artFor:(int)role {
    int idn=_plan.role[role].pose;
    if(idn==SystemShape)return _stock[role].image;
    if(idn==Imported)return _imported[role];
    return duoImage(idn,role);
}

#pragma mark - Menu bar and shortcuts
- (NSMenuItem *)add:(NSString *)title to:(NSMenu *)menu action:(SEL)action symbol:(NSString *)symbol {
    NSMenuItem *item=[menu addItemWithTitle:title action:action keyEquivalent:@""];
    item.target=self;
    if(symbol)item.image=symbolImage(symbol,14);
    return item;
}
- (void)installMenu {
    NSMenu *menu=[[NSMenu alloc] initWithTitle:appTitle];
    [self add:@"打开小奶蛙光标" to:menu action:@selector(showSettings:) symbol:@"slider.horizontal.3"].keyEquivalent=@",";
    [menu addItem:NSMenuItem.separatorItem];
    for(int p=0;p<ProfileCount;p++){
        _quick[p]=[self add:seriesTitle(p) to:menu action:@selector(switchProfile:) symbol:nil];
        _quick[p].tag=p;
        _quick[p].image=sized(duoImage(profilePose(p,Arrow),Arrow),22);
    }
    [menu addItem:NSMenuItem.separatorItem];
    _sizes=[[NSMenu alloc] initWithTitle:@"统一大小"];
    for(int i=0;i<SizeCount;i++){
        NSString *name=[NSString stringWithFormat:@"%d pt%@",sizes[i],sizes[i]==StandardPoints?@"  ·  默认":@""];
        [self add:name to:_sizes action:@selector(preset:) symbol:nil].tag=sizes[i];
    }
    [self add:@"统一大小" to:menu action:NULL symbol:@"arrow.up.left.and.arrow.down.right"].submenu=_sizes;
    _pause=[self add:@"暂停效果" to:menu action:@selector(pause:) symbol:@"pause.circle"];
    [menu addItem:NSMenuItem.separatorItem];
    [self add:@"退出并还原光标" to:menu action:@selector(quit:) symbol:@"power"].keyEquivalent=@"q";
    _status=[NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
    _status.button.toolTip=@"小奶蛙光标 · 打开设置或退出";
    _status.button.image=sized(duoImage(profilePose(_profile,Arrow),Arrow),21);
    [_status.button setAccessibilityLabel:appTitle];
    _status.menu=menu;
    // Give a menu-bar app conventional window shortcuts and text editing.
    NSMenu *main=[NSMenu new],*app=[NSMenu new],*edit=[NSMenu new];
    NSMenuItem *root=[main addItemWithTitle:appTitle action:nil keyEquivalent:@""];
    root.submenu=app;
    [self add:@"收起到菜单栏" to:app action:@selector(collapse:) symbol:nil].keyEquivalent=@"m";
    [self add:@"关闭窗口并退出" to:app action:@selector(quit:) symbol:nil].keyEquivalent=@"w";
    [self add:@"退出小奶蛙光标" to:app action:@selector(quit:) symbol:nil].keyEquivalent=@"q";
    [main addItemWithTitle:@"编辑" action:nil keyEquivalent:@""].submenu=edit;
    [edit addItemWithTitle:@"剪切" action:@selector(cut:) keyEquivalent:@"x"];
    [edit addItemWithTitle:@"复制" action:@selector(copy:) keyEquivalent:@"c"];
    [edit addItemWithTitle:@"粘贴" action:@selector(paste:) keyEquivalent:@"v"];
    [edit addItemWithTitle:@"全选" action:@selector(selectAll:) keyEquivalent:@"a"];
    NSApp.mainMenu=main;
}
- (void)showSettings:(id)sender {
    if(!_window || _exiting)return;
    if(NSApp.hidden)[NSApp unhide:nil];
    if(_window.miniaturized)[_window deminiaturize:nil];
    [NSApp activateIgnoringOtherApps:YES];
    [_window makeKeyAndOrderFront:nil];
}
- (void)collapse:(id)sender {
    if(_window.attachedSheet)return;
    [_window makeFirstResponder:nil];
    [_window orderOut:nil];
    [NSApp deactivate];
}
- (void)quit:(id)sender { [NSApp terminate:nil]; }
- (void)windowWillClose:(NSNotification *)note {
    if(note.object==_window && !_exiting)[NSApp terminate:nil];
}
- (void)windowDidMiniaturize:(NSNotification *)notification {
    [_window deminiaturize:nil];[self collapse:nil];
}

#pragma mark - Settings
- (NSButton *)button:(NSString*)label frame:(NSRect)rect action:(SEL)sel {
    NSButton *b=[NSButton buttonWithTitle:label target:self action:sel];
    b.frame=rect; b.font=[NSFont systemFontOfSize:13 weight:NSFontWeightMedium];
    [_window.contentView addSubview:b];
    return b;
}
- (ArtButton *)tile:(BOOL)sidebar index:(int)i frame:(NSRect)frame {
    ArtButton *button=[[ArtButton alloc] initWithFrame:frame];
    button.bordered=NO;button.tag=i;button.sidebar=sidebar;
    button.title=sidebar?roleTitle(i):artTitle(i);button.target=self;
    button.action=sidebar?@selector(selectRole:):@selector(selectArt:);
    button.focusRingType=NSFocusRingTypeExterior;
    [button setAccessibilityLabel:button.title];
    [_window.contentView addSubview:button];
    return button;
}
- (void)buildWindow {
    NSRect bounds=NSMakeRect(0,0,784,648);
    _window=[[NSWindow alloc] initWithContentRect:bounds styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskFullSizeContentView backing:NSBackingStoreBuffered defer:NO];
    _window.title=appTitle;
    _window.titlebarAppearsTransparent=YES;_window.titleVisibility=NSWindowTitleHidden;
    _window.movableByWindowBackground=YES;_window.releasedWhenClosed=NO;_window.delegate=self;
    _window.collectionBehavior=NSWindowCollectionBehaviorMoveToActiveSpace | NSWindowCollectionBehaviorFullScreenAuxiliary;
    _window.opaque=YES;_window.backgroundColor=adaptive(0xFFFFFF,0x202125);
    [[_window standardWindowButton:NSWindowZoomButton] setEnabled:NO];
    NSButton *mini=[_window standardWindowButton:NSWindowMiniaturizeButton];
    mini.target=self;mini.action=@selector(collapse:);
    StudioCanvas *root=[[StudioCanvas alloc] initWithFrame:bounds];
    _window.contentView=root;
    NSColor *ink=adaptive(0x1D2430,0xF3F4F7), *muted=adaptive(0x6A7484,0xB3B9C4);
    NSImageView *appIcon=[NSImageView imageViewWithImage:NSApp.applicationIconImage];
    appIcon.frame=NSMakeRect(16,44,46,46);[root addSubview:appIcon];
    caption(root,appTitle,NSMakeRect(68,54,135,25),17,NSFontWeightSemibold,ink);
    caption(root,@"使用场景",NSMakeRect(23,119,158,20),12,NSFontWeightMedium,muted);
    for(int pos=0;pos<PoseCount;pos++){
        int role=roleOrder[pos];
        _scenes[role]=[self tile:YES index:role frame:NSMakeRect(12,146+pos*54,186,46)];
    }
    NSButton *reset=[self button:@" 恢复默认设置" frame:NSMakeRect(16,601,154,31) action:@selector(reset:)];
    reset.bordered=NO;reset.alignment=NSTextAlignmentLeft;
    reset.image=symbolImage(@"arrow.counterclockwise",13);reset.imagePosition=NSImageLeft;
    reset.contentTintColor=muted;
    caption(root,@"光标系列",NSMakeRect(236,15,122,30),19,NSFontWeightSemibold,ink);
    caption(root,@"双鼠原作  @美叽和大鼠（砂糖仙贝）",NSMakeRect(338,19,292,23),
            13,NSFontWeightSemibold,adaptive(0xAC3051,0xFFB3BD));
    for(int p=0;p<ProfileCount;p++){
        ArtButton *btn=[[ArtButton alloc] initWithFrame:NSMakeRect(237+87*p,47,84,62)];
        btn.series=YES;btn.tag=p;btn.title=seriesTitle(p);
        btn.bordered=NO;btn.pond=(p==FrogProfile);btn.tuxedo=p>=ToonProfile;btn.art=duoImage(profilePose(p,Arrow),Arrow);
        btn.target=self;btn.action=@selector(switchProfile:);
        btn.toolTip=[NSString stringWithFormat:@"切换到%@系列，每个系列都会记住自己的大小和造型。",seriesTitle(p)];
        [btn setAccessibilityLabel:[btn.title stringByAppendingString:@"系列"]];
        [root addSubview:btn];_profiles[p]=btn;
    }
    _powerTitle=caption(root,@"已启用",NSMakeRect(637,18,68,22),13,NSFontWeightMedium,muted);
    _powerTitle.alignment=NSTextAlignmentRight;
    _power=[[NSSwitch alloc] initWithFrame:NSMakeRect(713,15,43,26)];
    _power.target=self;_power.action=@selector(pause:);[_power setAccessibilityLabel:@"启用小奶蛙光标"];[root addSubview:_power];
    _preview=[[Cafe alloc] initWithFrame:NSMakeRect(238,118,518,144)];
    [_preview setAccessibilityLabel:@"移到这里试用当前场景的光标"];[root addSubview:_preview];
    _sizeTitle=caption(root,@"统一大小",NSMakeRect(236,280,230,24),15,NSFontWeightSemibold,ink);
    _independent=[NSButton checkboxWithTitle:@"单独设置此场景" target:self action:@selector(separate:)];
    [_independent sizeToFit];
    [_independent setFrameOrigin:NSMakePoint(756-_independent.frame.size.width,281)];
    _independent.toolTip=@"勾选后，此场景的大小不再跟随统一设置。取消勾选即可同步。";
    [root addSubview:_independent];
    caption(root,@"12",NSMakeRect(236,318,28,20),12,NSFontWeightRegular,muted);
    _slider=[NSSlider sliderWithValue:StandardPoints minValue:MinPoints maxValue:MaxPoints target:self action:@selector(slide:)];
    _slider.frame=NSMakeRect(259,314,330,24);_slider.continuous=YES;_slider.trackFillColor=tone(0xD94468);
    [_slider setAccessibilityLabel:@"光标大小"];[root addSubview:_slider];
    caption(root,@"100",NSMakeRect(593,318,33,20),12,NSFontWeightRegular,muted);
    _decrement=[self button:@"−" frame:NSMakeRect(631,311,32,31) action:@selector(step:)];
    _decrement.tag=-1;[_decrement setAccessibilityLabel:@"缩小一点"];
    _value=[[NSTextField alloc] initWithFrame:NSMakeRect(666,313,55,27)];
    _value.font=[NSFont monospacedDigitSystemFontOfSize:13 weight:NSFontWeightMedium];
    _value.alignment=NSTextAlignmentCenter;_value.bezelStyle=NSTextFieldRoundedBezel;
    _value.delegate=self;_value.target=self;_value.action=@selector(commitSize:);
    _value.toolTip=@"输入 12 到 100 之间的整数，按回车生效";
    _value.usesSingleLineMode=YES;[_value setAccessibilityLabel:@"光标尺寸，单位为点"];[root addSubview:_value];
    _increment=[self button:@"+" frame:NSMakeRect(725,311,32,31) action:@selector(step:)];
    _increment.tag=1;[_increment setAccessibilityLabel:@"放大一点"];
    _heading=caption(root,@"",NSMakeRect(236,358,93,24),14,NSFontWeightSemibold,ink);
    _cast=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(317,355,128,30) pullsDown:NO];
    for(int p=0;p<ProfileCount;p++){
        if(p==PairProfile)continue;
        [_cast addItemWithTitle:seriesTitle(p)];
        _cast.lastItem.tag=p;
        _cast.lastItem.image=sized(duoImage(profilePose(p,Arrow),Arrow),18);
    }
    _cast.target=self;_cast.action=@selector(swapCharacter:);
    _cast.toolTip=@"只更换当前场景的角色，其余场景不变。";
    [_cast setAccessibilityLabel:@"当前场景的角色"];[root addSubview:_cast];
    _duet=[self button:@" 双鼠同框" frame:NSMakeRect(445,354,101,31) action:@selector(both:)];
    _duet.imagePosition=NSImageLeft;
    _duet.toolTip=@"仅在当前场景使用美叽和大鼠同框的造型。";
    _native=[self button:@"系统原样" frame:NSMakeRect(546,354,93,31) action:@selector(useSystem:)];
    _native.toolTip=@"仅让当前场景使用打开应用前的光标";
    _upload=[self button:@"导入图片…" frame:NSMakeRect(638,354,120,31) action:@selector(upload:)];
    _upload.image=symbolImage(@"photo",12);_upload.imagePosition=NSImageLeft;
    for(int i=0;i<CatPoseCount;i++)
        _options[i]=[self tile:NO index:i frame:NSZeroRect];
    _credit=caption(root,@"",NSMakeRect(236,596,363,21),12.5,NSFontWeightMedium,ink);
    _note=caption(root,@"",NSMakeRect(236,617,366,21),11.5,NSFontWeightRegular,muted);
    _hide=[self button:@"收起到菜单栏" frame:NSMakeRect(617,600,141,34) action:@selector(collapse:)];
    _hide.bezelColor=tone(0xD94468);_hide.toolTip=@"隐藏此窗口，继续使用小奶蛙光标";
    [_hide setKeyEquivalent:@"\r"];
    [_window setInitialFirstResponder:_slider];
    [_window center];
}
- (void)refreshSize {
    Assignment a=_plan.role[_role];
    BOOL native=a.pose==SystemShape;
    int amount=_separate[_role]?:_base;
    _slider.integerValue=amount;
    if(!_value.currentEditor) _value.stringValue=native?@"—":@(amount).stringValue;
    _slider.enabled=_value.enabled=_independent.enabled=!native;
    _decrement.enabled=!native&&amount>MinPoints;_increment.enabled=!native&&amount<MaxPoints;
    _independent.state=_separate[_role]?NSControlStateValueOn:NSControlStateValueOff;
    _sizeTitle.stringValue=native?@"使用系统大小":_separate[_role]?@"当前场景大小 (pt)":@"统一大小 (pt)";
    NSImage *art=[self artFor:_role];
    _preview.pond=(a.pose>=Frog&&a.pose<CatToon)||(_profile==FrogProfile && a.pose>=ArtworkCount);
    _preview.tuxedo=(a.pose>=CatToon&&a.pose<ArtworkCount)||(_profile>=ToonProfile && a.pose>=ArtworkCount);
    _preview.starTip=_role==Finger && a.pose<Frog;
    _preview.art=art;_preview.poseName=a.pose<Pair?[NSString stringWithFormat:@"%@ · %@",a.pose<Dashu?@"美叽":@"大鼠",artTitle(a.pose)]:artTitle(a.pose);_preview.points=a.points;_preview.nativeMode=native;
    if(a.pose>=CatToon && a.pose<ArtworkCount){
        _preview.poseName=[NSString stringWithFormat:@"%@ · %@",a.pose<CatPhoto?@"动画":@"写实",artTitle(a.pose)];
        _preview.starTip=((a.pose-CatToon)%CatPoseCount==Finger);
    }
    _preview.demo=native?_stock[_role]:[[NSCursor alloc] initWithImage:sized(art,a.points) hotSpot:clickPoint(a,_role)];
    [_preview updateCursor];
    for(NSMenuItem *item in _sizes.itemArray) item.state=item.tag==_base?NSControlStateValueOn:NSControlStateValueOff;
}
- (void)refresh {
    BOOL pond=_profile==FrogProfile;
    StudioCanvas *root=(StudioCanvas*)_window.contentView;
    root.tuxedo=_profile>=ToonProfile;root.pond=pond;root.needsDisplay=YES;
    _slider.trackFillColor=_hide.bezelColor=tone(root.tuxedo?0xBB5A1F:pond?0x2277E5:0xD94468);
    for(int p=0;p<ProfileCount;p++){
        _profiles[p].chosen=_profile==p;
        _profiles[p].needsDisplay=YES;
        [_profiles[p] setAccessibilityValue:@(_profile==p)];
        _quick[p].state=p==_profile?NSControlStateValueOn:NSControlStateValueOff;
    }
    _status.button.image=sized(duoImage(profilePose(_profile,Arrow),Arrow),21);
    _status.button.toolTip=[NSString stringWithFormat:@"小奶蛙光标 · %@系列",seriesTitle(_profile)];
    _credit.stringValue=@"小奶蛙参考  ·  小红书 @汤圆     /     非商业分享";
    _heading.stringValue=roleTitle(_role);
    int selected=_plan.role[_role].pose;
    [_cast selectItemWithTag:_page];
    _duet.contentTintColor=selected==Pair?adaptive(0xB82B5E,0xFFACC7):nil;
    _duet.image=sized(duoImage(Pair,_role),21);
    _duet.title=selected==Pair?@" 已同框 ✓":@" 双鼠同框";
    _powerTitle.stringValue=_paused?@"已暂停":@"已启用";
    _power.state=_paused?NSControlStateValueOff:NSControlStateValueOn;
    _status.button.appearsDisabled=_paused;
    _pause.title=_paused?@"继续使用":@"暂停效果";
    _pause.image=symbolImage(_paused?@"play.circle":@"pause.circle",14);
    BOOL native=(_plan.role[_role].pose==SystemShape);
    _native.title=native?@"✓ 系统原样":@"系统原样";
    _native.contentTintColor=native?NSColor.controlAccentColor:nil;
    _upload.title=_plan.role[_role].pose==Imported?@" 自选图片 ▾":_imported[_role]?@" 我的图片 ▾":@" 导入图片…";
    _upload.contentTintColor=_plan.role[_role].pose==Imported?NSColor.controlAccentColor:nil;
    _note.stringValue=_paused?@"已暂停，设置会在启用时生效":@"自动保存  ·  关闭窗口会退出并还原光标";
    for(int i=0;i<PoseCount;i++){
        ArtButton *scene=_scenes[i];
        scene.art=[self artFor:i];scene.chosen=i==_role;
        Assignment a=_plan.role[i];
        NSString *pt=a.pose==SystemShape?@"系统大小":[NSString stringWithFormat:@"%d pt",a.points];
        scene.toolTip=[NSString stringWithFormat:@"%@ · %@ · %@",roleTitle(i),artTitle(a.pose),pt];
        scene.tuxedo=root.tuxedo;scene.pond=pond;
        [scene setAccessibilityValue:@(scene.chosen)];
        scene.needsDisplay=YES;
    }
    BOOL isCat=_page>=ToonProfile;
    int columns=isCat?5:4;
    _options[CatSit].hidden=_options[CatNap].hidden=!isCat;
    for(int pos=0;pos<columns*2;pos++){
        int i=isCat?catOrder[pos]:artOrder[pos];
        ArtButton *option=_options[i];
        option.frame=NSMakeRect(238+(pos%columns)*(isCat?105:132),395+(pos/columns)*91,isCat?98:122,82);
        option.tuxedo=isCat;option.pond=_page==FrogProfile;
        option.tag=profilePose(_page,i);
        option.art=duoImage((int)option.tag,_role);
        option.title=artTitle((int)option.tag);
        option.toolTip=[NSString stringWithFormat:@"%@ · %@",seriesTitle(_page),option.title];
        [option setAccessibilityLabel:option.toolTip];
        option.chosen=_plan.role[_role].pose==option.tag;
        [option setAccessibilityValue:@(option.chosen)];
        option.needsDisplay=YES;
    }
    [self refreshSize];
}
- (void)selectRole:(NSButton *)sender {
    [_window makeFirstResponder:nil];
    _role=(int)sender.tag;
    [self pickPage];[self refresh];
}
- (void)choose:(int)pose {
    [_window makeFirstResponder:nil];
    _plan.role[_role].pose=pose;
    if(pose<ArtworkCount && pose!=Pair)_page=artProfile(pose);
    [self changed];
}
- (void)selectArt:(NSButton *)sender { [self choose:(int)sender.tag]; }
- (void)useSystem:(id)sender { [self choose:_plan.role[_role].pose==SystemShape?profilePose(_profile,_role):SystemShape]; }
- (void)separate:(id)sender {
    _separate[_role]=_independent.state==NSControlStateValueOn?_plan.role[_role].points:0;
    [self changed];
}
- (void)changePoints:(NSInteger)amount dragging:(BOOL)dragging {
    if(_plan.role[_role].pose==SystemShape)return;
    amount=MAX(MinPoints,MIN(MaxPoints,amount));
    int *setting=_separate[_role]?&_separate[_role]:&_base;
    if(*setting==amount){[self refreshSize];return;}
    *setting=(int)amount;
    if(!dragging){[self changed];return;}
    [self resolveSizes];[self refreshSize];
    // Keep preview and knob immediate, batch WindowServer work while tracking.
    if(!_pending){
        _pending=[NSTimer timerWithTimeInterval:.055 target:self selector:@selector(flushEdits:) userInfo:nil repeats:NO];
        [NSRunLoop.mainRunLoop addTimer:_pending forMode:NSRunLoopCommonModes];
    }
}
- (void)slide:(NSSlider *)sender {
    if(_value.currentEditor)[_window makeFirstResponder:nil];
    [self changePoints:lround(sender.doubleValue) dragging:YES];
}
- (void)step:(NSButton *)sender {
    [_window makeFirstResponder:nil];
    [self changePoints:(_separate[_role]?:_base)+sender.tag dragging:NO];
}
- (void)commitSize:(id)sender {
    if(_value.currentEditor)[_window makeFirstResponder:nil];
}
- (void)controlTextDidEndEditing:(NSNotification *)notification {
    if(notification.object!=_value || _exiting)return;
    NSString *s=[_value.stringValue stringByTrimmingCharactersInSet:NSCharacterSet.whitespaceAndNewlineCharacterSet];
    if(s.length>0 && [s rangeOfCharacterFromSet:NSCharacterSet.decimalDigitCharacterSet.invertedSet].location==NSNotFound)
        [self changePoints:s.integerValue dragging:NO];
    _value.integerValue=(_separate[_role]?:_base);
}
- (void)preset:(NSMenuItem *)sender {
    _base=(int)sender.tag;
    [self changed];
}
- (void)flushEdits:(NSTimer *)timer { [self changed]; }
- (void)changed {
    [_pending invalidate];_pending=nil;
    [self resolveSizes];[self saveSettings];[self refresh];
    if(!_paused && !_asleep)[self applyAction:Edit];
}
- (void)pause:(id)sender {
    _paused=!_paused;
    if(_pending){[_pending invalidate];_pending=nil;[self saveSettings];}
    [self refresh];[self applyAction:_paused||_asleep?Restore:Apply];
}
- (void)reset:(id)sender {
    NSAlert *alert=[NSAlert new];alert.messageText=@"恢复默认设置？";
    alert.informativeText=@"可还原当前场景，或重置本系列的八个场景并将统一大小恢复为 25 pt。其他系列的造型和已导入图片会保留。";
    [alert addButtonWithTitle:@"还原当前场景"];[alert addButtonWithTitle:@"重置本系列"];[alert addButtonWithTitle:@"取消"];
    alert.buttons[2].keyEquivalent=@"\e";
    [alert beginSheetModalForWindow:_window completionHandler:^(NSModalResponse result){
        if(result==NSAlertFirstButtonReturn) {
            self->_plan.role[self->_role].pose=profilePose(self->_profile,self->_role);
            self->_separate[self->_role]=0;
        } else if(result==NSAlertSecondButtonReturn) {
            self->_base=StandardPoints;
            for(int i=0;i<PoseCount;i++){self->_separate[i]=0;self->_plan.role[i].pose=profilePose(self->_profile,i);}
        } else return;
        [self pickPage];[self changed];
    }];
}

#pragma mark - Imported images
- (void)upload:(NSButton *)sender {
    if(!_imported[_role]){[self pickFile:nil];return;}
    NSMenu *menu=[NSMenu new];
    [self add:@"使用这张图片" to:menu action:@selector(useMine:) symbol:nil].image=sized(_imported[_role],28);
    [self add:@"调整点击位置…" to:menu action:@selector(editAnchor:) symbol:@"scope"];
    [self add:@"换一张图片…" to:menu action:@selector(pickFile:) symbol:@"photo"];
    [menu popUpMenuPositioningItem:nil atLocation:NSMakePoint(0,sender.bounds.size.height+2) inView:sender];
}
- (void)useMine:(id)sender { [self choose:Imported]; }
- (void)fileProblem:(NSString *)msg {
    NSAlert *a=[NSAlert new];a.messageText=@"这张图片暂时无法使用";a.informativeText=msg;
    [a beginSheetModalForWindow:_window completionHandler:nil];
}
- (void)pickFile:(id)sender {
    NSOpenPanel *panel=[NSOpenPanel openPanel];
    panel.canChooseDirectories=NO;panel.allowsMultipleSelection=NO;
    panel.allowedFileTypes=@[@"png",@"jpg",@"jpeg",@"tif",@"tiff",@"heic",@"webp"];
    panel.message=@"选择当前场景的光标图片。透明背景的 PNG 效果更好。";
    [panel beginSheetModalForWindow:_window completionHandler:^(NSModalResponse response){
        if(response!=NSModalResponseOK)return;
        NSData *image=importPNG(panel.URL);
        if(!image){[self fileProblem:@"请选择内容清晰、可见的 PNG、JPEG、HEIC、TIFF 或 WebP 图片。"];return;}
        self->_pendingImage=image;
        [self editAnchor:nil];
    }];
}
- (void)editAnchor:(id)sender {
    _sheet=[[NSPanel alloc] initWithContentRect:NSMakeRect(0,0,354,362) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
    _sheet.title=@"设置点击位置";
    NSView *root=_sheet.contentView;
    NSTextField *tip=caption(root,@"点按或拖动准星，标出鼠标实际点下的位置。",NSMakeRect(10,318,334,22),13,NSFontWeightRegular,NSColor.labelColor);
    tip.alignment=NSTextAlignmentCenter;
    _editor=[[AnchorView alloc] initWithFrame:NSMakeRect(77,100,200,200)];
    _editor.art=_pendingImage?[[NSImage alloc] initWithData:_pendingImage]:_imported[_role];
    _editor.anchor=_pendingImage?NSMakePoint(100,100):NSMakePoint(_plan.role[_role].x,_plan.role[_role].y);
    [root addSubview:_editor];
    for(int i=0;i<2;i++) {
        NSButton *preset=[NSButton buttonWithTitle:i?@"居中":@"左上角" target:self action:@selector(anchorPreset:)];
        preset.tag=i;preset.frame=NSMakeRect(73+i*108,60,100,30);[root addSubview:preset];
    }
    NSButton *cancel=[NSButton buttonWithTitle:@"取消" target:self action:@selector(finishImport:)];
    cancel.frame=NSMakeRect(132,14,91,32);cancel.keyEquivalent=@"\e";[root addSubview:cancel];
    NSButton *use=[NSButton buttonWithTitle:@"使用图片" target:self action:@selector(finishImport:)];
    use.frame=NSMakeRect(232,14,105,32);use.tag=1;use.keyEquivalent=@"\r";[root addSubview:use];
    [_window beginSheet:_sheet completionHandler:^(NSModalResponse answer){
        NSPoint p=self->_editor.anchor;
        NSData *data=self->_pendingImage;
        self->_sheet=nil;self->_editor=nil;self->_pendingImage=nil;
        if(answer!=NSModalResponseOK || self->_exiting)return;
        [self setImported:data anchor:p];
    }];
}
- (void)anchorPreset:(NSButton*)sender {
    _editor.anchor=sender.tag?NSMakePoint(100,100):NSMakePoint(0,0);
    _editor.needsDisplay=YES;
}
- (void)finishImport:(NSButton *)sender { [_window endSheet:_sheet returnCode:sender.tag?NSModalResponseOK:NSModalResponseCancel]; }
- (void)setImported:(NSData *)data anchor:(NSPoint)p {
    if(data){
        NSError *error=nil;
        if(![NSFileManager.defaultManager createDirectoryAtURL:_dataDir withIntermediateDirectories:YES attributes:nil error:&error] ||
           ![data writeToURL:[self imageURL:_role] options:NSDataWritingAtomic error:&error]){
            [self fileProblem:error.localizedDescription];return;
        }
        _imported[_role]=[[NSImage alloc] initWithData:data];
    }
    _plan.role[_role].x=(uint8_t)round(p.x);_plan.role[_role].y=(uint8_t)round(p.y);
    _plan.role[_role].revision++;
    [self choose:Imported];
}

#pragma mark - Lifetime of the cursor session
- (BOOL)launchSession {
    NSBundle *bundle=NSBundle.mainBundle;
    _session=[NSTask new];
    _session.executableURL=[bundle.bundleURL URLByAppendingPathComponent:@"Contents/Helpers/FrogSession"];
    _session.arguments=@[bundle.resourcePath,_dataDir.path];
    NSPipe *input=[NSPipe pipe], *output=[NSPipe pipe];
    _session.standardInput=input; _session.standardOutput=output;
    _commands=input.fileHandleForWriting;_replies=output.fileHandleForReading;
    __weak typeof(self) weakSelf=self;
    _session.terminationHandler=^(NSTask *t){
        dispatch_async(dispatch_get_main_queue(), ^{ [weakSelf sessionEnded:t]; });
    };
    NSError *failure=nil;
    if(![_session launchAndReturnError:&failure]){
        NSLog(@"%@",failure.localizedDescription);_session=nil;return NO;
    }
    return YES;
}
- (void)sessionEnded:(NSTask *)task {
    if(task==_session && !_exiting && !_unavailable)
        [self showError:task.terminationStatus==CannotRestore?CannotRestore:CannotApply];
}
- (int)request:(CursorPlan)packet {
    if(!_session.isRunning)return Unsupported;
    unsigned char result=0;
    ssize_t count;
    do {count=write(_commands.fileDescriptor,&packet,sizeof(packet));}while(count<0 && errno==EINTR);
    if(count!=sizeof(packet))return Unsupported;
    struct pollfd wait={.fd=_replies.fileDescriptor,.events=POLLIN};
    int ready;
    do {ready=poll(&wait,1,3500);}while(ready<0 && errno==EINTR);
    if(ready<1 || read(wait.fd,&result,1)!=1)return Unsupported;
    return result;
}
- (void)applyAction:(uint8_t)action {
    if(_exiting||_unavailable)return;
    CursorPlan message=_plan;message.action=action;
    int code=[self request:message];
    if(code!=Okay)[self showError:code];
}
- (void)showError:(int)code {
    if(_exiting||_unavailable)return;
    _unavailable=YES;[_commands closeFile];
    NSAlert *message=[NSAlert new];
    message.messageText=code==CannotRestore?@"光标还原未完成":@"暂时无法启用小奶蛙光标";
    message.informativeText=code==CannotRestore?
        @"如果仍有残留图案，请在方便时保存工作并注销，再重新登录 Mac。":
        @"请确认应用包完整，且其他光标工具已退出后再试。";
    [message addButtonWithTitle:@"关闭"];
    [NSApp activateIgnoringOtherApps:YES];[message runModal];[NSApp terminate:nil];
}
- (void)wakeRefresh { if(!_paused && !_asleep)[self applyAction:Apply]; }
- (void)sleep:(NSNotification *)n {
    _asleep=YES;
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(wakeRefresh) object:nil];
    if(!_paused)[self applyAction:Restore];
}
- (void)wake:(NSNotification *)n { _asleep=NO;[self refreshAfterChange:n]; }
- (void)refreshAfterChange:(NSNotification *)n {
    if(!_asleep && !_paused && !_exiting) {
        [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(wakeRefresh) object:nil];
        [self performSelector:@selector(wakeRefresh) withObject:nil afterDelay:.45];
    }
}
- (void)applicationDidFinishLaunching:(NSNotification *)n {
    if([NSRunningApplication runningApplicationsWithBundleIdentifier:@"local.frogcursor.yellow"].count){
        NSAlert *alert=[NSAlert new];
        alert.messageText=@"请先退出已运行的小奶蛙光标";
        alert.informativeText=@"两个版本同时使用会影响原有光标的还原。退出另一个版本后，再打开这个版本。";
        [NSApp activateIgnoringOtherApps:YES];
        [alert runModal];
        [NSApp terminate:nil];
        return;
    }
    [self readSettings];
    [self installMenu];
    [self buildWindow];
    [self refresh];
    if(![self launchSession]){[self showError:Unsupported];return;}
    [self applyAction:Apply];
    [self showSettings:nil];
    NSNotificationCenter *nc=NSWorkspace.sharedWorkspace.notificationCenter;
    for(NSString *name in @[NSWorkspaceWillSleepNotification,NSWorkspaceSessionDidResignActiveNotification])
        [nc addObserver:self selector:@selector(sleep:) name:name object:nil];
    for(NSString *name in @[NSWorkspaceDidWakeNotification,NSWorkspaceSessionDidBecomeActiveNotification])
        [nc addObserver:self selector:@selector(wake:) name:name object:nil];
    for(NSString *name in @[NSApplicationDidChangeScreenParametersNotification,NSSystemColorsDidChangeNotification])
        [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(refreshAfterChange:) name:name object:nil];
    signal(SIGTERM,SIG_IGN);
    _term=dispatch_source_create(DISPATCH_SOURCE_TYPE_SIGNAL,SIGTERM,0,dispatch_get_main_queue());
    dispatch_source_set_event_handler(_term,^{[NSApp terminate:nil];});
    dispatch_resume(_term);
}
- (BOOL)applicationShouldHandleReopen:(NSApplication *)sender hasVisibleWindows:(BOOL)visible {
    [self showSettings:nil];return NO;
}
- (void)applicationWillTerminate:(NSNotification *)note {
    _exiting=YES;
    if(_pending){[_pending invalidate];_pending=nil;[self saveSettings];}
    [NSObject cancelPreviousPerformRequestsWithTarget:self];
    [NSWorkspace.sharedWorkspace.notificationCenter removeObserver:self];
    [NSNotificationCenter.defaultCenter removeObserver:self];
    if(_session.running){[_commands closeFile];[_session waitUntilExit];}
    if(_status)[NSStatusBar.systemStatusBar removeStatusItem:_status];
}
@end
int main(void) {
    @autoreleasepool {
        signal(SIGPIPE,SIG_IGN);
        NSApplication *app=NSApplication.sharedApplication;
        [app setActivationPolicy:NSApplicationActivationPolicyAccessory];
        __attribute__((objc_precise_lifetime)) FrogDelegate *delegate=[FrogDelegate new];
        app.delegate=delegate;
        [app run];
    }
    return 0;
}

#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import <AVFAudio/AVFAudio.h>
#include "Texture.hpp"
#include <memory>

static NSUserDefaults *settings;
static float wind=1,flow=1;
static BOOL paused, locked, floating;
static NSRect constrain(NSRect frame) {
    NSScreen *screen=NSScreen.mainScreen;
    CGFloat best=0;
    for(NSScreen *s in NSScreen.screens){
        NSRect hit=NSIntersectionRect(frame,s.visibleFrame);
        if(hit.size.width*hit.size.height>best){screen=s;best=hit.size.width*hit.size.height;}
    }
    NSRect area=screen.visibleFrame;
    frame.origin.x=MAX(NSMinX(area),MIN(NSMaxX(area)-NSWidth(frame),frame.origin.x));
    frame.origin.y=MAX(NSMinY(area),MIN(NSMaxY(area)-NSHeight(frame),frame.origin.y));
    return frame;
}
static NSMenuItem *entry(NSMenu *menu, NSString *name, id target, SEL action) {
    NSMenuItem *item=[[NSMenuItem alloc] initWithTitle:name action:action keyEquivalent:@""];
    item.target=target;
    [menu addItem:item];
    return item;
}

@class Habitat;
@interface Keeper : NSObject<NSApplicationDelegate,NSMenuDelegate>
@property(strong) NSArray<Habitat *> *worlds;
@property(strong) NSStatusItem *status;
@property(strong) NSTimer *timer;
@property(strong) NSWindow *chooser;
@property(strong) NSArray<NSSwitch *> *switches;
@property(strong) NSArray<NSButton *> *speakers;
@property(strong) NSArray<NSSlider *> *levels;
@property(strong) NSButton *replay;
-(void)choose:(id)sender;
-(void)syncSwitches;
@end

@interface Habitat : NSView {
    std::unique_ptr<glass::World> world;
    BOOL sea, dragged;
    NSPoint start, origin, tap;
    CFTimeInterval elapsed, eventTime, last;
    CALayer *picture;
    AVAudioPlayer *ambience;
    CFTimeInterval cue;
    BOOL started;
    NSUInteger generation;
    CGColorSpaceRef space;
}
@property(strong) NSWindow *panel;
@property(copy) NSString *name;
@property BOOL audible;
@property float volume;
-(void)updateSound;
-(void)replayPassage:(id)sender;
-(instancetype)initForSea:(BOOL)water;
-(void)tick:(BOOL)force;
-(void)reset;
-(void)updateLevel;
-(NSMenu *)options;
-(void)save;
@end

@implementation Habitat
-(instancetype)initForSea:(BOOL)water {
    if((self=[super initWithFrame:NSMakeRect(0,0,268,268)])){
        sea=water;
        self.name=water?@"Sunlit Reef":@"Río Verde";
        NSString *key=[self.name stringByAppendingString:@"Volume"];
        self.volume=[settings objectForKey:key]?[settings floatForKey:key]:.55f;
        self.audible=[settings boolForKey:[self.name stringByAppendingString:@"Sound"]];
        self.panel=[[NSWindow alloc] initWithContentRect:self.frame styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
        self.panel.title=self.name;
        self.panel.opaque=NO;
        self.panel.backgroundColor=NSColor.clearColor;
        self.panel.hasShadow=NO;
        self.panel.releasedWhenClosed=NO;
        self.panel.hidesOnDeactivate=NO;
        self.panel.animationBehavior=NSWindowAnimationBehaviorNone;
        self.panel.collectionBehavior=NSWindowCollectionBehaviorCanJoinAllSpaces|NSWindowCollectionBehaviorStationary|NSWindowCollectionBehaviorIgnoresCycle;
        self.panel.contentView=self;
        [self updateLevel];
        self.wantsLayer=YES;
        picture=[CALayer layer];picture.frame=self.bounds;
        picture.autoresizingMask=kCALayerWidthSizable|kCALayerHeightSizable;
        picture.contentsGravity=kCAGravityResize;
        picture.minificationFilter=kCAFilterTrilinear;
        [self.layer addSublayer:picture];
        space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        eventTime=-20;
        NSString *saved=[settings stringForKey:self.name];
        NSRect frame=saved?NSRectFromString(saved):NSZeroRect;
        if(NSWidth(frame)>=160 && NSWidth(frame)<=540 && NSWidth(frame)==NSHeight(frame))
            [self.panel setFrame:constrain(frame) display:YES];
        else [self reset];
        if(![settings boolForKey:[self.name stringByAppendingString:@"Hidden"]]){
            [self.panel orderFrontRegardless];
            [self updateSound];
            [self tick:YES];
        }
    }
    return self;
}
-(void)dealloc{if(space)CGColorSpaceRelease(space);}
-(void)save{[settings setObject:NSStringFromRect(self.panel.frame) forKey:self.name];}
-(void)reset {
    NSRect area=NSScreen.mainScreen.visibleFrame;
    CGFloat d=MIN(286,MAX(170,floor((NSHeight(area)-82)/2)));
    NSRect f=NSMakeRect(NSMinX(area)+24,NSMaxY(area)-d-22-(sea?d+14:0),d,d);
    [self.panel setFrame:constrain(f) display:YES];[self save];
}
-(void)updateLevel {
    self.panel.level=floating?NSFloatingWindowLevel:CGWindowLevelForKey(kCGDesktopIconWindowLevelKey)+1;
    self.panel.ignoresMouseEvents=locked;
}
// Keep the passage clock separate from fish and coral motion. A sound restart
// can cue the visitors without jumping the whole scene back to its first frame.
-(void)updateSound {
    NSUInteger token=++generation;
    if(!self.audible || paused || !self.panel.visible){
        if(!ambience.playing)return;
        cue=ambience.currentTime;
        if(paused){
            [ambience pause];
        } else {
            [ambience setVolume:0 fadeDuration:.15];
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,160*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
                if(self->generation==token)[self->ambience pause];
            });
        }
        return;
    }
    NSError *error=nil;
    if(!ambience){
        NSURL *url=[NSBundle.mainBundle URLForResource:sea?@"Ocean":@"Rainforest" withExtension:@"wav"];
        if(url)ambience=[[AVAudioPlayer alloc] initWithContentsOfURL:url error:&error];
        ambience.numberOfLoops=-1;
    }
    if(!started)cue=0;
    if(!ambience.playing){
        ambience.volume=0;
        ambience.currentTime=cue;
        if(![ambience play]){
            self.audible=NO;
            [settings setBool:NO forKey:[self.name stringByAppendingString:@"Sound"]];
            NSLog(@"Unable to start %@ audio: %@",self.name,error);
            return;
        }
    }
    started=YES;
    [ambience setVolume:self.volume fadeDuration:.32];
}
-(void)replayPassage:(id)sender {
    [ambience pause];
    cue=0;
    [self updateSound];
    [self tick:YES];
}
-(void)tick:(BOOL)force {
    CFTimeInterval now=CACurrentMediaTime();
    double dt=MIN(now-last,.08);last=now;
    if(!force && (paused || !self.panel.visible || !(self.panel.occlusionState & NSWindowOcclusionStateVisible)))return;
    if(!paused){
        elapsed+=dt;
        if(self.audible && ambience.playing)cue=ambience.currentTime;
        else if(self.panel.visible)cue=fmod(cue+dt,150.);
    }
    int n=std::clamp(int(ceil(self.bounds.size.width*self.panel.backingScaleFactor)),180,1024);
    if(!world||world->n!=n){
        world=std::make_unique<glass::World>(n);
        NSString *path=[NSBundle.mainBundle pathForResource:sea?@"tide":@"river" ofType:@"png"];
        glass::texture(*world,path.fileSystemRepresentation);
        if(!sea)glass::loadFrog(*world,[NSBundle.mainBundle pathForResource:@"frog" ofType:@"png"].fileSystemRepresentation);
    }
    auto data=CFDataCreateMutable(NULL,n*n*4);
    CFDataSetLength(data,n*n*4);
    world->breeze=force?wind:world->breeze+(wind-world->breeze)*std::min(1.0,dt*4);
    world->current=force?flow:world->current+(flow-world->current)*std::min(1.0,dt*3);
    world->oceanTime=cue;
    world->frame((glass::Pixel*)CFDataGetMutableBytePtr(data),sea,elapsed,elapsed-eventTime,tap.x,tap.y);
    auto provider=CGDataProviderCreateWithCFData(data);
    auto image=CGImageCreate(n,n,8,32,n*4,space,glass::flags,provider,NULL,true,kCGRenderingIntentDefault);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    picture.contents=(__bridge id)image;
    [CATransaction commit];
    CGImageRelease(image);CGDataProviderRelease(provider);CFRelease(data);
}
-(BOOL)acceptsFirstMouse:(NSEvent*)e{return YES;}
-(void)mouseDown:(NSEvent*)e {
    if(e.modifierFlags & NSEventModifierFlagControl){dragged=YES;[self rightMouseDown:e];return;}
    start=NSEvent.mouseLocation;origin=self.panel.frame.origin;dragged=NO;
}
-(void)mouseDragged:(NSEvent*)e {
    NSPoint p=NSEvent.mouseLocation;
    CGFloat dx=p.x-start.x,dy=p.y-start.y;
    if(!dragged && hypot(dx,dy)<3)return;
    dragged=YES;
    [self.panel setFrameOrigin:NSMakePoint(origin.x+dx,origin.y+dy)];
}
-(void)mouseUp:(NSEvent*)e {
    if(e.modifierFlags & NSEventModifierFlagControl)return;
    if(dragged){
        [self.panel setFrame:constrain(self.panel.frame) display:YES];[self save];
    }else{
        NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];
        tap=NSMakePoint(std::clamp(p.x/NSWidth(self.bounds),.14,.86),std::clamp(1-p.y/NSHeight(self.bounds),.195,.73));
        eventTime=elapsed;
    }
}
-(void)resizeTo:(NSMenuItem*)item {
    NSRect r=self.panel.frame;CGFloat d=item.tag;
    [self.panel setFrame:constrain(NSMakeRect(NSMidX(r)-d/2,NSMidY(r)-d/2,d,d)) display:YES];
    [self tick:YES];[self save];
}
-(void)showHide:(id)sender {
    BOOL wasVisible=self.panel.visible;
    if(wasVisible)[self.panel orderOut:nil];
    else {[self.panel orderFrontRegardless];[self tick:YES];}
    [self updateSound];
    [settings setBool:wasVisible forKey:[self.name stringByAppendingString:@"Hidden"]];
    Keeper *keeper=(Keeper *)NSApp.delegate;
    [keeper syncSwitches];
    if(!keeper.worlds.firstObject.panel.visible && !keeper.worlds.lastObject.panel.visible)
        [keeper choose:nil];
}
-(NSMenu*)options {
    NSMenu *m=[[NSMenu alloc] initWithTitle:self.name];
    entry(m,self.panel.visible?@"Hide":@"Show",self,@selector(showHide:));
    if(sea && self.panel.visible && !paused)entry(m,@"Replay Whale & Dolphins",self,@selector(replayPassage:));
    [m addItem:NSMenuItem.separatorItem];
    for(NSNumber *size in @[@184,@232,@286,@360,@460]){
        NSMenuItem *item=entry(m,[NSString stringWithFormat:@"%@ pt",size],self,@selector(resizeTo:));
        item.tag=size.integerValue;
        item.state=NSWidth(self.panel.frame)==item.tag?NSControlStateValueOn:NSControlStateValueOff;
    }
    return m;
}
-(void)rightMouseDown:(NSEvent*)e{
    NSMenu *menu=self.options;
    [menu insertItem:NSMenuItem.separatorItem atIndex:0];
    NSMenuItem *choose=[[NSMenuItem alloc] initWithTitle:@"Choose Widgets…" action:@selector(choose:) keyEquivalent:@""];
    choose.target=NSApp.delegate;
    [menu insertItem:choose atIndex:0];
    [NSMenu popUpContextMenu:menu withEvent:e forView:self];
}
@end

static void label(NSView *parent, NSString *text, NSRect frame, CGFloat size, NSFontWeight weight, NSColor *color){
    NSTextField *field=[NSTextField labelWithString:text];
    field.frame=frame;
    field.font=[NSFont systemFontOfSize:size weight:weight];
    field.textColor=color;
    [parent addSubview:field];
}

@implementation Keeper
-(void)buildChooser {
    self.chooser=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,430,370)
        styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
    self.chooser.title=@"Under Glass";
    self.chooser.releasedWhenClosed=NO;
    self.chooser.collectionBehavior=NSWindowCollectionBehaviorMoveToActiveSpace;
    self.chooser.level=NSFloatingWindowLevel;
    [self.chooser center];
    NSView *body=self.chooser.contentView;
    label(body,@"Desktop widgets",NSMakeRect(22,324,390,28),20,NSFontWeightSemibold,NSColor.labelColor);
    label(body,@"Choose which worlds appear on your desktop.",NSMakeRect(22,300,390,20),13,NSFontWeightRegular,NSColor.secondaryLabelColor);
    NSBox *box=[[NSBox alloc] initWithFrame:NSMakeRect(22,66,386,222)];
    box.boxType=NSBoxCustom;
    box.titlePosition=NSNoTitle;
    box.cornerRadius=12;
    box.borderWidth=1;
    box.borderColor=NSColor.separatorColor;
    box.fillColor=NSColor.controlBackgroundColor;
    box.contentViewMargins=NSZeroSize;
    [body addSubview:box];
    NSBox *line=[[NSBox alloc] initWithFrame:NSMakeRect(94,110,274,1)];
    line.boxType=NSBoxSeparator;
    [box.contentView addSubview:line];
    NSMutableArray *toggles=[NSMutableArray array];
    NSMutableArray *speakers=[NSMutableArray array],*levels=[NSMutableArray array];
    for(int i=0;i<2;++i){
        CGFloat y=i?0:110;
        NSString *name=i?@"Sunlit Reef":@"Río Verde";
        NSString *kind=i?@"Aquarium":@"Tropical jungle";
        NSImageView *art=[[NSImageView alloc] initWithFrame:NSMakeRect(10,y+16,78,78)];
        art.image=[[NSImage alloc] initWithContentsOfFile:[NSBundle.mainBundle pathForResource:i?@"tide":@"river" ofType:@"png"]];
        art.imageScaling=NSImageScaleProportionallyUpOrDown;
        [box.contentView addSubview:art];
        label(box.contentView,name,NSMakeRect(96,y+69,202,21),15,NSFontWeightSemibold,NSColor.labelColor);
        label(box.contentView,kind,NSMakeRect(96,y+49,202,19),13,NSFontWeightRegular,NSColor.secondaryLabelColor);
        NSSwitch *toggle=[[NSSwitch alloc] initWithFrame:NSMakeRect(319,y+56,48,26)];
        toggle.tag=i;
        toggle.target=self;
        toggle.action=@selector(toggleWidget:);
        [toggle setAccessibilityLabel:[NSString stringWithFormat:@"Show %@ on desktop",name]];
        [box.contentView addSubview:toggle];
        [toggles addObject:toggle];
        NSButton *speaker=[NSButton buttonWithTitle:@"" target:self action:@selector(sound:)];
        speaker.tag=i;
        speaker.frame=NSMakeRect(92,y+13,32,28);
        speaker.bordered=NO;
        speaker.imagePosition=NSImageOnly;
        [box.contentView addSubview:speaker];
        [speakers addObject:speaker];
        NSSlider *slider=[NSSlider sliderWithValue:.55 minValue:.01 maxValue:1 target:self action:@selector(volume:)];
        slider.frame=NSMakeRect(130,y+16,137,22);
        slider.tag=i;
        slider.continuous=YES;
        [slider setAccessibilityLabel:[name stringByAppendingString:@" volume"]];
        [box.contentView addSubview:slider];
        [levels addObject:slider];
        if(i){
            self.replay=[NSButton buttonWithTitle:@"Replay" target:self action:@selector(replay:)];
            self.replay.frame=NSMakeRect(280,y+11,92,32);
            self.replay.image=[NSImage imageWithSystemSymbolName:@"arrow.counterclockwise" accessibilityDescription:nil];
            self.replay.imagePosition=NSImageLeading;
            self.replay.toolTip=@"Replay the whale and dolphins from the start of the ocean track";
            [box.contentView addSubview:self.replay];
        }
    }
    self.switches=toggles;self.speakers=speakers;self.levels=levels;
    NSButton *more=[NSButton buttonWithTitle:@"Options…" target:self action:@selector(more:)];
    more.frame=NSMakeRect(16,14,106,32);
    [body addSubview:more];
    NSButton *done=[NSButton buttonWithTitle:@"Done" target:self.chooser action:@selector(performClose:)];
    done.frame=NSMakeRect(324,14,90,32);
    done.keyEquivalent=@"\r";
    [body addSubview:done];
}
-(void)syncSwitches {
    for(NSSwitch *toggle in self.switches){
        NSInteger i=toggle.tag;
        Habitat *h=self.worlds[i];
        BOOL active=h.panel.visible;
        toggle.state=active?NSControlStateValueOn:NSControlStateValueOff;
        NSButton *button=self.speakers[i];
        NSString *action=[NSString stringWithFormat:@"%@ %@",h.audible?@"Mute":@"Play sound for",h.name];
        button.image=[NSImage imageWithSystemSymbolName:h.audible?@"speaker.wave.2.fill":@"speaker.slash.fill" accessibilityDescription:action];
        button.contentTintColor=h.audible?NSColor.controlAccentColor:NSColor.secondaryLabelColor;
        [button setAccessibilityLabel:action];
        button.toolTip=action;
        button.enabled=active;
        self.levels[i].floatValue=h.volume;
        self.levels[i].enabled=active;
    }
    self.replay.enabled=self.worlds.lastObject.panel.visible && !paused;
}
-(void)sound:(NSButton *)sender {
    Habitat *h=self.worlds[sender.tag];
    h.audible=!h.audible;
    [h updateSound];
    [settings setBool:h.audible forKey:[h.name stringByAppendingString:@"Sound"]];
    [self syncSwitches];
}
-(void)volume:(NSSlider *)sender {
    Habitat *h=self.worlds[sender.tag];
    h.volume=sender.floatValue;
    [settings setFloat:h.volume forKey:[h.name stringByAppendingString:@"Volume"]];
    if(!h.audible){
        h.audible=YES;
        [h updateSound];
        [settings setBool:h.audible forKey:[h.name stringByAppendingString:@"Sound"]];
        [self syncSwitches];
    }else [h updateSound];
}
-(void)replay:(id)sender { [self.worlds.lastObject replayPassage:nil]; }
-(void)toggleWidget:(NSSwitch *)sender {
    Habitat *world=self.worlds[sender.tag];
    if(world.panel.visible!=(sender.state==NSControlStateValueOn)) [world showHide:sender];
    [self syncSwitches];
}
-(void)more:(NSButton *)sender {
    NSMenu *menu=[[NSMenu alloc] initWithTitle:@"Options"];
    [self menuNeedsUpdate:menu];
    [menu popUpMenuPositioningItem:nil atLocation:NSMakePoint(0,0) inView:sender];
}
-(void)choose:(id)sender {
    if(!self.worlds)return;
    [self syncSwitches];
    [NSApp activateIgnoringOtherApps:YES];
    [self.chooser makeKeyAndOrderFront:nil];
}
-(BOOL)applicationShouldHandleReopen:(NSApplication *)app hasVisibleWindows:(BOOL)visible {
    [self choose:nil];
    return NO;
}
-(void)applicationDidFinishLaunching:(NSNotification*)note{
    settings=NSUserDefaults.standardUserDefaults;
    // Retain the previous draft’s layout and motion settings.
    if(![settings boolForKey:@"MigratedPassage"]){
        NSString *oldID=@"local.underglass.chooser";
        NSDictionary *old=[settings persistentDomainForName:oldID];
        for(NSString *key in @[@"Río Verde",@"Sunlit Reef",@"Locked",@"Río VerdeHidden",@"Sunlit ReefHidden",@"Breeze",@"Current"]){
            if(old[key])[settings setObject:old[key] forKey:key];
        }
        for(NSRunningApplication *prior in [NSRunningApplication runningApplicationsWithBundleIdentifier:oldID]){
            if([prior.executableURL.lastPathComponent isEqualToString:@"UnderGlass"]) [prior terminate];
        }
        [settings setBool:YES forKey:@"MigratedPassage"];
    }
    [settings registerDefaults:@{@"Breeze":@100,@"Current":@100}];
    wind=[settings integerForKey:@"Breeze"]*.01f;
    flow=[settings integerForKey:@"Current"]*.01f;
    locked=[settings boolForKey:@"Locked"];
    [self buildChooser];
    Habitat *reef=[[Habitat alloc] initForSea:YES];
    self.worlds=@[[[Habitat alloc] initForSea:NO],reef];
    self.status=[NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
    self.status.button.image=[NSImage imageWithSystemSymbolName:@"leaf.circle" accessibilityDescription:@"Under Glass"];
    if(!self.status.button.image)self.status.button.title=@"UG";
    self.status.button.toolTip=@"Under Glass";
    NSMenu *menu=[[NSMenu alloc] initWithTitle:@"Under Glass"];menu.delegate=self;
    self.status.menu=menu;
    [self menuNeedsUpdate:menu];
    [self startClock];
    [self choose:nil];
}
-(void)startClock {
    [self.timer invalidate];
    for(Habitat *h in self.worlds)[h updateSound];
    [self syncSwitches];
    if(paused)return;
    self.timer=[NSTimer timerWithTimeInterval:1./30 repeats:YES block:^(NSTimer *timer){
        for(Habitat *view in self.worlds)[view tick:NO];
    }];
    self.timer.tolerance=.002;
    [NSRunLoop.mainRunLoop addTimer:self.timer forMode:NSRunLoopCommonModes];
}
-(void)menuNeedsUpdate:(NSMenu*)m {
    [m removeAllItems];
    if(m==self.status.menu)entry(m,@"Choose Widgets…",self,@selector(choose:));
    for(Habitat *h in self.worlds){
        NSMenuItem *item=entry(m,h.name,nil,NULL);
        item.submenu=h.options;
        item.state=h.panel.visible?NSControlStateValueOn:NSControlStateValueOff;
    }
    [m addItem:NSMenuItem.separatorItem];
    NSMenu *speed=[[NSMenu alloc] initWithTitle:@"Jungle Breeze"];
    for(NSNumber *strength in @[@50,@100,@145]){
        NSInteger value=strength.integerValue;
        NSString *name=value==50?@"Light":(value==100?@"Gentle":@"Breezy");
        NSMenuItem *option=entry(speed,name,self,@selector(changeWind:));
        option.tag=value;
        option.state=lround(wind*100)==value?NSControlStateValueOn:NSControlStateValueOff;
    }
    entry(m,@"Jungle Breeze",nil,NULL).submenu=speed;
    NSMenu *water=[[NSMenu alloc] initWithTitle:@"Reef Current"];
    for(NSNumber *strength in @[@50,@100,@145]){
        NSInteger value=strength.integerValue;
        NSString *name=value==50?@"Light":(value==100?@"Gentle":@"Strong");
        NSMenuItem *option=entry(water,name,self,@selector(changeFlow:));
        option.tag=value;
        option.state=lround(flow*100)==value?NSControlStateValueOn:NSControlStateValueOff;
    }
    entry(m,@"Reef Current",nil,NULL).submenu=water;
    entry(m,paused?@"Resume Animation":@"Pause Animation",self,@selector(pause:));
    entry(m,@"Click Through",self,@selector(lock:)).state=locked?NSControlStateValueOn:NSControlStateValueOff;
    entry(m,@"Float Above Windows",self,@selector(floatWindows:)).state=floating?NSControlStateValueOn:NSControlStateValueOff;
    entry(m,@"Reset Both Widgets",self,@selector(reset:));
    [m addItem:NSMenuItem.separatorItem];
    entry(m,@"Quit Under Glass",NSApp,@selector(terminate:)).keyEquivalent=@"q";
}
-(void)changeWind:(NSMenuItem*)item{
    wind=item.tag*.01f;
    [settings setInteger:item.tag forKey:@"Breeze"];
    if(paused)[self.worlds.firstObject tick:YES];
}
-(void)changeFlow:(NSMenuItem*)item{
    flow=item.tag*.01f;
    [settings setInteger:item.tag forKey:@"Current"];
    if(paused)[self.worlds.lastObject tick:YES];
}
-(void)pause:(id)s{paused=!paused;[self startClock];}
-(void)lock:(id)s{locked=!locked;[settings setBool:locked forKey:@"Locked"];for(Habitat *h in self.worlds)[h updateLevel];}
-(void)floatWindows:(id)s{floating=!floating;for(Habitat *h in self.worlds)[h updateLevel];}
-(void)reset:(id)s{
    flow=1;[settings setInteger:100 forKey:@"Current"];
    wind=1;[settings setInteger:100 forKey:@"Breeze"];locked=floating=paused=NO;[settings setBool:NO forKey:@"Locked"];
    for(Habitat *h in self.worlds){
        [h updateLevel];[h reset];
        if(!h.panel.visible)[h showHide:nil];
        [h tick:YES];
    }
    [self startClock];
}
-(void)applicationDidChangeScreenParameters:(NSNotification*)note{
    for(Habitat *h in self.worlds){
        [h.panel setFrame:constrain(h.panel.frame) display:YES];[h tick:YES];[h save];
    }
}
@end
int main(int argc,char **argv){
    @autoreleasepool{
        NSApplication *app=NSApplication.sharedApplication;
        [app setActivationPolicy:NSApplicationActivationPolicyAccessory];
        Keeper *keeper=[Keeper new];app.delegate=keeper;
        [app run];
        return keeper?0:1;
    }
}

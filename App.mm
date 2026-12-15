#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import <AVFAudio/AVFAudio.h>
#include "Texture.hpp"
#include "Solar/Scene.hpp"
#include "Lodge.hpp"
#import "LodgeAudio.h"
#include <memory>

typedef NS_ENUM(NSInteger, HabitatKind) { Jungle, Reef, SolarSystem, Snowfall, HabitatCount };
static NSArray<NSNumber *> *rates(){return @[@25,@50,@100,@200,@400,@800];}
static NSString *multiplier(NSInteger value){return [NSString stringWithFormat:@"%g×",value/100.];}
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
@property(strong) NSButton *musicReplay;
@property(strong) NSButton *mixerButton;
@property(strong) NSPanel *mixer;
@property(strong) NSArray<NSButton *> *channelButtons;
@property(strong) NSArray<NSSlider *> *channelLevels;
@property(strong) NSArray<NSTextField *> *channelValues;
-(void)showMixer:(id)sender;
-(void)syncMixer;
@property(strong) NSPopUpButton *speedControl;
@property(strong) NSPopUpButton *spinControl;
-(void)choose:(id)sender;
-(void)syncSwitches;
@end

@interface Habitat : NSView {
    std::unique_ptr<glass::World> world;
    std::unique_ptr<solar::Scene> systemScene;
    std::unique_ptr<glass::Lodge> cabin;
    solar::Playback playback;
    HabitatKind kind;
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
@property(strong) LodgeAudio *mix;
@property float volume;
-(void)updateSound;
-(void)replayPassage:(id)sender;
-(instancetype)initForKind:(HabitatKind)type;
-(void)tick:(BOOL)force;
-(void)reset;
-(void)updateLevel;
-(NSMenu *)options;
-(void)save;
-(void)changeSpeed:(id)sender;
-(void)changeSpin:(id)sender;
-(NSInteger)solarSpeed;
-(NSInteger)solarSpin;
@end

@implementation Habitat
-(instancetype)initForKind:(HabitatKind)type {
    if((self=[super initWithFrame:NSMakeRect(0,0,268,268)])){
        kind=type;
        sea=kind==Reef;
        self.name=@[@"Río Verde",@"Sunlit Reef",@"Solar System",@"Snowfall Lodge"][kind];
        if(kind==Snowfall)self.mix=[[LodgeAudio alloc] initWithSettings:settings];
        if(kind==SolarSystem){
            NSInteger speed=[settings integerForKey:@"SolarSpeed"];
            NSInteger spin=[settings integerForKey:@"SolarSpin"];
            if([rates() containsObject:@(speed)])playback.speed=(int)speed;
            if([rates() containsObject:@(spin)])playback.spin=(int)spin;
            playback.low=[settings boolForKey:@"SolarLow"];
            playback.guides=[settings boolForKey:@"SolarGuides"];
        }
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
        if(NSWidth(frame)>=160 && NSWidth(frame)<=((kind==SolarSystem || kind==Snowfall)?560:540) && NSWidth(frame)==NSHeight(frame))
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
    if(kind==SolarSystem){
        d=MIN(460,MIN(NSWidth(area)-48,NSHeight(area)-44));
        f=NSMakeRect(NSMaxX(area)-24-d,NSMaxY(area)-22-d,d,d);
    }else if(kind==Snowfall){
        CGFloat room=NSWidth(area)-d-460-80;
        CGFloat mid=NSMidX(area)+(d-460)/2;
        d=MIN(NSHeight(area)-44,room>=460?460:room>=360?360:room>=286?286:220);
        f=NSMakeRect(floor(mid-d/2),floor(NSMidY(area)-d/2),d,d);
    }
    [self.panel setFrame:constrain(f) display:YES];[self save];
}
-(void)updateLevel {
    self.panel.level=floating?NSFloatingWindowLevel:CGWindowLevelForKey(kCGDesktopIconWindowLevelKey)+1;
    self.panel.ignoresMouseEvents=locked;
}
// Keep the passage clock separate from fish and coral motion. A sound restart
// can cue the visitors without jumping the whole scene back to its first frame.
-(void)updateSound {
    if(kind==Snowfall){
        if(![self.mix update:self.audible && self.panel.visible volume:self.volume paused:paused]){
            self.audible=NO;
            [settings setBool:NO forKey:[self.name stringByAppendingString:@"Sound"]];
        }
        return;
    }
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
        NSString *track=@[@"Rainforest",@"Ocean",@"Solar"][kind];
        NSURL *url=[NSBundle.mainBundle URLForResource:track withExtension:@"wav"];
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
    [ambience setVolume:self.volume fadeDuration:kind==SolarSystem?.65:.32];
}
// Planetary motion has its own clocks. Restarting the music leaves them alone.
-(void)replayPassage:(id)sender {
    [ambience pause];
    cue=0;
    [self updateSound];
    [self tick:YES];
}
-(void)tick:(BOOL)force {
    CFTimeInterval now=CACurrentMediaTime();
    double dt=MIN(now-last,.08);last=now;
    if(!self.panel.visible || (!force && (paused || !(self.panel.occlusionState & NSWindowOcclusionStateVisible))))return;
    int n=std::clamp(int(ceil(self.bounds.size.width*self.panel.backingScaleFactor)),180,(kind==SolarSystem || kind==Snowfall)?1120:1024);
    auto data=CFDataCreateMutable(NULL,n*n*4);
    CFDataSetLength(data,n*n*4);
    if(kind==Snowfall){
        if(!cabin || cabin->n!=n){
            NSString *file=[NSBundle.mainBundle pathForResource:@"lodge" ofType:@"png"];
            cabin=std::make_unique<glass::Lodge>(n,file.fileSystemRepresentation);
        }
        if(!paused && !force)elapsed+=dt;
        cabin->frame((glass::Pixel*)CFDataGetMutableBytePtr(data),elapsed);
    }else if(kind==SolarSystem){
        if(!systemScene){
            NSString *maps=[NSBundle.mainBundle.resourcePath stringByAppendingPathComponent:@"Maps"];
            systemScene=std::make_unique<solar::Scene>(maps.fileSystemRepresentation);
        }
        if(!paused && !force)playback.advance(dt);
        systemScene->render((solar::P*)CFDataGetMutableBytePtr(data),n,playback);
    }else{
        if(!paused){
            elapsed+=dt;
            if(self.audible && ambience.playing)cue=ambience.currentTime;
            else if(self.panel.visible)cue=fmod(cue+dt,150.);
        }
        if(!world||world->n!=n){
            world=std::make_unique<glass::World>(n);
            NSString *path=[NSBundle.mainBundle pathForResource:sea?@"tide":@"river" ofType:@"png"];
            glass::texture(*world,path.fileSystemRepresentation);
            if(!sea)glass::loadFrog(*world,[NSBundle.mainBundle pathForResource:@"frog" ofType:@"png"].fileSystemRepresentation);
        }
        world->breeze=force?wind:world->breeze+(wind-world->breeze)*std::min(1.0,dt*4);
        world->current=force?flow:world->current+(flow-world->current)*std::min(1.0,dt*3);
        world->oceanTime=cue;
        world->frame((glass::Pixel*)CFDataGetMutableBytePtr(data),sea,elapsed,elapsed-eventTime,tap.x,tap.y);
    }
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
    if(wasVisible){[self.panel orderOut:nil];systemScene.reset();cabin.reset();}
    else {[self.panel orderFrontRegardless];[self tick:YES];}
    [self updateSound];
    [settings setBool:wasVisible forKey:[self.name stringByAppendingString:@"Hidden"]];
    Keeper *keeper=(Keeper *)NSApp.delegate;
    [keeper syncSwitches];
    for(Habitat *widget in keeper.worlds)if(widget.panel.visible)return;
    [keeper choose:nil];
}
-(NSInteger)solarSpeed{return playback.speed;}
-(NSInteger)solarSpin{return playback.spin;}
-(void)storePlayback {
    [settings setInteger:playback.speed forKey:@"SolarSpeed"];
    [settings setInteger:playback.spin forKey:@"SolarSpin"];
    [settings setBool:playback.low forKey:@"SolarLow"];
    [settings setBool:playback.guides forKey:@"SolarGuides"];
    [(Keeper*)NSApp.delegate syncSwitches];
}
-(void)changeSpeed:(id)sender {
    playback.speed=(int)[sender tag];
    [self storePlayback];
}
-(void)changeSpin:(id)sender {
    playback.spin=(int)[sender tag];
    [self storePlayback];
}
-(void)paths:(id)sender {
    playback.guides=!playback.guides;[self storePlayback];
    if(self.panel.visible)[self tick:YES];
}
-(void)angle:(id)sender {
    playback.low=!playback.low;[self storePlayback];
    if(self.panel.visible)[self tick:YES];
}
-(void)rewind:(id)sender {
    playback.rewind();
    if(self.panel.visible)[self tick:YES];
}
-(void)resetSolar {
    playback=solar::Playback{};[self storePlayback];
}
-(void)solarCredits:(id)sender{
    NSAlert *alert=[NSAlert new];
    alert.messageText=@"Solar System";
    NSString *path=[NSBundle.mainBundle pathForResource:@"SolarCredits" ofType:@"txt"];
    alert.informativeText=[NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:nil];
    [NSApp activateIgnoringOtherApps:YES];[alert runModal];
}
-(void)addPlaybackItems:(NSMenu*)m {
    for(BOOL spin : {NO,YES}){
        NSMenu *choices=[NSMenu new];
        for(NSNumber *rate in rates()){
            NSMenuItem *i=entry(choices,multiplier(rate.integerValue),self,spin?@selector(changeSpin:):@selector(changeSpeed:));
            i.tag=rate.integerValue;
            i.state=i.tag==(spin?playback.spin:playback.speed)?NSControlStateValueOn:NSControlStateValueOff;
        }
        entry(m,spin?@"Axial Spin Multiplier":@"Animation Speed",nil,NULL).submenu=choices;
    }
    entry(m,@"Show Orbit Lines",self,@selector(paths:)).state=playback.guides?NSControlStateValueOn:NSControlStateValueOff;
    entry(m,@"Lower Viewing Angle",self,@selector(angle:)).state=playback.low?NSControlStateValueOn:NSControlStateValueOff;
    entry(m,@"Return to Opening View",self,@selector(rewind:));
    entry(m,@"About Solar System…",self,@selector(solarCredits:));
}
-(void)toggleSound:(id)sender {
    self.audible=!self.audible;
    [self updateSound];
    [settings setBool:self.audible forKey:[self.name stringByAppendingString:@"Sound"]];
    [(Keeper*)NSApp.delegate syncSwitches];
}
-(NSMenu*)options {
    NSMenu *m=[[NSMenu alloc] initWithTitle:self.name];
    entry(m,self.panel.visible?@"Hide":@"Show",self,@selector(showHide:));
    if(sea && self.panel.visible && !paused)entry(m,@"Replay Whale & Dolphins",self,@selector(replayPassage:));
    [m addItem:NSMenuItem.separatorItem];
    if(kind==SolarSystem){
        if(self.panel.visible){
            entry(m,self.audible?@"Mute Music":@"Play Far Side of Dawn",self,@selector(toggleSound:));
            if(self.audible && !paused)entry(m,@"Restart Music",self,@selector(replayPassage:));
            [m addItem:NSMenuItem.separatorItem];
        }
        [self addPlaybackItems:m];
        [m addItem:NSMenuItem.separatorItem];
    }
    if(kind==Snowfall && self.panel.visible){
        entry(m,self.audible?@"Mute Lodge":@"Play Lodge",self,@selector(toggleSound:));
        entry(m,@"Sound Mixer…",NSApp.delegate,@selector(showMixer:));
        [m addItem:NSMenuItem.separatorItem];
    }
    NSArray *sizes=(kind==SolarSystem || kind==Snowfall)?@[@220,@286,@360,@460,@560]:@[@184,@232,@286,@360,@460];
    for(NSNumber *size in sizes){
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
-(void)showMixer:(id)sender {
    if(!self.mixer){
        self.mixer=[[NSPanel alloc] initWithContentRect:NSMakeRect(0,0,388,274)
            styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
        self.mixer.title=@"Snowfall Lodge";
        self.mixer.releasedWhenClosed=NO;
        self.mixer.hidesOnDeactivate=YES;
        self.mixer.floatingPanel=YES;
        self.mixer.collectionBehavior=NSWindowCollectionBehaviorMoveToActiveSpace;
        NSView *body=self.mixer.contentView;
        NSMutableArray *buttons=[NSMutableArray array],*sliders=[NSMutableArray array],*values=[NSMutableArray array];
        // The last index represents the same master control as the chooser.
        for(NSInteger i=0;i<=LodgeChannelCount;i++){
            BOOL master=i==LodgeChannelCount;
            NSString *name=master?@"Master":channelName(i);
            CGFloat y=master?230:174-45*i;
            NSButton *button=[NSButton buttonWithTitle:@"" target:self action:@selector(mixMute:)];
            button.frame=NSMakeRect(14,y-14,32,28);
            button.bordered=NO;
            button.tag=i;
            label(body,name,NSMakeRect(51,y-10,68,20),14,master?NSFontWeightSemibold:NSFontWeightRegular,NSColor.labelColor);
            NSSlider *slider=[NSSlider sliderWithValue:50 minValue:master?1:0 maxValue:100 target:self action:@selector(mixLevel:)];
            slider.frame=NSMakeRect(119,y-11,193,22);
            slider.continuous=YES;
            slider.tag=i;
            [slider setAccessibilityLabel:[name stringByAppendingString:@" volume"]];
            if(i==Song)slider.toolTip=@"Silent Night";
            NSTextField *value=[NSTextField labelWithString:@""];
            value.frame=NSMakeRect(315,y-9,53,18);
            value.font=[NSFont monospacedDigitSystemFontOfSize:13 weight:NSFontWeightRegular];
            value.textColor=NSColor.secondaryLabelColor;
            value.alignment=NSTextAlignmentRight;
            [body addSubview:button];[buttons addObject:button];
            [body addSubview:slider];[sliders addObject:slider];
            [body addSubview:value];[values addObject:value];
        }
        self.channelButtons=buttons;self.channelLevels=sliders;self.channelValues=values;
        NSBox *rule=[[NSBox alloc] initWithFrame:NSMakeRect(20,201,348,1)];
        rule.boxType=NSBoxSeparator;
        [body addSubview:rule];
        NSButton *reset=[NSButton buttonWithTitle:@"Reset Mix" target:self action:@selector(resetMix:)];
        reset.frame=NSMakeRect(13,13,110,32);
        reset.toolTip=@"Restore the three sound levels and keep the master volume";
        [body addSubview:reset];
        NSButton *done=[NSButton buttonWithTitle:@"Done" target:self.mixer action:@selector(performClose:)];
        done.frame=NSMakeRect(285,13,90,32);
        done.keyEquivalent=@"\r";
        [body addSubview:done];
        [self.mixer center];
    }
    [self syncMixer];
    [NSApp activateIgnoringOtherApps:YES];
    [self.mixer makeKeyAndOrderFront:nil];
}
-(void)syncMixer {
    if(!self.mixer)return;
    Habitat *h=self.worlds[Snowfall];
    for(NSInteger i=0;i<=LodgeChannelCount;i++){
        BOOL master=i==LodgeChannelCount;
        BOOL enabled=master?h.audible:[h.mix enabled:i];
        NSInteger level=master?lround(h.volume*100):[h.mix level:i];
        NSString *name=master?@"Snowfall Lodge":channelName(i);
        NSString *action=[NSString stringWithFormat:@"%@ %@",enabled?@"Mute":@"Unmute",name];
        NSButton *b=self.channelButtons[i];
        b.image=[NSImage imageWithSystemSymbolName:enabled?@"speaker.wave.2.fill":@"speaker.slash.fill" accessibilityDescription:action];
        b.imagePosition=NSImageOnly;
        b.contentTintColor=enabled?NSColor.controlAccentColor:NSColor.secondaryLabelColor;
        b.toolTip=action;
        [b setAccessibilityLabel:action];
        self.channelLevels[i].integerValue=level;
        self.channelLevels[i].alphaValue=enabled?1:.55;
        self.channelValues[i].stringValue=[NSString stringWithFormat:@"%ld%%",(long)level];
    }
}
-(void)mixMute:(NSButton*)sender {
    Habitat *h=self.worlds[Snowfall];
    NSInteger i=sender.tag;
    if(i==LodgeChannelCount){[h toggleSound:sender];return;}
    [h.mix setEnabled:![h.mix enabled:i] channel:i];
    [h updateSound];
    [self syncMixer];
}
-(void)mixLevel:(NSSlider*)sender {
    Habitat *h=self.worlds[Snowfall];
    NSInteger i=sender.tag,level=lround(sender.doubleValue);
    if(i==LodgeChannelCount){
        h.volume=level/100.f;
        [settings setFloat:h.volume forKey:[h.name stringByAppendingString:@"Volume"]];
    }else{
        [h.mix setLevel:level channel:i];
        if(level>0)[h.mix setEnabled:YES channel:i];
    }
    if(!h.audible && level>0)[h toggleSound:sender];
    else {[h updateSound];[self syncSwitches];}
}
-(void)resetMix:(id)sender {
    Habitat *h=self.worlds[Snowfall];
    [h.mix resetMix];
    [h updateSound];
    [self syncMixer];
}
-(void)buildChooser {
    self.chooser=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,430,626)
        styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
    self.chooser.title=@"Under Glass";
    self.chooser.releasedWhenClosed=NO;
    self.chooser.collectionBehavior=NSWindowCollectionBehaviorMoveToActiveSpace;
    self.chooser.level=NSFloatingWindowLevel;
    [self.chooser center];
    NSView *body=self.chooser.contentView;
    label(body,@"Desktop widgets",NSMakeRect(22,580,390,28),20,NSFontWeightSemibold,NSColor.labelColor);
    label(body,@"Choose which worlds appear on your desktop.",NSMakeRect(22,556,390,20),13,NSFontWeightRegular,NSColor.secondaryLabelColor);
    NSBox *box=[[NSBox alloc] initWithFrame:NSMakeRect(22,66,386,478)];
    box.boxType=NSBoxCustom;
    box.titlePosition=NSNoTitle;
    box.cornerRadius=12;
    box.borderWidth=1;
    box.borderColor=NSColor.separatorColor;
    box.fillColor=NSColor.controlBackgroundColor;
    box.contentViewMargins=NSZeroSize;
    [body addSubview:box];
    for(int row=1;row<HabitatCount;++row){
        NSBox *line=[[NSBox alloc] initWithFrame:NSMakeRect(94,row*110+(row>1?36:0),274,1)];
        line.boxType=NSBoxSeparator;
        [box.contentView addSubview:line];
    }
    NSMutableArray *toggles=[NSMutableArray array];
    NSMutableArray *speakers=[NSMutableArray array],*levels=[NSMutableArray array];
    for(int i=0;i<HabitatCount;++i){
        // Solar System has one additional row for the two motion controls.
        CGFloat y=(HabitatCount-1-i)*110+(i<=SolarSystem?36:0);
        NSString *name=self.worlds[i].name;
        NSString *kind=@[@"Tropical jungle",@"Aquarium",@"Far Side of Dawn",@"Christmas by the fire"][i];
        NSString *asset=@[@"river",@"tide",@"solar",@"lodge"][i];
        NSImageView *art=[[NSImageView alloc] initWithFrame:NSMakeRect(10,y+16-(i==SolarSystem?18:0),78,78)];
        art.image=[[NSImage alloc] initWithContentsOfFile:[NSBundle.mainBundle pathForResource:asset ofType:@"png"]];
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
        if(i==SolarSystem){
            for(int j=0;j<2;++j){
                NSString *title=j?@"Spin":@"Speed";
                CGFloat left=j?248:96;
                label(box.contentView,title,NSMakeRect(left,y-20,46,19),13,NSFontWeightRegular,NSColor.labelColor);
                NSPopUpButton *control=[[NSPopUpButton alloc] initWithFrame:NSMakeRect(left+(j?34:45),y-25,88,30) pullsDown:NO];
                for(NSNumber *rate in rates()){
                    [control addItemWithTitle:multiplier(rate.integerValue)];
                    control.lastItem.tag=rate.integerValue;
                }
                control.target=self;
                control.action=@selector(setSolarRate:);
                control.toolTip=j?@"Multiply axial rotation without changing the orbits":@"Change the speed of the whole Solar System";
                [control setAccessibilityLabel:j?@"Solar System axial spin multiplier":@"Solar System animation speed"];
                [box.contentView addSubview:control];
                if(j)self.spinControl=control;else self.speedControl=control;
            }
        }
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
        if(i==Snowfall){
            self.mixerButton=[NSButton buttonWithTitle:@"Mixer…" target:self action:@selector(showMixer:)];
            self.mixerButton.frame=NSMakeRect(280,y+11,92,32);
            self.mixerButton.toolTip=@"Adjust the fire, wind and Silent Night separately";
            [self.mixerButton setAccessibilityLabel:@"Snowfall Lodge sound mixer"];
            [box.contentView addSubview:self.mixerButton];
        }
        if(i==Reef || i==SolarSystem){
            NSButton *restart=[NSButton buttonWithTitle:@"Replay" target:self action:@selector(replay:)];
            restart.tag=i;
            restart.frame=NSMakeRect(280,y+11,92,32);
            restart.image=[NSImage imageWithSystemSymbolName:@"arrow.counterclockwise" accessibilityDescription:nil];
            restart.imagePosition=NSImageLeading;
            restart.toolTip=i==Reef?@"Replay the whale and dolphins from the start of the ocean track":@"Restart Far Side of Dawn without moving the planets";
            [restart setAccessibilityLabel:restart.toolTip];
            [box.contentView addSubview:restart];
            if(i==Reef)self.replay=restart;else self.musicReplay=restart;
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
-(void)setSolarRate:(NSPopUpButton*)sender {
    if(sender==self.speedControl)[self.worlds[SolarSystem] changeSpeed:sender.selectedItem];
    else [self.worlds[SolarSystem] changeSpin:sender.selectedItem];
}
-(void)syncSwitches {
    for(NSSwitch *toggle in self.switches){
        NSInteger i=toggle.tag;
        Habitat *h=self.worlds[i];
        BOOL active=h.panel.visible;
        toggle.state=active?NSControlStateValueOn:NSControlStateValueOff;
        if(i==SolarSystem){
            [self.speedControl selectItemWithTag:h.solarSpeed];
            [self.spinControl selectItemWithTag:h.solarSpin];
            self.speedControl.enabled=active;
            self.spinControl.enabled=active;
        }
        if(i==Snowfall){
            self.mixerButton.enabled=active;
            if(!active)[self.mixer orderOut:nil];
            else [self syncMixer];
        }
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
    self.replay.enabled=self.worlds[Reef].panel.visible && !paused;
    Habitat *solar=self.worlds[SolarSystem];
    self.musicReplay.enabled=solar.panel.visible && solar.audible && !paused;
}
-(void)sound:(NSButton *)sender {
    Habitat *h=self.worlds[sender.tag];
    [h toggleSound:sender];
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
    if(h.mix)[self syncMixer];
}
-(void)replay:(NSButton*)sender {
    Habitat *target=self.worlds[sender.tag==SolarSystem?SolarSystem:Reef];
    [target replayPassage:sender];
}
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
    [settings registerDefaults:@{@"Breeze":@100,@"Current":@100,@"SolarGuides":@YES}];
    wind=[settings integerForKey:@"Breeze"]*.01f;
    flow=[settings integerForKey:@"Current"]*.01f;
    locked=[settings boolForKey:@"Locked"];
    self.worlds=@[[[Habitat alloc] initForKind:Jungle],
                  [[Habitat alloc] initForKind:Reef],
                  [[Habitat alloc] initForKind:SolarSystem],
                  [[Habitat alloc] initForKind:Snowfall]];
    [self buildChooser];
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
    entry(m,@"Reset All Widgets",self,@selector(reset:));
    [m addItem:NSMenuItem.separatorItem];
    entry(m,@"Quit Under Glass",NSApp,@selector(terminate:)).keyEquivalent=@"q";
}
-(void)changeWind:(NSMenuItem*)item{
    wind=item.tag*.01f;
    [settings setInteger:item.tag forKey:@"Breeze"];
    if(paused)[self.worlds[Jungle] tick:YES];
}
-(void)changeFlow:(NSMenuItem*)item{
    flow=item.tag*.01f;
    [settings setInteger:item.tag forKey:@"Current"];
    if(paused)[self.worlds[Reef] tick:YES];
}
-(void)pause:(id)s{paused=!paused;[self startClock];}
-(void)lock:(id)s{locked=!locked;[settings setBool:locked forKey:@"Locked"];for(Habitat *h in self.worlds)[h updateLevel];}
-(void)floatWindows:(id)s{floating=!floating;for(Habitat *h in self.worlds)[h updateLevel];}
-(void)reset:(id)s{
    flow=1;[settings setInteger:100 forKey:@"Current"];
    wind=1;[settings setInteger:100 forKey:@"Breeze"];locked=floating=paused=NO;[settings setBool:NO forKey:@"Locked"];
    [self.worlds[SolarSystem] resetSolar];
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

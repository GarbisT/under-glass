#pragma once
#import <AVFAudio/AVFAudio.h>
#import <Foundation/Foundation.h>

// The three loops share a start time and a common pause point. Individual
// mutes leave their clocks running so the mix can change mid-phrase.
typedef NS_ENUM(NSInteger, LodgeChannel) { Logs, Draft, Song, LodgeChannelCount };
static NSString *channelName(NSInteger i){return @[@"Fire",@"Wind",@"Song"][i];}
static const NSInteger defaultMix[LodgeChannelCount]={100,54,48};

@interface LodgeAudio : NSObject {
    NSUserDefaults *preferences;
    NSArray<AVAudioPlayer *> *players;
    BOOL running;
    NSUInteger generation;
}
-(instancetype)initWithSettings:(NSUserDefaults*)defaults;
-(NSInteger)level:(NSInteger)i;
-(BOOL)enabled:(NSInteger)i;
-(void)setLevel:(NSInteger)value channel:(NSInteger)i;
-(void)setEnabled:(BOOL)value channel:(NSInteger)i;
-(void)resetMix;
-(BOOL)update:(BOOL)play volume:(float)master paused:(BOOL)paused;
@end

@implementation LodgeAudio
static NSString *levelKey(NSInteger i){return [@"LodgeLevel" stringByAppendingString:channelName(i)];}
static NSString *soundKey(NSInteger i){
    // Retain the previous Music checkbox preference on upgrade.
    return i==Song?@"LodgeMusic":[@"LodgeEnabled" stringByAppendingString:channelName(i)];
}
-(instancetype)initWithSettings:(NSUserDefaults*)defaults {
    if((self=[super init])){
        preferences=defaults;
        for(NSInteger i=0;i<LodgeChannelCount;i++)
            [preferences registerDefaults:@{levelKey(i):@(defaultMix[i]),soundKey(i):@YES}];
    }
    return self;
}
-(NSInteger)level:(NSInteger)i {return MIN(100,MAX(0,[preferences integerForKey:levelKey(i)]));}
-(BOOL)enabled:(NSInteger)i {return [preferences boolForKey:soundKey(i)];}
-(void)setLevel:(NSInteger)value channel:(NSInteger)i {
    [preferences setInteger:MIN(100,MAX(0,value)) forKey:levelKey(i)];
}
-(void)setEnabled:(BOOL)value channel:(NSInteger)i {
    [preferences setBool:value forKey:soundKey(i)];
}
-(void)resetMix {
    for(NSInteger i=0;i<LodgeChannelCount;i++){
        [self setLevel:defaultMix[i] channel:i];
        [self setEnabled:YES channel:i];
    }
}
-(BOOL)loadTracks {
    NSMutableArray *tracks=[NSMutableArray array];
    for(NSString *name in @[@"Hearth",@"WinterWind",@"Carols"]){
        NSURL *url=[NSBundle.mainBundle URLForResource:name withExtension:@"wav"];
        NSError *err=nil;
        AVAudioPlayer *p=url?[[AVAudioPlayer alloc] initWithContentsOfURL:url error:&err]:nil;
        p.numberOfLoops=-1;
        p.volume=0;
        if(![p prepareToPlay]){
            NSLog(@"Cannot load %@ audio (%@)",name,err);
            return NO;
        }
        [tracks addObject:p];
    }
    players=tracks;
    return YES;
}
-(void)pauseTracks {
    for(AVAudioPlayer *p in players)[p pause];
    running=NO;
}
-(BOOL)update:(BOOL)play volume:(float)master paused:(BOOL)paused {
    NSUInteger token=++generation;
    if(!play || paused){
        if(!running)return YES;
        if(paused)[self pauseTracks];
        else {
            for(AVAudioPlayer *p in players)[p setVolume:0 fadeDuration:.15];
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW,170*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
                if(token==self->generation)[self pauseTracks];
            });
        }
        return YES;
    }
    if(!players && ![self loadTracks])return NO;
    BOOL opening=!running;
    if(opening){
        NSTimeInterval position=players.firstObject.currentTime;
        for(AVAudioPlayer *p in players){
            p.volume=0;
            p.currentTime=position;
            [p prepareToPlay];
        }
        NSTimeInterval start=players.firstObject.deviceCurrentTime+.05;
        for(AVAudioPlayer *p in players){
            if(![p playAtTime:start]){
                [self pauseTracks];
                return NO;
            }
        }
        running=YES;
    }
    for(NSInteger i=0;i<LodgeChannelCount;i++){
        float gain=[self enabled:i]?master*[self level:i]/100.f:0;
        [players[i] setVolume:gain fadeDuration:opening?.35:.06];
    }
    return YES;
}
@end

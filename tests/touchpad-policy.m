// Hardware-free integration checks against the real AppDelegate state machine.
#import "../AlienFxTest/AppDelegate.m"
static NSMutableArray<NSNumber *> *touchpadWrites;
@implementation AlienFX_Bridge
+ (AlienFX_Bridge *)sharedManager { static AlienFX_Bridge *b; if (!b) b=[self new]; return b; }
- (BOOL)initAlienFx { return YES; }
- (BOOL)uninitAlienFx { return YES; }
- (BOOL)keyboardConnected { return YES; }
- (BOOL)chassisConnected { return YES; }
- (int)keyboardInitStatus { return 0; }
- (int)chassisInitStatus { return 0; }
- (BOOL)setKeyboardBrightness:(uint8_t)b { return YES; }
- (BOOL)setChassisBrightness:(uint8_t)b { return YES; }
- (BOOL)setTouchpadBrightness:(uint8_t)b { [touchpadWrites addObject:@(b)]; return YES; }
- (BOOL)setChassisSleepStateWithPowerBrightness:(uint8_t)b { return YES; }
- (BOOL)setPowerButtonBrightness:(uint8_t)b { return YES; }
@end
@interface PolicyDelegate : AppDelegate
@end
@implementation PolicyDelegate
- (void)writeStatusSnapshot {}
@end
static void check(BOOL ok, const char *name) { if(!ok){fprintf(stderr,"FAIL %s\n",name);exit(1);} printf("PASS %s\n",name); }
int main() { @autoreleasepool {
 touchpadWrites=[NSMutableArray array];
 AppDelegate *app=[PolicyDelegate new]; [app registerDefaults]; [app loadSavedState];
 app.desiredTouchpadBrightness=63; app.touchpadLightEnabled=YES;
 [app applyEffectiveBrightnessImmediate:YES]; check(touchpadWrites.lastObject.intValue==63,"independent startup brightness");
 app.desiredChassisBrightness=0; [app applyEffectiveBrightnessImmediate:YES];
 check(touchpadWrites.lastObject.intValue==63,"chassis off leaves touchpad independent");
 app.touchpadLightEnabled=NO; [app applyEffectiveBrightnessImmediate:YES];
 check(touchpadWrites.lastObject.intValue==0 && app.desiredTouchpadBrightness==63,"light off preserves saved intensity");
 app.touchpadLightEnabled=YES; app.activeProfile=kProfileOff; [app applyEffectiveBrightnessImmediate:YES];
 check(touchpadWrites.lastObject.intValue==0,"Lights Off preset includes touchpad");
 app.activeProfile=kProfileDaily; [app applyEffectiveBrightnessImmediate:YES];
 check(touchpadWrites.lastObject.intValue==63,"leaving Lights Off restores intensity");
 app.desiredTouchpadBrightness=80; [app applyEffectiveBrightnessImmediate:NO];
 [app screenDidSleep];
 [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.12]];
 check(touchpadWrites.lastObject.intValue==0,"queued slider write cannot relight sleeping display");
 app.displaySleeping=NO; [app applyEffectiveBrightnessImmediate:YES];
 check(touchpadWrites.lastObject.intValue==80,"display wake restores desired intensity");
 app.desiredTouchpadBrightness=20; [app applyEffectiveBrightnessImmediate:NO];
 [app computerSleep]; NSUInteger count=touchpadWrites.count;
 [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.12]];
 check(touchpadWrites.count==count,"no queued touchpad write after HID teardown");
 app.computerSleeping=NO;
 [NSUserDefaults.standardUserDefaults setVolatileDomain:@{@"BatteryProfileEnabled":@YES} forName:NSArgumentDomain];
 app.onBattery=YES; [app applyEffectiveBrightnessImmediate:YES];
 check(touchpadWrites.lastObject.intValue==0,"battery saver disables touchpad lighting");
 app.onBattery=NO; [app applyEffectiveBrightnessImmediate:YES];
 check(touchpadWrites.lastObject.intValue==20,"AC restore keeps independent brightness");
 return 0;
}}

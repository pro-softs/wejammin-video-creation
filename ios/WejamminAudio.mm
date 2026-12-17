// RCTCalendarModule.m
#import "WejamminAudio.h"
#import <React/RCTLog.h>
#import "NativeLib.hpp"

@implementation WejamminAudio

NativeLib nativeLib;

RCT_EXPORT_MODULE(WejamminAudio);
  
RCT_EXPORT_METHOD(initializeEngine: (double) sampleRate)
{
  nativeLib = NativeLib();
  nativeLib.initialize(sampleRate);
}

@end

#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

@interface PeachBridge : NSObject

+ (BOOL)initWithPcPath:(NSString *)pcPath datPath:(NSString *)datPath;
+ (void)stepFrameIntoRgba:(uint8_t *)outRgba
                 doorMask:(uint32_t)doorMask
                  bigMask:(uint32_t)bigMask
                sys1Clear:(uint8_t)sys1Clear
                sys2Clear:(uint8_t)sys2Clear;
+ (void)mixAudioLeft:(float *)outLeft
               right:(float *)outRight
              frames:(int32_t)frames
              volume:(float)volume
               muted:(BOOL)muted;
+ (void)saveNvram;
+ (void)shutdown;

@end

NS_ASSUME_NONNULL_END

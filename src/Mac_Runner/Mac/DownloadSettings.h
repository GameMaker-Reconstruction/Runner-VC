#ifndef __MAC_RUNNER_DOWNLOADSETTINGS_H__
#define __MAC_RUNNER_DOWNLOADSETTINGS_H__

// ============================================================================
// Mac_Runner/Mac/DownloadSettings.h
// Host IP / port preferences panel for remote game asset downloads.
// ============================================================================

#import <Cocoa/Cocoa.h>

@interface DownloadSettings : NSPanel
{
@public
    IBOutlet NSTextField* textIPAddress;
    IBOutlet NSTextField* textPort;
}

- (IBAction)pressOK:(id)sender;
- (void)showContents;
- (void)hideContents;

@end

#endif // __MAC_RUNNER_DOWNLOADSETTINGS_H__

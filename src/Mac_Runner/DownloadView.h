#ifndef __MAC_RUNNER_DOWNLOADVIEW_H__
#define __MAC_RUNNER_DOWNLOADVIEW_H__

// ============================================================================
// Mac_Runner/DownloadView.h
// Download progress panel for fetching GameAssetsMac.zip from the IDE host.
// ============================================================================

#import <Cocoa/Cocoa.h>

@interface DownloadView : NSPanel
{
@public
    IBOutlet NSTextField*         label;
    IBOutlet NSTextField*         message;
    IBOutlet NSProgressIndicator* progress;
}

- (id)initWithFrame:(NSRect)frame;
- (void)drawRect:(NSRect)dirtyRect;
- (IBAction)pressExit:(id)sender;
- (IBAction)pressChangeSettings:(id)sender;
- (void)mySetLabel:(NSString*)_label;
- (void)mySetMessage:(NSString*)_message;

@end

#endif // __MAC_RUNNER_DOWNLOADVIEW_H__

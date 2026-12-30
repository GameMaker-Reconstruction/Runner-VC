// ============================================================================
// Mac_Runner/DownloadView.m
// Download progress panel implementation.
// ============================================================================

#import "Mac_Runner/DownloadView.h"
#import "Mac_Runner/Mac/DownloadSettings.h"
#import "Mac_Runner/Mac_RunnerAppDelegate.h"

@implementation DownloadView

- (id)initWithFrame:(NSRect)frame
{
    (void)frame;
    return self;
}

- (void)drawRect:(NSRect)dirtyRect
{
    (void)dirtyRect;
}

- (IBAction)pressExit:(id)sender
{
    (void)sender;
    [[NSApplication sharedApplication] terminate:self];
}

- (IBAction)pressChangeSettings:(id)sender
{
    (void)sender;
    [macRunnerDelegate->downloadSettings showContents];
}

- (void)mySetLabel:(NSString*)_label
{
    [label setStringValue:_label];
}

- (void)mySetMessage:(NSString*)_message
{
    if (message != nil)
    {
        [message setStringValue:_message];
    }
}

@end

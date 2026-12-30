// ============================================================================
// Mac_Runner/Mac/DownloadSettings.m
// Host IP / port preferences panel implementation.
// ============================================================================

#import "Mac_Runner/Mac/DownloadSettings.h"
#import "Mac_Runner/Mac_RunnerAppDelegate.h"

@implementation DownloadSettings

- (IBAction)pressOK:(id)sender
{
    (void)sender;
    [[NSUserDefaults standardUserDefaults] setValue:[textIPAddress stringValue]
                                             forKey:@"host_ip_address_preference"];
    [[NSUserDefaults standardUserDefaults] setValue:[textPort stringValue]
                                             forKey:@"host_port_preference"];
    [[NSUserDefaults standardUserDefaults] synchronize];

    [self hideContents];
    [macRunnerDelegate restartDownload];
}

- (void)showContents
{
    NSString* pHost = [[NSUserDefaults standardUserDefaults] stringForKey:@"host_ip_address_preference"];
    NSString* pPort = [[NSUserDefaults standardUserDefaults] stringForKey:@"host_port_preference"];

    [textIPAddress setStringValue:pHost];
    [textPort setStringValue:pPort];

    [self setIsVisible:YES];
    [self makeKeyAndOrderFront:self];
    [self update];
}

- (void)hideContents
{
    [self setIsVisible:NO];
    [self orderOut:self];
    [self update];
}

@end

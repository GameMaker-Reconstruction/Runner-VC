#ifndef __MAC_RUNNER_LOGINPANEL_H__
#define __MAC_RUNNER_LOGINPANEL_H__

// ============================================================================
// Mac_Runner/LoginPanel.h
// Asynchronous login credentials dialog panel (get_login_async).
// ============================================================================

#import <Cocoa/Cocoa.h>

@interface LoginPanel : NSPanel
{
@public
    IBOutlet NSTextField* textUsername;
    IBOutlet NSTextField* textPassword;
}

- (IBAction)pressOK:(id)sender;
- (IBAction)pressCancel:(id)sender;
- (void)setUsername:(NSString*)_label;
- (void)setPassword:(NSString*)_label;

@end

#endif // __MAC_RUNNER_LOGINPANEL_H__

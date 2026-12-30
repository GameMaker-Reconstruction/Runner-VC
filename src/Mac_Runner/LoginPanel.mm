// ============================================================================
// Mac_Runner/LoginPanel.mm
// Asynchronous login credentials dialog panel implementation.
// ============================================================================

#include <string.h>

#import "Mac_Runner/LoginPanel.h"
#include "Files/Debug/InputQuery.h"

extern int g_idDialog;

@implementation LoginPanel

- (IBAction)pressOK:(id)sender
{
    (void)sender;
    if (g_idDialog >= 0)
    {
        NSString* result = [NSString stringWithFormat:@"%@#%@",
                            [textUsername stringValue],
                            [textPassword stringValue]];
        char* pResultString = strdup([result UTF8String]);
        int len = (int)strlen([[textUsername stringValue] UTF8String]);
        InputQuery::SetUserNamePassword(g_idDialog, len, pResultString);
        g_idDialog = -1;

        [self setIsVisible:NO];
        [self orderOut:self];
        [self update];
    }
}

- (IBAction)pressCancel:(id)sender
{
    (void)sender;
    if (g_idDialog >= 0)
    {
        char* pResultString = strdup("");
        InputQuery::SetUserNamePassword(g_idDialog, 0, pResultString);
        g_idDialog = -1;

        [self setIsVisible:NO];
        [self orderOut:self];
        [self update];
    }
}

- (void)setUsername:(NSString*)_label
{
    [textUsername setStringValue:_label];
}

- (void)setPassword:(NSString*)_label
{
    [textPassword setStringValue:_label];
}

@end

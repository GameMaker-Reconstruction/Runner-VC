#ifndef __MAC_RUNNER_MESSAGEVIEW_H__
#define __MAC_RUNNER_MESSAGEVIEW_H__

// ============================================================================
// Mac_Runner/MessageView.h
// Text input dialog panel (get_string / get_string_async).
// ============================================================================

#include <stdbool.h>

#ifdef __OBJC__
#import <Cocoa/Cocoa.h>

@interface MessageView : NSPanel
{
@public
    IBOutlet NSTextField* label;
    IBOutlet NSTextField* message;
}

- (id)initWithFrame:(NSRect)frame;
- (void)drawRect:(NSRect)dirtyRect;
- (IBAction)pressExit:(id)sender;
- (IBAction)pressOk:(id)sender;
- (void)mySetLabel:(NSString*)_label;
- (void)mySetMessage:(NSString*)_message;

@end
#endif // __OBJC__

#ifdef __cplusplus
extern "C" {
#endif

bool InputQueryVisible(void);
void SleepThread(void);
void DisplayMessageView(const char* _pCaption, const char* _pPrompt, const char* _pInitialValue);

#ifdef __cplusplus
}
#endif

#endif // __MAC_RUNNER_MESSAGEVIEW_H__

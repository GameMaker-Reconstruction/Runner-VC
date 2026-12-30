// ============================================================================
// Mac_Runner/MessageView.m
// Text input dialog panel and C bridge functions for InputQuery.
// ============================================================================

#import "Mac_Runner/MessageView.h"
#import "Mac_Runner/Mac_RunnerAppDelegate.h"

extern void InputQueryHandleReturn(const char* _pResult);

@implementation MessageView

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
    [[macRunnerDelegate messagePanel] setIsVisible:NO];
    InputQueryHandleReturn("");
}

- (IBAction)pressOk:(id)sender
{
    (void)sender;
    [[macRunnerDelegate messagePanel] setIsVisible:NO];
    const char* mess = [[message stringValue] UTF8String];
    InputQueryHandleReturn(mess);
}

- (void)mySetLabel:(NSString*)_label
{
    [label setStringValue:_label];
}

- (void)mySetMessage:(NSString*)_message
{
    [message setStringValue:_message];
}

@end

bool InputQueryVisible(void)
{
    if ([macRunnerDelegate messagePanel] == nil)
    {
        return false;
    }
    return [[macRunnerDelegate messagePanel] isVisible] != NO;
}

void SleepThread(void)
{
    [NSThread sleepForTimeInterval:0.01f];
}

void DisplayMessageView(const char* _pCaption, const char* _pPrompt, const char* _pInitialValue)
{
    (void)_pCaption;
    NSString* LabelName  = [NSString stringWithUTF8String:_pPrompt];
    NSString* PromptName = [NSString stringWithUTF8String:_pInitialValue];

    [[macRunnerDelegate messagePanel] mySetLabel:LabelName];
    [[macRunnerDelegate messagePanel] mySetMessage:PromptName];
    [[macRunnerDelegate messagePanel] setIsVisible:YES];
    [[macRunnerDelegate messagePanel] center];
    [[macRunnerDelegate messagePanel] update];
}

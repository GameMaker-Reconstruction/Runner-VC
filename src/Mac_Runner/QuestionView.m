// ============================================================================
// Mac_Runner/QuestionView.m
// Yes/No question dialog panel and C bridge functions for InputQuery.
// ============================================================================

#import "Mac_Runner/QuestionView.h"
#import "Mac_Runner/Mac_RunnerAppDelegate.h"

extern void InputQueryQuestionHandleReturn(bool _bYes);

@implementation QuestionView

- (IBAction)pressNo:(id)sender
{
    (void)sender;
    InputQueryQuestionHandleReturn(false);
    [[macRunnerDelegate questionPanel] setIsVisible:NO];
}

- (IBAction)pressOk:(id)sender
{
    (void)sender;
    InputQueryQuestionHandleReturn(true);
    [[macRunnerDelegate questionPanel] setIsVisible:NO];
}

- (void)mySetLabel:(NSString*)_label
{
    [label setStringValue:_label];
}

@end

bool QuestionQueryVisible(void)
{
    if ([macRunnerDelegate questionPanel] == nil)
    {
        return false;
    }
    return [[macRunnerDelegate questionPanel] isVisible] != NO;
}

void DisplayQuestionView(const char* _pPrompt)
{
    NSString* LabelName = [NSString stringWithUTF8String:_pPrompt];
    [[macRunnerDelegate questionPanel] mySetLabel:LabelName];
    [[macRunnerDelegate questionPanel] setIsVisible:YES];
    [[macRunnerDelegate questionPanel] center];
    [[macRunnerDelegate questionPanel] update];
}

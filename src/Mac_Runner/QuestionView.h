#ifndef __MAC_RUNNER_QUESTIONVIEW_H__
#define __MAC_RUNNER_QUESTIONVIEW_H__

// ============================================================================
// Mac_Runner/QuestionView.h
// Yes/No question dialog panel (show_question / show_question_async).
// ============================================================================

#include <stdbool.h>

#ifdef __OBJC__
#import <Cocoa/Cocoa.h>

@interface QuestionView : NSPanel
{
@public
    IBOutlet NSTextField* label;
}

- (IBAction)pressNo:(id)sender;
- (IBAction)pressOk:(id)sender;
- (void)mySetLabel:(NSString*)_label;

@end
#endif // __OBJC__

#ifdef __cplusplus
extern "C" {
#endif

bool QuestionQueryVisible(void);
void DisplayQuestionView(const char* _pPrompt);

#ifdef __cplusplus
}
#endif

#endif // __MAC_RUNNER_QUESTIONVIEW_H__

# Krimble: Batch Process button review

**Rule #1: Questions are not instructions.**

Batch Process is the first dialog in the button-by-button review. Its seven push buttons are:

| Button | Review |
| --- | --- |
| Save recipe… | Keep. Saves the current settings under a name or replaces a matching user recipe. |
| Delete | Keep. Only enabled for a user recipe; asks for confirmation before deleting it. |
| Choose Pictures and Start… | Shortened to **Start Batch…**. It still opens the picture picker first. Selecting pictures starts the batch; dismissing the picker does not. The tooltip explains this. |
| Settings as script | Shortened to **Generate Script**. It still replaces the script with one generated from the current recipe settings. The tooltip explains the replacement. |
| Help | Keep. Opens scripting help; the longer explanation belongs inside Help, not on its button. |
| Cancel | Keep. Enabled only while processing; stops the remaining work without deleting completed outputs. |
| Close | Keep. Closes the dialog when idle; disabled while processing. |

The long default view is a separate layout problem: the script editor and scripting controls occupy space even when scripting is off, and every format shows the animation guidance. A follow-up layout review should keep recipe, size, format and naming readily accessible, put scripting in Advanced, and leave the primary action visible. This caption pass does not restructure the dialog.

Qt offscreen checks passed for all seven captions, idle and scripted states, the picture picker callback, and generated script validity. No Android APK built.

## Remaining caption review queue

Source-audit candidates, not phone-confirmed problems: Brush Preset Settings; the Save Brush Preset thumbnail controls; Custom Pattern; SeExpr presets; the Android Welcome supporter button; the Text Tool's foreground color action. Existing function and accessibility text should be preserved. Do not treat this queue as an exhaustive list of runtime dialogs or translations.

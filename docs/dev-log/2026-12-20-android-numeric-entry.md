# Krimble: restore Android numeric entry

**Rule #1: Questions are not instructions.**

Reported on December 20, 2026. The Android .103 text-menu workaround made standard numeric fields nonfocusable and disabled their input method, and separately blocked editing in numeric sliders. Both restrictions carried into .104.

- Standard integer and decimal fields accept typing again; arrows still step the value. Controls explicitly marked arrow-only are unchanged.
- For a numeric slider, a stationary tap opens entry and explicitly requests the Android keyboard without changing the current value or selecting the full text. A drag past the platform threshold adjusts the slider without opening the keyboard. Leaving the target or cancelling the gesture does not start editing.
- Still suppress the widget Cut/Paste menu and double-tap text selection on Android numeric controls. No global change to regular text fields or desktop gestures.

## Verification

Eight compiled checks exercised the production gesture methods with test doubles: tap with jitter, drag, commit-on-release drag, displacement without move, release outside, double tap, read-only, and hidden-before-entry. Diff whitespace check passed. An Android Qt regression test covers decimal typing, slider drag, and integer typing. It has not been run on a phone. In the next authorized Android build, tap a plain number and a slider value, type and commit both, drag the slider, and check for native Cut/Paste UI. No APK or release published in this change.

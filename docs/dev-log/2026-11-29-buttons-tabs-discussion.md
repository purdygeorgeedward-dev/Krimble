# Buttons and tabs discussion — Nov 28–29 2026 (build 83 list), George and Claude

Saved at George's request: "Save this discussion in your notes." (Nov 29 2026 00:17 MST)

## Buttons (everywhere except Color Lab)
- Build 83: "Buttons are ugly shaded shit with no bevels."
- The Nov 28 Color Lab look was only in a demo copy, never in the code. Put in, then George: "Those were the ColorLab buttons." That look stays in Color Lab.
- Rounded box with bevel: "Those are ok."
- His curve reference (docs/krimble-refs/2026-11-26_1436_pill-button-curve-reference.jpg): "I provided an image with several examples of a curved corner, but the message you got from it was 'turn every button into a capsule' instead of 'use this curve on the corners'". "The corner curves were supposed to match that, but then we ended up with shaded grey capsules instead."
- Curve measured from the reference (37% of height): "No. Those are tiny" (both the curves and the buttons). Bigger, bigger again: "This just isn't working."
- Claude dropped the experiments on its own. George: "No. You don't make decisions. I do."
- "Just make rounded rectangles." Demo: "Those look like shit. Forget it. Just use outlines. Forget the bevels."
- "Turn the shaded hilight into a flat darker blue." Then: "Actually just match the menu hilight color." (#0b87dd)
- **Decision:** "That's easier. Cleaner. Use that. Don't forget. Apply to all user interface components except the color lab." "Ps is going in that direction anyway." Rounded outline, no fill, no bevel, no glow; selected or pressed: flat #0b87dd. Preview docs/krimble-refs/2026-11-29_0005_preview-buttons-outline-menublue.png.
- Layers select-all and reset: "Those new icon buttons are still ugly. Take off the outlines." (flat). Reset: "Make the reset button better. It's too insubstantial." → "Counter-clockwise." → "Make it two pieces like the previous version." → "Position it like the other one." → "I guess that will work. It's still ugly but I'm tired of messing with it."
- "No need to add a hilight version to those either." (Meaning asked; no answer yet.)

## Tabs
- Panel tabs: build 80's rules brought back ("We had a whole session about tabs and you threw it away").
- Dialog tabs (New, Preferences): "Unselected tab is darker than background." First fix: unselected = window color.
- **RULE SET IN STONE:** "Okay, STILL NOT REMEMBERING THE PREVIOUS DISCUSSION. Do not put a black line under the unselected tabs!!!!!! Write it as a rule set in stone."
- "Those are different hues." (Measured: all hue 236; asked which two look different.)
- "Make the tabs darker, then make the background even darker." Demo dialog_tabs4.png: unselected tabs #303247, dialog window #222336 (Blue-Gray values; every dialog's window gets darker). Then: "More space between tabs. Those look like different hues." "Or different saturation levels." (measured: window 37% vs tabs 32% saturation; all set to hue 236, 33%) "Looks bad. Remove bevels from unselected tabs." "Make unselected a little brighter. They look gray." "Better. Commit that." Final: unselected #373852 no edges, 6 units apart, dialog window #242536 (973rd).

## Working rules from this discussion
- "Don't commit anything until I agree." (00:15) — replaces the 00:13 "a demo means go".
- "Sometimes you show me something and I think you get it, but apparently there is a question implied."
- "You don't make decisions. I do."

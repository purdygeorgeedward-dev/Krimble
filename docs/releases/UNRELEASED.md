# Next Krimble Android build

Changes after 1.0.100-beta go below this line.

## Already in 1.0.100-beta

Build 1.0.100-beta (run #113, Dec 14, 2026, 10:20 PM MST; see [v1.0.100-beta.md](v1.0.100-beta.md)) included the changes below.

<!-- ## After 1.0.99-beta -->

### Darker menu outlines

All current color themes use a darker outline on menus, submenus, and the sides of the open menu title. Default Mauve and Blue use `#1B2134`; the other themes use a darker edge suited to their menu fill. Black and White keeps its existing frame. The selection highlight and shadows are unchanged. [Source change](https://github.com/purdygeorgeedward-dev/Krimble/commit/7e776110a7e591516c24a4bba448ed56b3077e0d). Verified the source on master; the change has not been built or tested on Android.

### Android panel tabs and drag docking

Dragging a detached panel onto a docked panel or its tab row now reaches the tab docking handler from the panel's title bar. The menu docking commands are unchanged. The selected tab uses the window fill; the inactive tabs use a darker fill and the strip behind them is lighter. Tabs have a one-pixel top highlight without the extra top gap or a base line, and a tabbed panel no longer adds a bevel across the seam. A Qt widget test checked tab colors and open bases at 339 and 720 logical pixels. Verify title-bar drag docking, tab switching, and the selected-tab seam on Android after building.

## Already in 1.0.99-beta

Build 1.0.99-beta (run #112, Dec 13, 2026, 11:36 PM MST; see [v1.0.99-beta.md](v1.0.99-beta.md)) included the changes below.

## Finger strokes start with Basic smoothing

On the Galaxy A26, K98 accepted continuous finger strokes, but they felt stiff. Changing **Brush → Tool Options → Brush Smoothing** to **Basic** made them feel smooth immediately with the existing brush preset. The specific mode selected before that switch was not logged. A saved smoothing choice could carry over across launches; replacing the brush preset was not needed to get a smooth stroke.

[The startup change](https://github.com/purdygeorgeedward-dev/Krimble/commit/9fe39833f18f55a382c1a0569ef4ca259ecc77ba) reapplies Basic on every full Android launch. Other modes remain available during the session. It does not reset the preset, size, opacity, or flow, and it does not change desktop behavior.

**Verify on the next Android build:** Open the Brush Tool Options and confirm Basic is selected. Choose a different smoothing mode, fully quit and relaunch, and confirm Basic returns. Then draw a slow S-curve with the same preset. A background/resume does not count as a new launch.

**Reference:** [Krita Manual: Brush Smoothing](https://docs.krita.org/en/reference_manual/tools/freehand_brush.html#smoothing).

## New Document button spacing

On Android, the Cancel and Create buttons now have 8 logical pixels of padding below them, without reducing their tap targets or changing their spacing. [Source change](https://github.com/purdygeorgeedward-dev/Krimble/commit/e40e26c98d4ed38a2e92456596b682aa54ede95d). A Qt layout reproduction passed at three narrow and wide sizes; verify on the phone after the next build.


## QuickAdjust uses the standard dialog style

The Android title bar is black, the body follows the current theme, and the six adjustment rows no longer use individual outlines. Reset, Cancel and OK use the standard button row. Preview and Keep as layers sit together above it, with the same adjustment behavior. [Source change](https://github.com/purdygeorgeedward-dev/Krimble/commit/1a86717cb7bef55d909a981f4111511955c49e82). The Qt layout reproduction verified the black title, usable slider widths, and button signals at 296, 339 and 640 logical pixels. Retest the actual Android dialog in the next build.


## Thinner Brightness/Contrast tracks

The Brightness and Contrast sliders now paint thinner tracks while keeping the same knob and touch geometry. Other sliders are unchanged. [Source change](https://github.com/purdygeorgeedward-dev/Krimble/commit/6fba1ac5e06582256c4a57ea194cabd05303c6a3). Qt checks covered both track styles; the Android build is still pending.

## Larger Brightness/Contrast buttons

Android’s compact Brightness/Contrast dialog now gives Reset, Cancel and OK at least 80 × 48 logical pixels, using the usual theme. Reset sits in the bottom row so Preview and Multiframe retain their room. [Source change](https://github.com/purdygeorgeedward-dev/Krimble/commit/66edfeb374044015017b2cadc63f2de9602c3928). The Qt form fit and all three buttons accepted clicks at 296, 339 and 640 logical pixels, with and without Multiframe; verify on the next Android build.

## Darker Blue menu outlines

The Blue theme now uses `#1B2134` for menu and submenu outlines and the sides of the open menu title. The blue selection highlight, shadows, and other themes are unchanged. [Source change](https://github.com/purdygeorgeedward-dev/Krimble/commit/c05343ea963a971f6b97da41af24b9376b99e4cd). Verify the open title and submenu edges in the next Android build.

**KRIMBLE**
Your Creative Companion

Krimble is a mobile-first graphics editing app for Android, with familiar industry-standard terminology, pro customizations, and touch screen oriented controls.

Krimble is open source software made with the assistance of Claude and ChatGPT.

**NEW IN 1.0.95 BETA**

**Version numbers**

This is build 95. The last release was 1.0.94 beta.

**Mixer scratchpad**

- The Mixer panel has its own surface for painting and mixing colors. **Paint** lays down the foreground color, **Blend** mixes paint already on the pad, **Sample** picks a new foreground color, and **Move** pans the pad.
- Size and Opacity control the Mixer brush. Undo, Redo, and Clear work on the scratchpad. **+ Color** saves the foreground color to the palette.

**Brush controls**

- The Brushes panel and the Brush tool’s long-press menu include Brush Reset. In the same long-press menu, **Pinch to Resize Brush** lets a two-finger gesture adjust the brush diameter.
- The Brushes panel has taller adjustment arrows and a simpler chooser toolbar. This build introduces a brush-stroke preview renderer for the preset list and grid. See the Android issue below.
- The Android brush outline uses a neutral color in place of the old magenta default. The touch outline clears after a stroke.

**Panels and menus**

- The Layers opacity control spans the panel, with layer settings beside the other controls at the bottom.
- The menu bar has a larger orange K and closer menu labels. Raised toolbox buttons have stronger highlights and deeper shadows.
- Brightness/Contrast opens in a smaller dialog with two adjustment sliders and a single title row. Its slider handles use the Quick Adjust design, and Color Lab’s maximum width follows its contents.

**Known issues**

- Brush previews can be blank and the Brushes panel can stop responding on Android. The default brush also misbehaved in phone testing.
- Dragging a floating panel may fail to dock it, and Attach Panel can stack panels without creating tabs.
- File → New needs more space below its buttons. Quick Adjust and Preferences have dark title backgrounds, and the Animation Curves title needs a left inset.
- SmartCompression controls can look crowded. The 3D Color Triangle can overlap its controls at narrow sizes and lacks reflections and shadows during rotation.
- Swatches Palette can enlarge its cells when resized. The HSV Triangle Color Picker entry may open a different selector.

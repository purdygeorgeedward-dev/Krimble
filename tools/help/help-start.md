# Krimble Help

Krimble is a graphics editor for Android phones and tablets, made from Krita and changed to work well with a finger. This help is inside the app: **Help > Krimble Help**. Use **Go to** to jump to a menu or topic, and **Find** to search for a command. Press Enter to move to the next match. On a narrow screen, **»** reveals menus that do not fit in the bar. A dim command usually needs an open image, an editable layer, or a selection. Optional plugins and other platforms can add commands. The diagrams explain what commands do; they are not screenshots.

## Moving around

- The **Hand** tool is the tool Krimble starts with: drag a finger to move the picture. Pick another tool from the toolbox when you want to draw, select or edit.
- Open pictures can occupy tabs or floating document windows. **Window > Switch to Tabs / Switch to Floating Windows** switches modes. In floating mode, drag a window by its title bar; the title bar buttons minimize, maximize and close it.
- **View > Rotation Gadget** and **View > Zoom Gadget** put a rotation control and a zoom slider on the bottom bar. Both are off until you turn them on.
- The bottom bar shows the picture's color kind and its size.

## Toolbox

- **One button, several tools.** Tools of the same kind share a button: the selection shapes, the lassos, the wands, the shapes, the fills, the pens, the transform tools, Blur with Smudge, the samplers and the type tools. A small triangle in the corner of a button marks a group.
- **Tap** a button to use the tool it shows. **Press and hold** it to open a flyout beside it, with the group's tools by picture and name. Tap one to pick it; tap anywhere else to close the flyout without changing anything.
- **The order, top to bottom:** Move, Marquee, Lasso, Magic Wand, Crop, Eyedropper, bandaid, Brush, stamp, Eraser, Gradient, Blur, Pen, Type, the arrow (Select Shapes), the shapes, Hand, Zoom, Transform, UNDO, and under them the foreground and background colors.
- Krimble starts with the **Hand** tool, so a finger on the picture moves it and changes nothing.
- For example, the **Blur** button holds Blur, Sharpen and Smudge, the **Eyedropper** button holds the Eyedropper, the Ruler, Reference Images and the Assistant, and the **Marquee** button holds the Rectangular, Elliptical and Hexagon selections. The **Type** button holds **Krimble Type** (the text window described below) and **Old Type**.
- The two healing tools have a button each: the **bandaid** and the **stamp** (tap **Set source**, then paint: it copies the texture from the source spot).
- **Blur** and **Sharpen** are brushes: they soften or sharpen only where you brush.
- **UNDO** is the last button: tap it to undo, press and hold it for Redo.
- **The toolbox menu:** press and hold the toolbox's handle (the bar with three lines). It has **Compact**, **Icon Size**, **Icon Style** (Full color or Silhouette), **Button Style** (Flat or Raised), **Layout**, **Orientation**, **Columns**, and **Dock**.
- **Docking:** in the toolbox menu, **Dock Left**, **Dock Right**, **Dock Top** and **Dock Bottom** put the toolbox on that side of the screen, and **Undock** makes it float. On the left or right it is a column as tall as the screen; at the top or bottom it is a row. A floating toolbox can also be dragged by its handle to an edge of the screen and let go there. **Dock by Dragging**, in the same menu, turns that off for the toolbox and every panel: they then stay wherever they are let go.
- **Columns** sets how many columns an upright toolbox uses, so that more tools fit.

## Type tool

![Use a corner to scale text, a side handle to set its box width, and the interior to move or reopen it](qrc:/krimble-help/type.png)

The **T** toolbox button is where you start; the main menu bar has no separate Type menu.

Pick the **T** tool and tap the picture where the text should go. The text window has four tabs:

- **Text**: type here. Below the box: the **font** (with a star to keep it as a favorite), the **size** in points, and the **color** (your recent colors, and an eyedropper that takes the foreground color). Then **B**old, *I*talic, <u>U</u>nderline, ~~S~~trikethrough, and **Aa**, which changes the capitals: UPPERCASE, lowercase, Title Case, Sentence case. Then the **alignment** (left, center, right, justify) and the **spacing**: letter spacing, line spacing, and **kerning at the cursor** (the **Tighter** and **Looser** buttons move the two letters at the cursor closer or farther apart).
- **Font**: search the fonts by name; **Favorites only** shows just your starred ones.
- **Style**: the text color: recent colors, **More colors...**, and **Use the foreground color**.
- **Layout**: the **text box width**. **No box** (0) keeps each line as you typed it. In a box the words wrap at the box's width; you can also draw a box by dragging a finger on the picture.

A preview shows the text as you change it. **OK** puts the text on the picture; **Cancel** leaves it; **Reset** puts the settings back. Held sideways, the window uses two columns.

After the text is on the picture, a **frame** appears around it: drag a **corner** to make the text bigger or smaller, drag a **side** handle to change the width of the text box, drag **inside** the frame to move the text, and **tap inside** it to open the window again.

Emoji (as plain black shapes) can be used in text.

## Multi-point gradients

1. Choose **Gradient**, then choose **Multi-point Path** or **Multi-point Spread** in **Tool Options**. Path blends along the points in the order you place them; Spread blends outward from each point.
2. Tap the canvas to add a point. Tap an existing point to select it, drag it to move it, or change the foreground color to recolor it.
3. **Apply** paints the preview onto the editable layer in one undo step. **Remove Point** deletes the selected point; **Clear** discards the pending points without painting. The regular gradient presets and **Add...** menu are available in the other gradient modes.

## Erasing: painting with transparency

- The **Eraser** tool (in the toolbox, after the stamp) is the brush that paints **transparency** instead of color. It uses the brush you have picked: its size, softness and opacity. Pick the Brush tool again to paint with color.
- Another way to the same: the **eraser switch** of the brush toolbar (the Retouch toolbar has one too; turn a toolbar on in **Window > Toolbars**). The Eraser tool turns this switch on while it is the tool, and puts it back as it was when you change tools.
- For erasing that you can change your mind about, add a **transparency mask** to the layer (**Layer > New > Layer Mask**) and paint on it: black hides, white shows.
- To clear a whole area: select it, then **Edit > Clear**.

## Selecting

- **Rectangle, Ellipse and Lasso** selections are made with one drag.
- **Polygonal Selection:** tap or drag to put down each point. The point stays where you lift your finger. To finish, drop a point on the **first point** (it rings when it is close enough), or tap **END**. While the polygon is being made, a bar at the bottom of the picture has three buttons: **Undo point** (takes back the last point), **END** (closes the polygon and makes the selection; it needs at least three points) and **Cancel** (throws the polygon away). On a narrow canvas the controls can stack so the labels remain visible. Changing to another tool throws an unfinished polygon away.
- **Select > Deselect** and **Edit > Undo** work on a finished selection as on any other change.

## Content-Aware Fill

Select the part you want to remove (with any selection tool), then choose **Edit > Fill > Content-Aware...**. Krimble fills the hole from the picture around it. It works best on plain or repeating backgrounds; on very busy pictures the fill can look soft.

## Hex maps and stars

- **View > Show > Hex** draws a pattern of hexagons over the picture, for making hex maps. It follows the zoom and is not part of the picture. **Hex Size...** sets the size of a hexagon (center to corner, in pixels), **Hex Lines...** sets the lines, and **Lock Hex Settings** keeps them from being changed by accident.
- **Layer > New > Hex Pattern...** puts the hexagons into the picture, on a vector layer, with the size, the line thickness and the color you choose. The lines stay sharp at any zoom.
- The **Hexagon Selection** tool is in the Marquee flyout of the toolbox.
- **Layer > New > Star...** makes a star on a new vector layer in the middle of the picture. It can be moved, scaled and turned afterward.

## Preferences

**Edit > Preferences...** has the settings, one page for each subject; pick a page from the list of pictures at the side. **Edit > Configure Shortcuts...** is for keyboards.

## Indexed Color and the retro palettes

**Image > Mode > Indexed Color...** limits a picture to a palette of colors, for pixel art and old-computer looks. Krimble comes with these palettes: Macintosh 8-bit (256 colors), VGA (256), CGA (16), Windows (16), EGA (64), Commodore 64, Game Boy, Amiga Workbench and Grayscale (16).

## Batch Process

**Image > Batch Process...** changes many pictures at once, and never changes the originals: the results are new files in **Pictures/Krimble/Batch** (or the folder a script names).

1. Pick a **recipe** from the list. The built-in recipes include WebP ones (lossless; quality 90; for the web; thumbnail) and JPG and PNG ones.
2. Change the settings if you like: **Size** (keep it, or set the longest side, the width or the height), **Format** (JPG, PNG, WebP lossless, WebP lossy), **Quality**, and a bit of **text to add to the end of the name** (`photo.png` becomes `photo-web.webp`).
3. **Save recipe...** keeps your settings under a name (marked with a star in the list); **Delete** removes one of yours.
4. **Choose Pictures and Start...**, pick the pictures, and wait for "Done". **Cancel** stops after the picture it is working on.

WebP is read and written **with its transparency**. An animated **GIF** or **WebP** stays an animation when it is saved as WebP (as JPG or PNG, only its first frame is saved). For more, such as saving every frame as its own picture, use a script.

For more than the settings can do, use a script.


# Krimble Help

Krimble is a graphics editor for Android phones and tablets, made from Krita and changed to work well with a finger. This help is inside the app: **Help > Krimble Help**. Use **Go to** to jump to a menu or topic, and **Find** to search for a command. Press Enter to move to the next match. On a narrow screen, **»** reveals menus that do not fit in the bar. A dim command usually needs an open image, an editable layer, or a selection. Optional plugins and other platforms can add commands. The diagrams explain what commands do; they are not screenshots.

## File menu

![Save the layered master, then export a separate delivery copy](qrc:/krimble-help/file.png)

- **New...** starts a document; set its dimensions, resolution and background. **Open...** opens an existing file. **Open as Layers...** brings several files into one image as separate layers. **Open Recent** reopens a recently used file.
- **Save** writes to the current file. Save the working master as **KRA** to keep editable layers, masks and other Krimble features. **Save As...** changes the working file's name, location or format. **Export As...** writes a separate delivery file without switching the document you are editing. **Export Options...** offers export controls; the available controls depend on the format.
- **PNG** is a good choice for a flat image with transparency; **JPEG** is for opaque images and reduces file size at the cost of detail; **WebP** can preserve transparency and can be lossless. A flat export is not a replacement for your KRA master.
- **Revert** reloads the saved file and discards changes since the last save. **Open as Untitled...** opens a working copy without making the source file its save destination.
- **File info...** displays document metadata, such as title and author.
- **Take Photo...** captures a picture using the device camera. **Share...** sends a JPEG or PNG copy through Android's share chooser. **A. I. Image gen** opens the configured image generator in your browser; it does not edit the document.
- **Close** closes this document; **Close All** closes the open documents; **Exit** quits Krimble. Save or inspect any unsaved-work prompt before confirming.

## HLG Import

This dialog opens for an HDR image encoded with Hybrid Log-Gamma (HLG), such as an HLG HEIF or AVIF file.

- **Apply HLG OOTF** converts scene light values to values intended for a display. Turn it off if your HDR workflow will apply that conversion later; Krimble still decodes the HLG image.
- **Gamma** shapes the contrast curve used in that conversion. Krimble defaults to **1.2**.
- **Brightness** is the assumed peak brightness of the target display, in nits (cd/m²). Krimble defaults to **1,000 nits**. It does not change your screen brightness.

If you do not have a specific HDR workflow, leave the checkbox on and keep the defaults.

## Edit menu

![A selection limits edits to part of the active layer](qrc:/krimble-help/edit.png)

- **Undo / Redo** step backward or forward through edits. **Cut / Copy / Paste** move or duplicate pixels (or selected shapes when working with vector objects). **Copy Merged** copies what the visible layers look like together, within the selection if there is one. **Paste Into** opens the Transform tool on clipboard pixels so you can position or resize them before applying. **Paste as New Image** opens the clipboard contents as a separate document.
- **Clear** removes editable contents from the selection or active layer; it does not just cancel marching ants. For that, use **Select > Deselect**. **Fill** uses **Foreground Color**, **Background Color** or **Pattern**. **Content-Aware...** estimates a replacement from neighboring pixels: select an unwanted object with a small margin first. **Stroke...** draws along the selection boundary.
- **Puppet Warp** reshapes an area using a cage. **Transform Scale** opens the interactive transform. **Transform** groups **Scale**, **Rotate**, **Skew**, **Perspective**, **Warp**, **Rotate 180°**, **Rotate 90° Clockwise**, **Rotate 90° Counter Clockwise**, **Flip Horizontal** and **Flip Vertical**. Select a layer or region first and apply the transform when satisfied.
- **Copy Layer Style / Paste Layer Style** transfer effects such as shadows or strokes, not the layer pixels. **Sample Color** picks a color from the screen; the optional **Sample Real Canvas** action samples canvas color. **Convert to Profile...** changes the image's color profile; unlike assigning a profile, conversion aims to preserve appearance.
- **Custom CMYK...** opens the app's custom CMYK settings. **Configure Shortcuts...** changes keyboard bindings; **Preferences...** changes application settings. If your build shows **Resources** here, use it to import resources, create a bundle or manage installed bundles.

## Image menu

![Image Size scales artwork; Canvas Size changes the frame; Crop removes the area outside the chosen frame](qrc:/krimble-help/image.png)

- **Quick Adjust...** combines **Brightness**, **Contrast**, **Saturation**, **Hue**, **Lightness** and **Vibrance**. Use **Preview** while comparing, **Reset** to start over, and **Keep as layers** to retain adjustable layers.
- **Mode > Color Mode** chooses the image's color model, channel depth and profile. **Indexed Color...** limits colors to a palette; useful for pixel art or a retro display.
- **Adjustments:** **Brightness/Contrast** changes lightness and separation; **Levels** sets black, midpoint and white; **Curves** remaps tone, optionally by channel; **Vibrance** changes color intensity selectively; **Hue/Saturation** (**HSV Adjustment**) shifts color and intensity; **Color Balance** adjusts casts; **Photo Filter** adds a tint. **Invert** reverses values; **Posterize** reduces tonal steps; **Threshold Filter** divides light and dark; **Gradient Map** remaps tones to a gradient; **Desaturate** removes color; **Match Color** (also shown as **Color Transfer**) adapts color from a reference. **Auto Tone** stretches each color channel independently; **Auto Contrast** stretches them together to preserve color relationships; **Auto Color** also corrects a cast in the midtones. Check the result before saving.
- **Image Size...** resamples the image and changes its pixel dimensions. **Resolution...** controls print density; compare the pixel dimensions before applying. **Canvas Size...** changes the frame without scaling the artwork. Choose the anchor, and on builds with the extension color well choose the fill for newly added space.
- **Rotate** includes interactive rotation, arbitrary angle, **90° CW**, **90° CCW**, **180°**, **Flip Horizontal**, and **Flip Vertical**. These alter image data or geometry. For a reversible change to what you see, use **View > Canvas Rotation** or **Mirror View** instead.
- **Crop** applies a crop. **Crop to Image Size** trims contents outside the current canvas; **Crop to Layer** sets the image to layer bounds; **Auto Crop...** finds the bounds automatically; **Crop to Selection** uses the current selection boundaries. Save a layered copy before throwing away edges.
- **Duplicate...** makes a separate image; **Shear...** slants it; **Offset...** wraps displaced pixels around the opposite edge for work like seamless textures. **Properties...** opens document image settings. **Purge Unused Data** releases redundant default pixels in the image’s storage without cropping painted content.
- **Split Image...** cuts the image into separate tiles; **Wavelet Decompose...** separates different sizes of detail for retouching; **Separate** splits the image into color channels. Plugin availability can vary.
- **Upscale...** enlarges 2×, 3× or 4× and can add a sharpening layer. **Batch Process...** applies a recipe to multiple files and writes new outputs. See **Batch Process** and **Krimble Script** below.

## Layer menu

![A layer mask changes visibility without erasing the underlying paint](qrc:/krimble-help/layer.png)

- **New** adds a regular **Layer** for paint; a **Group** to organize layers; a linked **Clone Layer**; a vector **Shape Layer**; an **Adjustment Layer** for an editable filter; a generated **Fill Layer**; or a linked **File Layer**.
- Also under **New**, **Layer Mask** is a transparency mask (black hides, white shows). **Filter Mask** restricts an editable effect to the layer; **Colorize Mask** helps fill line art using color hints; **Transform Mask** preserves an editable position or transform; **Selection Mask** stores a selection. **New Layer from Visible** captures a composite while retaining the originals. **Layer via Cut** and **Layer via Copy** move or copy selected pixels to a new layer. **Star...** and **Hex Pattern...** place editable vector artwork, rather than a guide.
- **Duplicate Layer...** copies the active layer. **Layer Style...** configures effects. **Style Presets** offers Drop Shadow, Inner Shadow, Outer Glow, Inner Glow, white or black Stroke, Bevel and Emboss, and Clear Style. **Cut / Copy / Paste** in this menu act on **layers**; the same words under Edit normally act on pixels or shapes.
- **Select Layers** selects **All Layers**, **Visible Layers**, **Invisible Layers**, **Locked Layers** or **Unlocked Layers** in the stack, not regions of pixels. **Group Layers** groups the current layers; **Create Clipping Group** sets up layers whose alpha is constrained by what is below them in the group; **Ungroup Layers** lifts them out again.
- **Transform** changes the selected layer or layers: **Layer Size...**, **Flip Horizontal**, **Flip Vertical**, **Rotate** (arbitrary angle, 90° CW, 90° CCW or 180°), **Shear Layer...** or **Offset Layer...**. **Transform All** applies flips, **Scale...**, **Rotate** (Angle, 90° Right, 90° Left or 180°), or **Shear...** across layers. Offsetting wraps pixels inside their frame; moving a layer does not.
- **Convert > Rasterize** makes a paint layer from editable source content. **To Transparency Mask**, **To Filter Mask**, **To Selection Mask** and **To File Layer** change the layer type. **To Animated Layer** converts a suitable group; **Color Profile...** converts the selected layer's colors. These commands depend on the type of layer selected.
- **Import/Export** saves a selected layer (**Export As...**), a vector layer (**Export as SVG...**), or multiple layers (**Export Layers...**), or adds a file with **Import Layer...**. **Import As** targets a **Paint Layer**, **Transparency Mask**, **Filter Mask** or **Selection Mask**.
- **Merge Down** combines the layer with the one below it; **Merge Visible** combines visible content; **Merge Selected Layers** targets the selected layers; **Merge Shape Layers** targets vector layers. **Flatten Layer** collapses the chosen layer with its children/effects; **Flatten Image** collapses the document. Keep the original KRA before merging or flattening for delivery.
- **Edit Metadata...** works on layer metadata. **Histogram** shows tone distribution. **Split > Split Alpha** can move alpha **Into Mask**, write split alpha, or **Save Merged**. **Split Layer** separates a layer by color; **Clones Array** makes repeated clones using configurable spacing.

## Select menu

![Replace, add, subtract and intersect change which pixels are selected](qrc:/krimble-help/select.png)

- **All** selects the entire canvas; **Deselect** clears the selection without erasing pixels; **Reselect** brings back the previous selection; **Inverse** swaps inside and outside.
- **Similar** finds matching areas; **Color Range...** selects by color. **Grow...** expands a selection; **Contract...** draws it inward; **Border...** creates a band around the edge; **Smooth** rounds small irregularities; **Feather...** softens the selection transition.
- **Transform Selection...** repositions or scales the selection rather than moving the picture. **QuickMask Edit** lets you paint changes into the selection as a mask.
- **Convert** offers **To Vector Selection**, **To Raster Selection**, **Shapes to Vector Selection**, and **Selection to Shape**. Keep a vector selection when you need editable curves; use raster for pixel-level edges.
- **Load Layer Transparency** selects pixels according to a layer's opacity. Its plain command replaces the selection; **Union** adds, **Difference** subtracts, and **Intersection** keeps only the overlap.
- **Show Selection Edges** toggles the marching ants, not the selection itself. **Show Global Selection Mask** makes the mask available in the layer stack; the selection can still constrain editing even if its outline is hidden.

## Filter menu

![A preview is temporary; a filter mask preserves editable settings](qrc:/krimble-help/filter.png)

- **Last Filter** repeats the previous filter with its prior settings; **Last Filter Prompt** reopens its controls. **Filter Gallery...** is the place to browse and compare installed filters. **Liquify...** opens an interactive distortion tool rather than an automatic filter.
- **Adjust** includes tonal and color effects such as Levels, Curves, Hue/Saturation, Vibrance, Invert, Desaturate, Gradient Map and the other corrections described under **Image**. **Blur** softens detail: Gaussian blurs evenly, Motion follows a direction, and Lens Blur simulates defocus.
- **Distort** bends pixels (for example **Wave**). **Noise** adds texture or reduces grain. **Pixelate** breaks the image into visible cells or dots, for effects such as halftone. **Render** produces effects such as lighting, bump mapping or flare.
- **Sharpen** emphasizes edges; **Unsharp Mask** lets you control the strength and scale. **Stylize** includes effects such as Emboss, Edge Detection, Oilpaint and Raindrops. **Other** holds special-purpose filters, such as Color to Alpha, Round Corners and Gaussian High Pass. Exact items depend on the installed filter plugins and the image's color mode.
- **G'MIC-Qt...** and **G'MIC-Qt Again** appear only if that plugin is installed in the build. The first opens its own filter browser; the second repeats a prior effect.
- Most direct filters change the active editable layer or selection. Check **Preview** if available. Use **Layer > New > Filter Mask** or **Adjustment Layer** when the effect should stay editable; not every filter supports both.

## View menu

![A grid or mirrored view changes how the canvas looks, not the artwork](qrc:/krimble-help/view.png)

- **Zoom** includes **Zoom In**, **Zoom Out**, **100%**, **200%**, **Fit on Screen**, **Fit on Screen Width**, **Fit on Screen Height** and **Print Size**. These do not resample the file. **Interface Scale...** changes the size of controls, not the zoom of an image.
- **Screen Mode** includes **Full Screen** and **Canvas Only**. **Detached Canvas** is a separate view option on desktop. **Show Status Bar** shows document information and any enabled gadgets. **Rotation Gadget** and **Zoom Gadget** toggle bottom-bar controls. **Virtual Screens** shows or hides the virtual-screen controls; it doesn't create new image files. **Scroll Bars** and **Rulers** toggle navigation and measurement aids. **Lock Guides** prevents guide movement.
- **Show** controls **Guides**, **Grid**, **Pixel Grid**, **Reference Images**, and **Rulers Track Mouse**. **Hex**, **Hex Size...**, **Hex Lines...** and **Lock Hex Settings** make and configure a hex guide. None prints as art; use **Layer > New > Hex Pattern...** to make an actual vector overlay.
- **Snap To** controls attraction to **Guides**, **Grid**, **Pixel**, **Orthogonal**, **Node**, **Extension**, **Intersection**, **Bounding Box**, **Image Bounds** and **Image Center**. For example, Grid helps place objects evenly; Image Center helps align a focal object. Turn snapping off when it fights free placement.
- **Proof Colors** previews a target color space; **Gamut Warning** identifies colors outside it. Set the proofing target for the image before judging a print.
- **Canvas Rotation** turns the view **Clockwise** or **Counterclockwise**, or restores the angle with **Reset Rotation**. **Mirror View > Mirror Canvas** mirrors the view, with **Around Cursor** and **Around Canvas** options. **Reset Display** returns the display to its baseline without transforming layers.
- **Wrap Around Mode** repeats the image as tiles for seam checking. **Direction...** offers **Horizontal**, **Vertical** or **Horizontal and Vertical**. **Level of Detail Mode** uses a lower-resolution working preview when supported.
- **Show Painting Assistants** and **Show Assistant Previews** control construction aids. **Palette** opens the palette actions available in the current context; **Refresh** redraws the canvas.

## Panels menu

![Docked tabs share space; hiding a panel does not close the document](qrc:/krimble-help/panels.png)

- **Panels** is a top-level menu, separate from **Window**. Check a panel name to show it; uncheck it to hide it. **Layers** manages the stack; **Tool Options** changes the selected tool; **Brushes** selects and adjusts brushes; **Color Lab** chooses colors. Other installed panels appear in the same list, such as **Overview** for navigation and **Undo History** for reviewing edits.
- **Detach Panel** floats an already visible docked panel. Use the panel's title bar to drag it, its docking button or an allowed docking edge to reattach it, and its close button to hide it. A panel lock, where shown, prevents accidental movement. The toolbox has its own long-press layout and docking choices.
- **Hide Right Panels** frees working space along the right edge. **Hide All Panels / Show All Panels** temporarily hides or restores the panel area. **Stack Panels** organizes floating panels. None of these removes artwork, tool settings or layer data.

## Window menu

![Document tabs and floating document windows show the same open images](qrc:/krimble-help/window.png)

- **Switch to Tabs / Switch to Floating Windows** changes how open documents occupy the workspace. **ShowDrag** toggles whether a floating document's contents move visibly during a drag or whether you see an outline first.
- **New View** opens another view of an existing document; it is not a duplicate file. The open document list, **Next Window** and **Previous Window** switch what you are editing. **Tile** and **Cascade** arrange floating document windows. **Close** and **Close All** close views or documents as applicable.
- **Send Image to Screen** appears when multiple virtual screens are available; it moves the active document view to the screen you choose. A separate **New Window** command is desktop-only.
- **Workspace** chooses a saved workspace; use **New Workspace...** to save a setup and **Import Workspace...** to bring in another. **Toolbars** shows or hides named toolbars, with **Close All Toolbars** and **Reset Toolbars** when available. **Configure Toolbars...** changes their commands; **Lock Toolbars** keeps them in place.
- **Themes** changes the interface appearance, not the image. **Switch Application Language...** changes the interface language. Use **Panels**, not Window, for the current Android panel visibility list.

## Help menu

![Go to jumps to a chapter; Find searches the handbook](qrc:/krimble-help/help.png)

- **Krimble Help** opens this offline manual. Use **Go to** for a chapter, **Find** for a command or term, and **Close** to return to your image.
- **Show Krimble Log...** reports recent shutdown reasons and log details. **Report Bug...**, **Feature Request...**, **Krimble Website**, and **Krimble Forum** open the corresponding pages. For a bug report, include the build, what you tapped, and the result; review logs for paths or other private details before sharing.
- **Presets...** manages individual brushes, patterns, palettes and other resources. **Resource Libraries...** enables or disables bundles. **Get More Resources...** and **Manage Subscriptions...**, when shown, open their respective resource or subscription tools.
- **Author Profile...** chooses which author profile is attached to documents. **Reset Preferences...** resets app settings; **Reset Tool Options on Start** resets tool settings at startup. Neither is a substitute for saving the artwork.
- **About Krimble** shows the version and credits. **QA Overlay** toggles diagnostic readouts useful for reporting layout issues.

## Optional Tools and plugin menus

![Optional extensions add their own commands to the editor](qrc:/krimble-help/tools.png)

The standard Android menu bar does **not** have **Tools > Scripts**. If a desktop or development build adds **Tools**, its contents come from enabled plugins; a resource database explorer is a troubleshooting tool, not an artwork command. The separate legacy SVG text editor can have its own **File**, **Edit**, **View** and **Settings** menus for saving text, finding or replacing text, zooming the editor and configuring it. These are not the main-image menus. For Krimble's built-in batch scripting, use **Image > Batch Process... > Use a script instead**.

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

## Krimble Script

A very small script language for simple operations on many pictures. It is written in **Image > Batch Process...** (tick **Use a script instead**), or kept inside a saved **recipe**.

One command on each line. That is all there is: no variables, no loops, no brackets.

### The commands (15)

- `resize longest N` / `resize width N` / `resize height N`: Scale so that the longest side, the width or the height is N pixels, keeping the shape. Add `grow` at the end to allow a picture to be made **bigger** (`resize width 3000 grow`).
- `fit W H`: Scale to fit inside a box W by H pixels, keeping the shape. Add `grow` to allow making it bigger.
- `crop square`: Cut the biggest square out of the middle.
- `crop W H`: Cut a W by H piece out of the middle (never bigger than the picture).
- `rotate 90` / `180` / `270`: Turn the picture clockwise by that many degrees (`-90` also works).
- `flip h` / `flip v`: Mirror left-right (`h`) or top-bottom (`v`).
- `gray`: Black and white. (`grey` works too.)
- `brightness N`: Lighter (positive) or darker (negative), N from -100 to 100.
- `contrast N`: More (positive) or less (negative) contrast, N from -100 to 100.
- `flatten COLOR`: Put the picture on a solid color, so that nothing is transparent. COLOR is a name (`white`, `black`, `gray`, `red`, `green`, `blue`, `yellow`, `orange`, `purple`, `pink`, `brown`) or `#rrggbb`.
- `format jpg [Q]`: Save as JPG, quality Q from 1 to 100 (90 if left out). Transparent parts become white.
- `format png`: Save as PNG (keeps transparency).
- `format webp [Q]`: Save as WebP, quality Q from 1 to 100 (85 if left out). **Keeps transparency.**
- `format webp lossless`: Save as lossless WebP: every pixel as it was, transparency kept.
- `name add TEXT`: Add `-TEXT` to the end of the name: `photo.png` becomes `photo-web.webp`.
- `name prefix TEXT`: Put `TEXT` at the start of the name: `web-photo.webp`.
- `folder NAME`: Save in `Pictures/Krimble/NAME` (the folder is `Batch` if there is no `folder` line).
- `frames`: For an animated GIF or WebP: save every frame as its own numbered picture (`walk-001.png`, `walk-002.png`...) instead of one animation.
- `fps N`: For an animation: show N frames each second (1 to 100), instead of the times the file has.
- `loop N`: For an animation: play N times (0 for ever), instead of what the file says.

(`format`, `name`, `folder`, `frames`, `fps` and `loop` say how the result is saved; they can be anywhere in the script and do not count as steps. The picture commands run in the order they are written.)

### Rules

- Commands and words can be in capital letters or small ones: `Resize Longest 1920` is fine.
- A **note** starts with `#` and a space: `# make them small`. A `#` followed straight away by letters or numbers is a color (`flatten #ff8800`), not a note.
- Empty lines are ignored.
- **A picture is never made bigger** unless the command ends with `grow`.
- **Without a `format` line the picture keeps its kind**: a JPG stays a JPG, a PNG a PNG, a WebP a (lossless) WebP, a GIF becomes a (lossless) WebP (a GIF cannot be written yet), anything else becomes a PNG.
- `TEXT` in `name` is made of letters, numbers, `-` and `_` (no spaces, dots or slashes). `NAME` in `folder` can also have spaces.
- At most **40** picture commands in a script.
- The originals are **never changed**: the results are new files.

### Examples

**Pictures for a web page, as WebP**
```
resize longest 1920
format webp 85
name add web
```

**Transparent PNG pictures to lossless WebP, nothing else changed**
```
format webp lossless
```

**Square thumbnails for a gallery**
```
crop square
resize width 400
format webp 80
name add thumb
folder Thumbnails
```

**Black and white copies**
```
gray
contrast 20
name add bw
```

**A transparent logo on white, as a JPG for a form that wants JPG**
```
flatten white
format jpg 95
name add jpg
```

**Scans that came sideways**
```
rotate 90
resize longest 2000
format png
```

### Animated pictures

Animated **GIF** and animated **WebP** files are read, frame by frame, with each frame's time and the transparency.

- **Saved as WebP, the animation stays an animation** (`format webp 85` or `format webp lossless`; and with no `format` line a GIF becomes a lossless animated WebP). The file is much smaller than the GIF.
- **Saved as JPG or PNG, only the first frame is saved**, because those cannot move. To get every frame, add `frames`.
- **`frames`** writes each frame as its own picture, in whatever format is set: `walk-001.png`, `walk-002.png`... (with `name add` and `folder` as usual). This is the way to take an animation to a game that wants separate frames, such as Wesnoth.
- **All the picture commands work on every frame**: `resize`, `crop`, `rotate`, `flip`, `gray`, `brightness`, `contrast`, `flatten`.
- **`fps` and `loop`** change the speed and the number of plays. A GIF frame with a time of 0.01 second or less is shown for 0.1 second, as web browsers do.
- A very big animation is skipped: at most 2000 frames, and about 60 million pixels in all (the frames times the width times the height).

Two examples:

**An animated GIF to a small animated WebP, half the size**
```
resize width 128
format webp 80
name add small
```

**The frames of an animation, as pictures for a game**
```
format png
frames
name add walk
folder Frames
```

How small? Measured on two test animations with flat colors and transparency (a painted sprite will be bigger): a 72 by 72 bouncing ball of 10 frames is 9.9 KB as a GIF and **1.8 KB** as a lossless WebP; a 256 by 256 picture of 20 frames is 24.6 KB as a GIF and **12.3 KB** as a lossless WebP.

### When there is a mistake

The script is checked as you type, and the first mistake is shown under the box, with its line: for example `Line 3: "rezise" is not a Krimble Script command`. Nothing is run until the script is right. The **Help** button shows a short list of the commands.

### Recipes and scripts

- **Settings as script** writes the settings above the box as a script, to start from.
- **Save recipe...** keeps what you have, **with** the script if "Use a script instead" is ticked. A saved recipe is marked with a star in the list; **Delete** removes it.
- The built-in recipes are written in the same way (for example, "WebP for the web" is `resize longest 1920`, `format webp 85`, `name add web`).

### What it cannot do (yet)

- **An animated GIF cannot be written** yet (it can be read, and written as WebP). Animated PNG (APNG) is not read or written. A set of numbered pictures cannot be made into an animation yet.
- A GIF is read with Qt's own GIF reader. If this build of Krimble does not have it, GIF files are skipped and counted.
- Layered Krimble/Krita files and PSD files are not opened (only pictures Qt or libwebp can read: JPG, PNG, WebP, BMP and the like).
- No watermarks, no text, no choosing the picture's name by a pattern, no `if`.

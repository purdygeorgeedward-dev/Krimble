## File menu

![Save the layered master, then export a separate delivery copy](qrc:/krimble-help/file.png)

- **New...** starts a document; set its dimensions, resolution and background. **Open...** opens an existing file. **Open as Layers...** brings several files into one image as separate layers. **Open Recent** reopens a recently used file.
- **Save** writes to the current file. Save the working master as **KRA** to keep editable layers, masks and other Krimble features. **Save As...** changes the working file's name, location or format. **Export As...** writes a separate delivery file without switching the document you are editing. **Export Options...** offers export controls; the available controls depend on the format.
- **PNG** is a good choice for a flat image with transparency; **JPEG** is for opaque images and reduces file size at the cost of detail; **WebP** can preserve transparency and can be lossless. A flat export is not a replacement for your KRA master.
- **Revert** reloads the saved file and discards changes since the last save. **Open as Untitled...** opens a working copy without making the source file its save destination.
- **File info...** displays document metadata, such as title and author.
- **Take Photo...** captures a picture using the device camera. **Share...** sends a JPEG or PNG copy through Android's share chooser. **A. I. Image gen** opens the configured image generator in your browser; it does not edit the document.
- **Close** closes this document; **Close All** closes the open documents; **Exit** quits Krimble. Save or inspect any unsaved-work prompt before confirming.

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

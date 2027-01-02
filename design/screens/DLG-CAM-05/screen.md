---
id: DLG-CAM-05
title: Relief
status: active
version: pending
rev: 2
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-7]
satisfies: [F-CAM-7.AC1, F-CAM-7.AC2, F-CAM-7.AC3]
hash: 332d58c2ed86
pins: [definition@0.12.4]
---

E1: Source | file or body | "Choose image" (PNG, JPEG or TIFF, also dropped on the view) or "From a model" with "Body" and "Seen from"; then a small picture of the heights, its name, size and "8-bit" or "16-bit", and "Save depth picture…", a PNG with 16 bits
E2: Width and height | image shape | "Keep the shape of the picture" is ticked, and the height follows from the width; without it both are typed
E3: Maximum depth and base | member | Depth of the deepest point, and the thickness left below it; "Stock thickness" may be left empty, and then it is not checked
E4: High is | member | "White" or "Black"
E5: Smoothing and edge fade | member | Sliders with values in mm
E6: Preview | the relief | The relief where it will be, updated while values change
E7: Create relief | - | Adds the body, and says that HackCAD cannot mill it yet
E8: Place | the face that was clicked, or none | "At the origin", "On the picked face" or "Around the picked face", with a cross that leaves the face; "Direction" is "Up" or "Down"
S1: state empty: no source yet → "Choose a grayscale picture, or use a model"
S2: state coarse: an 8-bit image gives visible steps → "This picture has 256 levels, so steps of 0.04 mm may show. Smoothing hides them."
S3: state too deep: depth plus base is more than the stock → red field and "Leaves nothing below the carving", with both thicknesses
S4: state unreadable: the file cannot be read → "HackCAD can read PNG, JPEG and TIFF pictures", or what else is wrong with it, with the name of the file
S5: state from a model: → the sizes of the model, "True scale" that brings them back, and the share of the surface that is not carved because it lies under an overhang
S6: state rounded: the relief is more than 0.05 mm off the picture somewhere → by how much, and on what share of the area
I1: entry: Relief in the CAM toolbar, last in the Model toolbar of every project type, or found with Search tools, with a face selected or not; it opens in the Model workspace
I2: A colour picture is turned to grey, and the panel says so
I3: A click on a flat or a round face puts the relief there; on a round one it lies around the place of the click
I4: Picking the relief in the history opens the same panel with its values
A1: Every slider has a number field beside it

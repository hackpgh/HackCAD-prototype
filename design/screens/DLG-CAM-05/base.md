---
id: DLG-CAM-05
title: Relief
status: active
version: 0.1.0
rev: 0
maturity: draft
area: CAM
kind: Panel
serves: [F-CAM-7]
satisfies: [F-CAM-7.AC1, F-CAM-7.AC2, F-CAM-7.AC3]
hash: 21f1d0f9ada0
pins: [definition@0.2.0]
---

E1: Source | file or model | Choose image (PNG, JPEG or TIFF) or From a model, with the view direction
E2: Width and height | image shape | Linked, so that the picture keeps its shape
E3: Maximum depth and base | member | Depth of the deepest point, and the thickness left below it
E4: High is | member | White or Black
E5: Smoothing and edge fade | member | Sliders with values in mm
E6: Preview | height field | The relief on the stock, updated while values change
E7: Create relief | - | Adds the body and the two operations
S1: state empty: no source yet → "Choose a grayscale picture, or use a model"
S2: state coarse: an 8-bit image gives visible steps → "This picture has 256 levels, so steps of 0.04 mm may show. Smoothing hides them."
S3: state too deep: depth plus base is more than the stock → red field "Leaves nothing below the carving"
S4: state unreadable: the file cannot be read → "HackCAD can read PNG, JPEG and TIFF pictures"
I1: entry: Relief in the CAM toolbar, with a stock face selected or not
I2: A colour picture is turned to grey, and the panel says so
A1: Every slider has a number field beside it
<!-- file: prose.md -->
A few choices turn a picture into a body that can be cut.

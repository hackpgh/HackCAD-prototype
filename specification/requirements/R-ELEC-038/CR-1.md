---
id: R-ELEC-038.CR-1
target: R-ELEC-038
kind: revision
version: pending
date: 2027-01-01
issue: 124
summary: "As built (#124): Cutout makes windows for displays, the built-in library has three displays whose drawings give the place of the picture, a measured display joins the open project"
from: 681d94d4d90f
to: dcdb4590609f
---

## Clauses

@ meta.design
- [DLG-ELEC-08.E1, DLG-ELEC-08.E2, DLG-ELEC-08.E3, DLG-ELEC-08.E4, DLG-ELEC-08.S1, DLG-ELEC-08.S2, DLG-ELEC-08.I1, DLG-ELEC-08.I2, DLG-ELEC-08.I3, DLG-ELEC-08.A1]
+ [DLG-ELEC-04.E7, DLG-ELEC-04.E11, DLG-ELEC-04.S7, SCR-LIB-01.E7, DLG-ELEC-08.E1, DLG-ELEC-08.E2, DLG-ELEC-08.E3, DLG-ELEC-08.E4, DLG-ELEC-08.S1, DLG-ELEC-08.S2, DLG-ELEC-08.I1, DLG-ELEC-08.I2, DLG-ELEC-08.I3, DLG-ELEC-08.A1]
@ C1 edit
~ A-LIB-1 MUST give every display part the width and height of its picture area and the offset of its centre from the [-module's-]{+display's+} [-centre.-]{+centre; a display whose offset no drawing of its maker gives is not in the built-in library.+}
@ C3 edit
~ A-UI-1 MUST offer Measure my display, which asks for [-module-]{+the display's+} width, height and thickness, [-picture-]{+the+} width and [-height,-]{+height of its picture,+} and the distances from the [-module's-]{+display's+} left and top edges to the picture, one at a time.
@ C4 edit
~ A-LIB-1 MUST work out the offset as left distance + half the picture width − half the [-module-]{+display's+} width, and in the same way upwards from the top distance.
@ C5 edit
~ A-UI-1 MUST refuse readings in which the picture is larger than the [-module-]{+display+} or reaches beyond its edge, with the amount.
@ C6 edit
~ A-LIB-1 MUST save the measured display in the member's library as a display part with the source [-"measured".-]{+"Measured by me" and the date, and add it to the open project.+}
@ C7 insert after C6
+ A-EVAL-1 MUST cut with Cutout, set to Displays, one window per ticked display of a board, module or mounting plate, wider and higher than the picture by the clearance, 0 to start, in one feature that follows the displays; cutouts for controls and ports that were saved before stay as they are.
@ C8 insert after C7
+ A-UI-1 MUST offer Measure my display in the library on the shelf Boards and in Cutout when it is set to Displays.
@ V1 edit
~ A 121 × 76 mm [-module-]{+display+} with a 108 × 65 mm picture, 8.6 mm from the left and 4.1 mm from the top, has an offset of 2.1 mm to the right and 1.4 mm up.

## Files

```diff
--- a/TC-1.md
+++ b/TC-1.md
@@ -3,3 +3,3 @@
 title: Offset and window (S6 step 13)
-verifies: [C1, C2, C4]
+verifies: [C1, C2, C4, C7]
 ---
@@ -8,3 +8,5 @@
 Given the readings 121, 76, 108, 65, 8.6 and 4.1 mm, then the offset is +2.1 mm to the right and +1.4 mm up.
-Given that display under a shell, when a window is cut from it, then the window is 108 × 65 mm and centred 2.1 mm right of and 1.4 mm above the module's centre.
-Given every display in the built-in library, then its picture lies inside its module.
+Given that display under a shell, when a window is cut from it, then the window is 108 × 65 mm and centred 2.1 mm right of and 1.4 mm above the display's centre.
+Given a display that is turned on a board, then its window is turned with it.
+Given a cutout for controls or ports that was saved before there were displays, then it is read and built as it was.
+Given every display in the built-in library, then its picture lies inside its outline.
--- a/TC-2.md
+++ b/TC-2.md
@@ -3,3 +3,3 @@
 title: Measuring
-verifies: [C3, C5, C6]
+verifies: [C3, C5, C6, C7, C8]
 ---
@@ -7,3 +7,5 @@
 Qt Test.
-Given Measure my display, when the seven readings are typed with Enter after each, then the result reads "The picture is 2.1 mm right of centre and 1.4 mm above it." and Save adds "My display" to the member's library with the source "measured".
-When a picture width of 125 is typed for the 121 mm module, then it is refused; when the left distance is 16, then the message says that the picture is 3 mm past the right edge.
+Given Measure my display, when the seven readings are typed with Enter after each, then the result reads "The picture is 2.1 mm right of centre and 1.4 mm above it." and Save adds "My display" to the member's library with the source "Measured by me" and the date.
+When a picture width of 125 is typed for the 121 mm display, then it is refused; when the left distance is 16, then the message says that the picture is 3 mm past the right edge.
+Given a shell and no display, when Cutout is set to Displays and Measure my display is used, then the display is in the project once it is saved.
+Given a 5 inch panel under a shell, then the preview shows a window of 108 × 64.8 mm, 2.14 mm above the panel's centre.
--- a/prose.md
+++ b/prose.md
@@ -1,7 +1,11 @@
-**Requirement.** On many displays the picture is not in the middle of the module. Every display in the library knows the size of its picture and how far its centre is from the module's centre. A window cut for a display is centred on the picture.
+**Requirement.** On many displays the picture is not in the middle of the glass. Every display in the library knows the size of its picture and how far its centre is from the display's centre. Cutout, set to Displays, cuts a window as large as the picture and centred on it, and the window follows the display.
 
-For a display that is not listed, Measure my display asks for seven calliper readings, one at a time: module width, height and thickness, picture width and height, and the distance from the module's left and top edges to the picture. HackCAD works out the offset and saves the display in the member's own library. For a 121 × 76 mm module with a 108 × 65 mm picture that starts 8.6 mm from the left and 4.1 mm from the top, the picture is 2.1 mm right of centre and 1.4 mm above it. Readings that cannot be true are refused, with the amount.
+For a display that is not listed, Measure my display asks for seven calliper readings, one at a time: the display's width, height and thickness, the picture's width and height, and the distance from the display's left and top edges to the picture. HackCAD works out the offset and saves the display in the member's own library and adds it to the project. For a 121 × 76 mm display with a 108 × 65 mm picture that starts 8.6 mm from the left and 4.1 mm from the top, the picture is 2.1 mm right of centre and 1.4 mm above it. Readings that cannot be true are refused, with the amount.
 
-**Rationale.** A window placed by the module's centre misses the picture, which was rated a high-severity problem (UF-57).
+The built-in library has three displays whose drawings give the place of the picture (all checked 2027-01-01): the [Raspberry Pi Touch Display, 7 inch](https://datasheets.raspberrypi.com/display/7-inch-display-mechanical-drawing.pdf), the bare [5 inch panel with 800 × 480 points](https://files.waveshare.com/upload/4/4a/5inch_HDMI_LCD%265inch_HDMI_LCD_B_panel_dimension.pdf) and the bare [0.96 inch OLED glass](https://cdn-shop.adafruit.com/datasheets/UG-2864HSWEG01.pdf). Driver boards, breakout boards, brackets and cables are not part of them. Others are left out because no drawing was found that says where the picture is, such as the Raspberry Pi Touch Display 2, or because every maker builds them differently, such as the small OLED boards with four pins: those are measured.
 
-**Verification.** Core tests compute offsets and the window. A shell test measures a display from start to end.
+**What is not checked.** Whether the glass rests on the shell, and whether cables and boards behind the display have room.
+
+**Rationale.** A window placed by the centre of the glass misses the picture, which was rated a high-severity problem (UF-57).
+
+**Verification.** Core tests compute offsets and the window. Shell tests measure a display from start to end and cut windows for a display with Cutout.
```

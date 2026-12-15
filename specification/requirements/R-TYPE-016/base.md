---
id: R-TYPE-016
title: Readable toolbar text
status: active
version: 0.7.0
rev: 0
page: REQ.TYPE
slot: reqs
order: 16
source: [F-APP-5.AC7, F-APP-5.C8, SRC-34]
constrained_by: [A-UI-1]
design: [UXR-SHELL-004.C1, UXR-SHELL-004.C7, SCR-SHELL-05.A4]
requires: [R-TYPE-006]
hash: dd2280898315
---

C1: A-UI-1 MUST draw the names on the toolbar's tool buttons, tool-set segments, group headers and "More ▾" at the application's standard font size, the system's standard control size, or larger, at every device pixel ratio.
C2: A-UI-1 MUST set text sizes in points derived from the application font, and MUST NOT set a pixel size for any text on the toolbar or on picture cards.
C3: A-UI-1 MUST draw a tool's description on a picture card or hover card 1.5 pt smaller than the application font and never smaller than 11 pt on macOS or 8 pt on Windows and Linux.
C4: A-UI-1 MUST draw the name of a tool that cannot be used with the selection in the theme's secondary text colour, with a contrast of at least 4.5:1 against the toolbar in every theme, never in the disabled text colour, and without a hover highlight.
C5: A-UI-1 MUST size the toolbar's height from its font, so that no name is cut off at any font size or interface scale.
V1: A tool name is smaller than the push buttons' text, or the name of an unusable tool falls below 4.5:1.
<!-- file: TC-1.md -->
---
id: TC-1
title: Sizes in points
verifies: [C1, C2, C3, C5]
---

Qt Test, shell.

**Given** a project with tool sets on and "Show all tools" on, at device pixel ratio 1 and then 2 (QT_SCALE_FACTOR=2 offscreen).
**When** the fonts of every tool button, segment, header and "More ▾" are read; a tool's hover card is shown; then the application font is set to 20 pt.
**Then** each name's point size is at least the application font's and none has a pixel size set, at both ratios; the description is 1.5 pt smaller than the application font and at least 11 pt on macOS or 8 pt elsewhere; and at 20 pt the toolbar is tall enough for every name's font height, with no name cut off.
<!-- file: TC-2.md -->
---
id: TC-2
title: Unusable tools stay readable
verifies: [C4]
---

Qt Test, shell.

**Given** a 3D print project with nothing selected, in the light theme and then in the dark theme.
**When** the text colour of each tool that cannot be used is read and compared with the toolbar's background, and the pointer pauses on one.
**Then** the colour is the theme's secondary text colour, not the disabled one, with a contrast of at least 4.5:1 in both themes; the tool shows no hover highlight; and its tooltip gives the reason.
<!-- file: prose.md -->
**Requirement.** Tool names on the toolbar use the system's standard control text, 13 pt on a Mac, never anything smaller, and sizes are set in points so that a Retina screen shows them at the same physical size as other apps. Descriptions are 1.5 pt smaller but not below the system's small text. A tool that cannot be used with the selection keeps a readable name in the theme's secondary grey and gets no hover, instead of the pale disabled grey. The bar grows with its font.

**Cause found (SRC-34).** The tool names were already the 13 pt system font, the same as the tool-set segments, at device pixel ratio 2: there was no scaling fault. With nothing selected most tools cannot be used, and Qt drew their names in the disabled grey #a0a0a0 on the #efefef toolbar, a contrast of about 2.3:1, on flat buttons without a frame, which reads as small, faint text on a laptop. The interface scale that would let a member enlarge everything (R-APP-026.C1) is not built yet. The secondary grey is #6b6b6b in the light theme and #9c9c9c in the dark one, both above 4.5:1. The toolbar's fixed 34 px height would cut off larger text.

**Verification.** Qt Test reading fonts and palette colours at device pixel ratio 1 and 2.

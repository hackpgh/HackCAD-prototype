---
id: R-APP-026
title: Scale, themes, contrast and motion
status: active
version: 0.2.0
rev: 0
page: REQ.APP
slot: reqs
order: 26
source: [F-APP-5.AC5, F-APP-5.C5, SRC-15#p58, SRC-16#p8, SRC-16#p10, SRC-16#p35]
constrained_by: [A-UI-1, A-REND-1]
design: [UXR-SHELL-002, UXR-SHELL-004, DLG-SHELL-03.E1]
requires: [R-TYPE-004]
hash: 359816cfa23b
pins: [specification@0.10.15]
---

C1: A-UI-1 MUST scale the interface from 100 % to 200 % in steps of 25 %, on top of the system's own scaling, at once and without a restart.
C2: A-UI-1 MUST keep every control reachable and no text cut off at 200 % in a 1280 × 800 window, by scrolling or collapsing where needed.
C3: A-UI-1 MUST offer the themes light, dark, high contrast and "System", and A-REND-1 MUST use the same theme in the viewport.
C4: A-UI-1 MUST keep text contrast at 4.5:1 or more and geometry outlines at 3:1 or more in every theme.
C5: A-UI-1 MUST pair every colour state with the shape, line style or icon the design gives it.
C6: A-REND-1 MUST cut instead of animating camera moves, and playback MUST step, when the system asks for reduced motion.
C7: A-UI-1 MUST make hit targets at least 24 × 24 px at 100 %.
V1: Screens in greyscale still show each state.
<!-- file: TC-1.md -->
---
id: TC-1
title: Nothing is cut off
verifies: [C1, C2, C7]
---

Qt Test, shell.

**Given** a 1280 × 800 window and a project with each workspace in use.
**When** the scale is set to 100, 125, 150, 175 and 200 % and each screen and dialog is opened.
**Then** the change shows without a restart; no label's text is wider than its box; every control is inside the window or inside a scroll area; and no clickable control is smaller than 24 × 24 px at 100 %.
<!-- file: TC-2.md -->
---
id: TC-2
title: Themes and contrast
verifies: [C3, C4]
---

Qt Test, shell.

**Given** the three themes.
**When** each is chosen, the text and background colours of every control are read, and the viewport's outline and background colours are read; then "System" is chosen and the system theme is changed.
**Then** every text pair is at least 4.5:1 and every outline pair at least 3:1; the viewport's background differs per theme; and the app follows the system's change.
<!-- file: TC-3.md -->
---
id: TC-3
title: State without colour
verifies: [C5]
---

Qt Test plus greyscale comparison.

**Given** one face that is selected, hovered, previewed, in error and normal in turn.
**When** each is captured and converted to greyscale.
**Then** any two captures differ in outline thickness, line style or icon, not only in grey level.
<!-- file: TC-4.md -->
---
id: TC-4
title: Reduced motion
verifies: [C6]
---

Qt Test, shell, with the system setting simulated.

**Given** the isometric view.
**When** 1 is pressed with reduced motion off and then on.
**Then** the camera passes through in-between directions in the first case and none in the second.
<!-- file: prose.md -->
**Requirement.** The interface scales from 100 to 200 % in steps of 25 % (steps assumed), in addition to the system's scaling and without a restart. At 200 % in the smallest window, 1280 × 800, everything can still be reached and no text is cut off. The themes are light, dark, high contrast and "System", and the 3D view follows them. Text has a contrast of at least 4.5:1 and outlines in the view at least 3:1. Every colour state also has a shape, line style or icon: dashes for previews, a triangle for errors, open dots for free sketch lines. If the system asks for reduced motion, the camera jumps rather than turns, and playback goes in steps. Buttons are at least 24 × 24 px.

**Rationale.** Colour-blind members and people with low vision must be able to read the same screen (SRC-16#p8).

**Verification.** Automated layout and contrast checks, and app-to-app screenshots per theme.

---
id: R-APP-915.CR-1
target: R-APP-915
kind: revision
version: 0.4.1
date: 2026-12-14
issue: 145
summary: "as built (#145): the app follows the system's light or dark setting; exceptions, other states and unlisted controls are checked; the clauses are copied into the code"
from: 322e65dc29e3
to: 1f794bb1b74f
---

## Clauses

@ C1 edit
~ A-UI-1 MUST use Qt's Fusion style on every system, with a light and a dark [-palette.-]{+palette, and follow the system when it changes between the two.+}
@ C7 insert after C6
+ The check MUST treat each text in quotation marks in an E clause as fixed wording, except those that the list of built clauses names as exceptions with a reason, and MUST report each exception.
@ C8 insert after C7
+ The check MUST fail for an E clause that is listed as built but missing from the mockup until the list names the state in which it exists; it MUST then look for it in that state, and fail when the test does not open that state.
@ C9 insert after C8
+ The check MUST fail for a control that carries the name of an E clause not listed as built.
@ C10 insert after C9
+ The E clauses of the listed screens MUST be in the code repository as a copy made by a script, and a test MUST fail when the copy differs from the design, or be skipped where the design is not at hand.

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -8,2 +8,2 @@
 **When** the style's name is read and the main window is captured.
-**Then** the name is `fusion` on all three, and the run offers a picture of 1440 × 900 pixels.
+**Then** the name is `fusion` on all three, also in the dark theme; every pair of text and ground colours in both palettes has a contrast of 4.5:1 or more; letters can be told apart, so a font was found; and the run offers a picture of 1440 × 900 pixels in the download `screens-<preset>`.
--- /dev/null
+++ b/TC-3.md
@@ -0,0 +1,9 @@
+---
+id: TC-3
+title: Nothing is left out in silence
+verifies: [C7, C8, C9]
+---
+
+**Given** a trial screen whose clauses have a fixed wording, a placeholder ‹name›, an example, an element that is not in the mockup and one without words (Qt Test `screens_test`).
+**When** the check runs with each of them listed as built, hidden, doubled, reworded and not listed, and with mistakes in the list.
+**Then** wording counts only when it is the same; the example and the other state are reported; the element without a picture fails until its state is named and then is looked for there; a control that is hidden, doubled or not listed fails; and each mistake in the list is named.
--- /dev/null
+++ b/TC-4.md
@@ -0,0 +1,9 @@
+---
+id: TC-4
+title: The copy follows the design
+verifies: [C10]
+---
+
+**Given** a small design with one screen and shared parts, and the project's own design where it is at hand.
+**When** `build.screen_clauses` and `screen_clauses` run.
+**Then** the copy has every E clause and names those without a picture; after a clause changes, the check fails and names the screen; without the design it is skipped.
--- /dev/null
+++ b/TC-5.md
@@ -0,0 +1,9 @@
+---
+id: TC-5
+title: The app follows the system's theme
+verifies: [C1]
+---
+
+**Given** the app's palette on a computer with a display (`screens_test followsTheSystem` with `QT_QPA_PLATFORM=cocoa`, `windows` or `xcb`; skipped without a display).
+**When** the system's colour scheme changes to the other one.
+**Then** the palette changes to that theme, also for menus, and the style is still `fusion`.
--- /dev/null
+++ b/TC-6.md
@@ -0,0 +1,9 @@
+---
+id: TC-6
+title: The picture beside the mockup
+verifies: [C2]
+---
+
+**Given** the picture of each built screen and its mockup.
+**When** a person puts them side by side.
+**Then** every built element has the kind of control, the order, the grouping and the place that the mockup shows.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,9 @@
 
-**Rationale.** Screens are built one issue at a time, each by a fresh reader of the documents. A drawing leaves less to interpret than words do, and stable names tie each control to its clause. The picture is for a person to put beside the mockup; pixel comparison is only between the app's own pictures (ADR-7). Keeping the list of built clauses in a test data file is assumed.
+**Rationale.** Screens are built one issue at a time, each by a fresh reader of the documents. A drawing leaves less to interpret than words do, and stable names tie each control to its clause. The picture is for a person to put beside the mockup; pixel comparison is only between the app's own pictures (ADR-7). 
+
+The list of built clauses is the data file `tests/shell/screens/built.json`. A build does not need the documents, so what the check reads of the design is copied into the code by `tools/screen_clauses.py`, and compared with the design on computers that have both. GitHub's do not, so there only the copy counts.
+
+A clause also quotes examples, such as "3D print ▾"; the list names those as exceptions, so that leaving something out is a decision someone wrote down. An element that the mockup leaves out on purpose has to be looked for in its own state; otherwise the check would either fail for no reason or pass without looking.
+
+Place, order, grouping and the kind of control are not checked by a program: a person compares the picture with the mockup.
 
```

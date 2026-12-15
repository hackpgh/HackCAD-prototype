---
id: R-VIEW-002.CR-3
target: R-VIEW-002
kind: correction
version: 0.8.2
date: 2026-12-15
issue: "#152"
summary: "as built (#152): directions of the wheel with Option and Control (C10), one two-finger drag keeps its move through the momentum (C14), Alt after scrolling does not open the menu bar (C15)"
from: 8a2d4ba9981e
to: 8c8f6939b99e
---

## Clauses

@ C10 edit
~ A-UI-1 MUST, with a mouse wheel and in both styles, turn the view about the vertical by 15° per notch while Option (Alt) is held and move it by a tenth of the viewport's height per notch while Control is held, [-in the direction of the wheel, -]taking the [-step-]{+turn+} from whichever axis of the wheel [-moved.-]{+moved and the move along the axis that moved, each in the direction that the same two-finger drag has.+}
@ C14 insert after C13
+ A-UI-1 MUST keep what a two-finger drag does, chosen by the keys held when it begins, until its momentum has run out, whatever keys are pressed or released meanwhile.
@ C15 insert after C14
+ A-UI-1 MUST keep the keyboard in the 3D view when Alt is released after scrolling with it, instead of passing it to the menu bar.

## Files

```diff
--- /dev/null
+++ b/TC-7.md
@@ -0,0 +1,11 @@
+---
+id: TC-7
+title: One gesture, one move, and no menu after Alt
+verifies: [C14, C15]
+---
+
+Qt Test, shell.
+
+**Given** the 100 mm box, and for the second part a menu bar inside the window.
+**When** a two-finger drag begins with no modifier, with Option (Alt) or with Control, the modifier changes to each of the three while the drag goes on and while its momentum runs, with and without an end reported before the momentum, and then a new drag begins; and then Alt is pressed and released, once with a wheel notch between and once without.
+**Then** every step of the first drag does what the drag began with and the new drag does what its own modifier says; after the wheel notch the 3D view still has the keyboard and no menu is active, and without it the menu bar has the keyboard.
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,5 @@
 
-Qt on macOS reports the Command key as Control and the Control key as Meta, so C11 names the modifiers Qt reports. Windows and Linux turn Alt + wheel into a sideways step, which is why C10 takes the step from either axis. macOS turns Shift + wheel sideways too, which the zoom already allows for.
+Qt on macOS reports the Command key as Control and the Control key as Meta, so C11 names the modifiers Qt reports. Windows and Linux turn Alt + wheel into a sideways step, which is why C10 takes the step from either axis. macOS turns Shift + wheel sideways too, which the zoom already allows for. A wheel turned up with Option turns the view as two fingers dragged to the right do.
+
+A two-finger drag goes on by itself after the fingers lift. C14 keeps it from changing from one move to another halfway when a key is let go. On Windows and Linux a menu bar takes the keyboard when Alt is pressed and released by itself, and Qt does not count the wheel as a use of Alt; C15 is about that.
 
```

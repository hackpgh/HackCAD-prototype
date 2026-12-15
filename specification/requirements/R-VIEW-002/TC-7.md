---
id: TC-7
title: One gesture, one move, and no menu after Alt
verifies: [C14, C15]
---

Qt Test, shell.

**Given** the 100 mm box, and for the second part a menu bar inside the window.
**When** a two-finger drag begins with no modifier, with Option (Alt) or with Control, the modifier changes to each of the three while the drag goes on and while its momentum runs, with and without an end reported before the momentum, and then a new drag begins; and then Alt is pressed and released, once with a wheel notch between and once without.
**Then** every step of the first drag does what the drag began with and the new drag does what its own modifier says; after the wheel notch the 3D view still has the keyboard and no menu is active, and without it the menu bar has the keyboard.

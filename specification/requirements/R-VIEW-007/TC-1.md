---
id: TC-1
title: Four looks
verifies: [C1, C2, C4]
---

Qt Test, shell.

**Given** a closed housing with a bearing inside, isometric view.
**When** each mode is chosen from the menu and captured; then Drawing is opened and Model again.
**Then** a new project starts in "Shaded with edges"; the housing hides the bearing in the two shaded modes and not in the other two; wireframe has no filled pixels; the button names the mode each time; and the mode is kept on return.

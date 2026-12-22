---
id: TC-2
title: Typing is typing
verifies: [C4, C7]
---

Qt Test, shell: `key_map_test`. The key map check is `keyClashes()` over the words of every tool.

**Given** the parameter name field with the focus, and then the viewport.
**When** "sefh" is typed in the field and S in the viewport; and the key map check runs on the register, and on a copy with Fillet and Chamfer both on F.
**Then** the field contains "sefh" and no tool started; in the viewport S starts Sketch; the register passes and the copy is refused, naming both commands.

---
id: SCR-MODEL-01.CR-9
target: SCR-MODEL-01
kind: revision
version: 0.13.0
date: 2026-12-18
issue: "#257"
summary: "SRC-40 (#257): a selected sketch ends only on Esc, another selection, Shift+click on it or the lists; a click or a box on empty space or on E7 keeps it (I4)"
pins: [definition@0.7.1]
from: ec797200a944
to: 597fe389518a
---

## Clauses

@ meta.source
- [SRC-38, SRC-15#p34, SRC-15#p35, SRC-16#p4, SRC-16#p5, SRC-16#p14, SRC-37]
+ [SRC-40, SRC-38, SRC-15#p34, SRC-15#p35, SRC-16#p4, SRC-16#p5, SRC-16#p14, SRC-37]
@ I4 edit
~ a click on a sketch row of E1 or a sketch card of the Sketches tab selects that sketch (S5), and Shift+click adds another or takes a selected one out again, each with its own E7, in the model tree or the Sketches tab; at most two selected sketches are drawn at a time, a third is left out; [-a-]{+it ends only on Esc, on another selection (a+} click on [-empty-]{+a+} [-space, Esc-]{+part,+} or [-another-]{+a+} [-selection-]{+box+} [-ends-]{+that encloses or crosses one), on Shift+click on+} it, {+or from E1 +}and{+ the Sketches tab;+} a click{+ or a box on empty space or on anything that is not a part keeps it, including a click or a box+} on E7 itself[- is not on empty space-] (I5); a double-click opens the sketch, which ends it.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,2 +6,2 @@
 
-The drawn sketch answers the pointer (I5, SRC-38): a click on it used to fall through to the empty space behind and deselect it, which confused the developer. It takes only its own lines, fills and label, and the rest of its plane only where no body is, so the faces of the model can still be picked around and in front of it.
+The drawn sketch answers the pointer (I5, SRC-38): a click on it used to fall through to the empty space behind and deselect it, which confused the developer. It takes only its own lines, fills and label, and the rest of its plane only where no body is, so the faces of the model can still be picked around and in front of it. A click or a box on empty space no longer ends the selection either (SRC-40): the developer found losing the sketch on a stray click confusing and expected it to happen often. Only Esc, picking something else, Shift+click on it or the lists let it go.
```

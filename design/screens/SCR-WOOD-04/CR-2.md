---
id: SCR-WOOD-04.CR-2
target: SCR-WOOD-04
kind: correction
version: pending
date: 2026-12-27
issue: "#78"
summary: "as built (#78): the test fit runs after each change of a project with joints and tells what a new joint leaves open; gaps up to 2 in; panels of a cabinet are refused; the build order leaves out references and screws of joints; the tool is called Test fit"
pins: [definition@0.12.1]
from: b677461b603b
to: ea68bfc9e660
---

## Clauses

@ E1 edit
~ Result line | last check | [-"All-]{+"✓ All+} joints fit" [-with-]{+in+} [-a green check mark,-]{+green,+} or [-"2-]{+"⚠ 2+} places to look [-at"-]{+at"; "Testing the fit …" while it runs+}
@ E2 edit
~ Places list | gaps and [-overlaps-]{+overlaps, largest first+} | "Gap 1/16 in · Shelf 2 in Left side", with "Fix fit" and [-"Show"-]{+"Show", in a frame that is amber for a gap and red and hatched for an overlap+}
@ E3 replace
- Build order | steps | numbered list of parts; drag to reorder
+ Build order | steps | numbered list of parts; drag to reorder, or Alt with the up and down arrows; a part that cannot go in at its step has a warning that names the parts in the way
@ E4 edit
~ Explode slider | — | from together to apart; [-"Play"-]{+"▶ Play"+} steps through the order{+ and turns into "❚❚ Pause"+}
@ E5 edit
~ Print order | — | adds the exploded sheet to the {+plans; grey with the reason as long as the +}plans{+ do not exist+}
@ S1 edit
~ state nothing to check: no joints → "Join two parts to test the [-fit"-]{+fit", without places and without a build order+}
@ I2 replace
- click a place → the view zooms to it
+ click a place or its "Show" → the parts come together and the view zooms to it; closing the tool brings back the view as it was
@ I3 edit
~ Space → plays or pauses; left and right arrows [-step-]{+step, also while the slider has the keyboard+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Report on one side, rehearsal on the other: both answer "will it go together?"
+
+> **As built (#78).** The tool is on the panel of the properties like every other tool, so its heading "Test fit" stands under "Properties". The places take room only while there are any. The outlines carry their size in the view, with a sign beside the word, so that a gap and an overlap can be told apart without colour. The first part takes its second of the play too. There is no button that brings back the proposed order; Undo does.
```

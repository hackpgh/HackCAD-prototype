---
id: R-FAB-001.CR-1
target: R-FAB-001
kind: revision
version: pending
date: 2026-12-26
issue: "#74"
summary: "as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process"
from: 16a8839aff6b
to: 10778d1960b4
---

## Clauses

@ meta.source
- [F-FAB-1.C1, F-FAB-1.AC1]
+ [F-FAB-1.C1, F-FAB-1.C4, F-FAB-1.AC1, F-FAB-1.AC4]
@ meta.design
- [SCR-WOOD-09.E1, SCR-WOOD-09.E2, SCR-WOOD-09.S1, SCR-WOOD-09.I1, SCR-WOOD-09.I2, SCR-WOOD-09.A1]
+ [SCR-WOOD-09.E1, SCR-WOOD-09.E2, SCR-WOOD-09.E3, SCR-WOOD-09.S1, SCR-WOOD-09.S2, SCR-WOOD-09.S4, SCR-WOOD-09.I1, SCR-WOOD-09.I2, SCR-WOOD-09.A1]
@ C3 edit
~ A-DOC-1 MUST give a library part inserted as Part the process of its library [-entry-]{+entry:+} [-(bought-]{+bought+} when [-it-]{+the entry says so or names no process, except for a member's own part, which then+} has [-none),-]{+the process of C2; one inserted as Footprint bought;+} and one inserted as [-Reference-]{+Reference,+} [-the-]{+and+} [-process-]{+a reference file,+} ref.
@ C4 edit
~ A-DOC-1 MUST change the process of all selected bodies as one undoable step, and keep it through rebuilds, saving and a change of project [-type.-]{+type, for which it writes down the process of each body that the new type would change; a body inserted as Reference or Footprint MUST keep its process, which only Insert as changes, and is left out when others are changed.+}
@ C5 edit
~ A-DOC-1 MUST give the bodies of a [-split-]{+split, a pattern+} or a [-pattern-]{+mirror+} the process of the body they came [-from.-]{+from, until the member chooses another for one of them.+}
@ C6 edit
~ A-UI-1 MUST show the process beside each body in the model tree as an icon and a word in the colours print blue, cut amber, laser red, CNC orange, cast slate, bought pink, ref grey, and open the choice of seven on a [-click.-]{+click; the same chip stands in the properties of a selected body.+}
@ C7 insert after C6
+ A-UI-1 MUST list, while a process is chosen above the model tree, only the bodies made that way with their parts, and all of them again with "Show all".

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** Every body is made in exactly one way: print, cut, laser, CNC, cast, bought or ref (reference only). New bodies start with the usual one for the project type: cut for woodworking, print for 3D print and electronics, CNC for machining. A library part is bought unless its entry says otherwise; a part inserted as a reference is ref. Pieces of a split body and copies in a pattern keep the process. The member clicks the chip beside a body to change it, for several bodies at once if they are selected, and can undo it in one step. The chip shows an icon and a word, and a colour: print blue, cut amber, laser red, CNC orange, cast slate, bought pink, ref grey.
+**Requirement.** Every body is made in exactly one way: print, cut, laser, CNC, cast, bought or ref (reference only). New bodies start with the usual one for the project type: cut for woodworking, print for 3D print and electronics, CNC for machining. A library part is bought unless its entry says otherwise; a part that members made themselves starts like any other body; a part inserted as a reference is ref, and one inserted as a footprint is bought, and both change only with Insert as. Pieces of a split body and copies in a pattern or a mirror start with the process of the body they came from. A change of the project type leaves every body as it was: the project then keeps the process of each body that would have changed, so a printed body keeps the Print tab open in a woodworking project too. The member clicks the chip beside a body to change it, for several bodies at once if they are selected, and can undo it in one step. The chip shows an icon and a word, and a colour: print blue, cut amber, laser red, CNC orange, cast slate, bought pink, ref grey. The list "Process" above the tree narrows it to the bodies made in one way.
 
```

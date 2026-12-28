---
id: R-FAB-002.CR-4
target: R-FAB-002
kind: correction
version: pending
date: 2026-12-28
issue: "#82"
summary: "as built (#82): the choice, the order and the paper are kept with the project when the plans are exported (C6); a part that cannot be computed gets no page and is named (new C8, TC-4); what counts as a curved edge, templates ticked at first"
from: 7f764432d21d
to: b91d13db137d
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A body marked ref is something to design around, such as the mill on its stand. It takes part in overlap checks and measurements, and in nothing else: not in files for the printer or the laser, not in the cut list, the order, the layout or the plans, and not in the bill of materials. Bought parts are not exported either, but they are in the bill of materials. Print plates, the check against the printer's bed and the filament take only print bodies, and cut lists only cut ones. One rule in the core says which bodies count in which output (`core::print::counts`), and every output asks it, the cut list, the order and the layout (#81) among them. The plans' part pages (C2) are not built yet and will ask it too. If a member picks one body by hand and exports just that, they get it, whatever its process.
+**Requirement.** A body marked ref is something to design around, such as the mill on its stand. It takes part in overlap checks and measurements, and in nothing else: not in files for the printer or the laser, not in the cut list, the order, the layout or the plans, and not in the bill of materials. Bought parts are not exported either, but they are in the bill of materials. Print plates, the check against the printer's bed and the filament take only print bodies, and cut lists only cut ones. One rule in the core says which bodies count in which output (`core::print::counts`), and every output asks it, the cut list, the order, the layout (#81) and the plans' part pages (#82) among them. If a member picks one body by hand and exports just that, they get it, whatever its process.
 
```

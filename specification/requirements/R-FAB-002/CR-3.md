---
id: R-FAB-002.CR-3
target: R-FAB-002
kind: correction
version: pending
date: 2026-12-27
issue: "#81"
summary: "as built (#81): the cut list, the order and the layout ask the same rule; the part pages of the plans come with #82"
from: d47ca7cd3783
to: 7f764432d21d
---

## Clauses

(none)

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,2 +1,2 @@
-**Requirement.** A body marked ref is something to design around, such as the mill on its stand. It takes part in overlap checks and measurements, and in nothing else: not in files for the printer or the laser, not in the cut list, the order, the layout or the plans, and not in the bill of materials. Bought parts are not exported either, but they are in the bill of materials. Print plates, the check against the printer's bed and the filament take only print bodies, and cut lists only cut ones. One rule in the core says which bodies count in which output (`core::print::counts`), and every output asks it, also those that are not built yet. If a member picks one body by hand and exports just that, they get it, whatever its process.
+**Requirement.** A body marked ref is something to design around, such as the mill on its stand. It takes part in overlap checks and measurements, and in nothing else: not in files for the printer or the laser, not in the cut list, the order, the layout or the plans, and not in the bill of materials. Bought parts are not exported either, but they are in the bill of materials. Print plates, the check against the printer's bed and the filament take only print bodies, and cut lists only cut ones. One rule in the core says which bodies count in which output (`core::print::counts`), and every output asks it, the cut list, the order and the layout (#81) among them. The plans' part pages (C2) are not built yet and will ask it too. If a member picks one body by hand and exports just that, they get it, whatever its process.
 
```

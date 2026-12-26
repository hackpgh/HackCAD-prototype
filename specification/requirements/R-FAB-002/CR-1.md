---
id: R-FAB-002.CR-1
target: R-FAB-002
kind: revision
version: pending
date: 2026-12-26
issue: "#74"
summary: "as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process"
from: fc89544ab64e
to: 9a7a55f44279
---

## Clauses

@ C3 edit
~ A-PRT-1 MUST leave every body that is not print off the [-plates-]{+plates, out of the bed check+} and out of the filament estimate.

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1,4 +1,4 @@
-**Requirement.** A body marked ref is something to design around, such as the mill on its stand. It takes part in overlap checks and measurements, and in nothing else: not in files for the printer or the laser, not in the cut list, the order, the layout or the plans, and not in the bill of materials. Bought parts are not exported either, but they are in the bill of materials. Print plates take only print bodies, and cut lists only cut ones. If a member picks one body by hand and exports just that, they get it, whatever its process.
+**Requirement.** A body marked ref is something to design around, such as the mill on its stand. It takes part in overlap checks and measurements, and in nothing else: not in files for the printer or the laser, not in the cut list, the order, the layout or the plans, and not in the bill of materials. Bought parts are not exported either, but they are in the bill of materials. Print plates, the check against the printer's bed and the filament take only print bodies, and cut lists only cut ones. One rule in the core says which bodies count in which output (`core::print::counts`), and every output asks it, also those that are not built yet. If a member picks one body by hand and exports just that, they get it, whatever its process.
 
-**Rationale.** TU-2 (SRC-15#p21). Exporting a hand-picked body is assumed: a clear request should not be refused.
+**Rationale.** TU-2 (SRC-15#p21). Exporting a hand-picked body is assumed: a clear request should not be refused. It is offered only when that body alone is picked: among several, ref and bought ones are left out.
 
```

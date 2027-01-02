---
id: R-ELEC-003.CR-2
target: R-ELEC-003
kind: clarification
version: pending
date: 2027-01-02
issue: 133
summary: "As built (#133): the names of the holes in a layout of several full breadboards"
from: 4f2492fc830a
to: 5c46fd01bdfd
---

## Clauses

@ C11 edit
~ A-ELEC-1 MUST name the holes by row and column ("a18"), with row j of a breadboard at the top and column 1 at the left, and the holes of a rail by the sign of the rail and the number of the hole in it ("+3", [-"bottom-3").-]{+"bottom-3"), and put the number of the board before the name on the second to fourth board of a layout of several full breadboards ("2:a18", "2:+3").+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -15,2 +15,4 @@
 
+A layout that is made by Show as breadboard (R-ELEC-045) can be two to four full breadboards, one below the other. They are one layout, but no hole of one is joined to a hole of another. The Add board dialog offers single boards only.
+
 **Rationale.** The map of joined holes is what makes the shorted-part warning, the hover help and the count of open connections possible. The breadboards are those of BusBoard Prototype Systems, from its data sheets BB830 Rev 7, BB400 Rev 7 and BB170 Rev 4.00 (checked 2026-12-28): hole counts, the place of the rail holes and rails that run through from end to end. The BB830 sheet gives no size in millimetres; 165.1 × 52.7 mm is measured from its drawing. Other makers split the rails of a full board in the middle; on such a board the two halves need a wire that HackCAD does not ask for. The bus-pattern board follows the data sheet SB400 Rev 4.00, without its two extra rails and the pads along its centre line. Perfboard and stripboard have the size of their holes, columns × rows × 2.54 mm. The size limits and the 24 × 18 start size are our own.
```

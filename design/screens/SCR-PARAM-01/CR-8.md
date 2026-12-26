---
id: SCR-PARAM-01.CR-8
target: SCR-PARAM-01
kind: revision
version: pending
date: 2026-12-26
issue: "#73"
summary: "as built (#73): the lumber and sheet goods library, the stock of a project, and the way to a stock from the Parameters panel"
pins: [definition@0.12.1]
from: ef1e40ded410
to: bcc8b641d60d
---

## Clauses

@ E6 edit
~ Where it lives link | on printer and material rows: "From Prusa [-MK4"-]{+MK4", "From Plywood, 3/4 in (birch)"+} |{+ that of a stock closes the panel and+} opens the [-printer-]{+stock+} [-profile or-]{+in+} the [-stock-]{+properties (SCR-WOOD-01); that of a printer is off, saying that it comes later+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,3 +2,3 @@
 
-Built so far (#22, #23): everything but the Variants tab, which is disabled and says that variants come in a later version, and the link to the profile or the stock, which is disabled until those have a place of their own (issues 48 and 73).
+Built so far (#22, #23): everything but the Variants tab, which is disabled and says that variants come in a later version, and the link to the printer profile, which is disabled until a profile has a place of its own. The link to a stock works since #73.
 
```

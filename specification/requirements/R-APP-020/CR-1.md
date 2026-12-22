---
id: R-APP-020.CR-1
target: R-APP-020
kind: correction
version: pending
date: 2026-12-22
issue: "#138"
summary: "as built (#138): TC-3 clicks 'Open the release page' of the update check, since no library part has a datasheet link (R-LIB-001 C3)"
from: d2a3891e89c5
to: 3ed760e15409
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -8,4 +8,4 @@
 
-**Given** a library part with a datasheet link.
-**When** the part is inserted and selected, and then its link is clicked.
-**Then** the handler is called once, only after the click, with that address.
+**Given** the update check found a newer version, so that page "Network" of the settings shows "Open the release page" (DLG-SHELL-03.S5). No library part has a datasheet link: R-LIB-001 C3 keeps a part to the fields that describe it.
+**When** the page is shown, and then the button is clicked.
+**Then** the handler is not called on showing; it is called once, after the click, with the release page's https address.
```

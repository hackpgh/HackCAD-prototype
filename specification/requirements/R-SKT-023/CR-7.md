---
id: R-SKT-023.CR-7
target: R-SKT-023
kind: correction
version: 0.14.7
date: 2026-12-18
issue: "#239"
summary: "as built (#239): a radius and a diameter of one circle are one kind and a reference that is there counts too, its click saying it is measured; the two-item hint; R-SKT-023 TC-3 adds the clashing width as a rule, since the Dimension tool places a width the halves decide as a reference"
from: fc2f00a4b20d
to: 748266dfba16
---

## Clauses

(none)

## Files

```diff
--- a/TC-3.md
+++ b/TC-3.md
@@ -10,3 +10,3 @@
 
-**When** 50 is typed for the width; the view is zoomed; Esc is pressed.
+**When** a width of 50 is added as a rule (the Dimension tool places the width the halves decide as a reference, R-SKT-049 C6); the view is zoomed; Esc is pressed.
 
```

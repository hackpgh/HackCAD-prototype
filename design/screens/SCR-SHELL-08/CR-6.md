---
id: SCR-SHELL-08.CR-6
target: SCR-SHELL-08
kind: correction
version: 0.17.4
date: 2026-12-30
issue: "#402"
summary: "design audit (#402): as built - suggested joints are fixed, display and see-through behaviour, fit and feed defaults, text messages, sketch pattern path, unbuilt parts of the assembly and board screens marked with their issues"
pins: [definition@0.12.4]
from: 0ae516e8a23a
to: 1f0bb59faba3
---

## Clauses

@ E4 edit
~ "Free parts" list | parts not fully placed | a click selects the [-part-]{+part. Free parts are not counted yet, so the list and "free" in E1 are not there (#105)+}
@ I5 insert after I4
+ a click on a see-through part picks the selected part when that lies behind it, else the see-through part; parts turn see-through in Model and Assembly, in the two shaded display modes only

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-**As built (#63).** E1 to E3 are built, and E5 with #107. E4 and the "2 free" in E1 wait for joints, so the mockup shows more than the app does today. The dashed line of the pill is whole while the pointer or the keys are on it.
+**As built.** E1 to E3 and E5 are built. E4 and the "2 free" in E1 are not counted yet (#105), so the mockup shows more than the app does today. The dashed line of the pill is whole while the pointer or the keys are on it.
```

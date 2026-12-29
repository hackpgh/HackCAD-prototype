---
id: SCR-SHELL-08.CR-5
target: SCR-SHELL-08
kind: correction
version: pending
date: 2026-12-28
issue: "#107"
summary: "as built (#107): the see-through line says how many parts and which"
pins: [definition@0.12.3]
from: d4494130ff7f
to: 0ae516e8a23a
---

## Clauses

@ E5 edit
~ "See-through" line | the view | "Parts in front are [-see-through"-]{+see-through: 1" with their number, and under it their names, at most 12 and then "3 more",+} while that is [-active-]{+active; E1 says "1 see-through"+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -54,3 +54,3 @@
           Separator()
-          HStack(spacing: 8) { Text("Parts in front are see-through").id("E5").ref("F-VIEW-4.AC1"); Callout(5) }
+          HStack(spacing: 8) { VStack(alignment: .leading, spacing: 1) { Text("See-through").bold(); Text("Parts in front are see-through: 1"); Text("Case, front shell").font(.caption).foregroundStyle(.secondary) }.id("E5").ref("F-VIEW-4.AC1"); Callout(5) }
         }
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,2 @@
 
-**As built (#63).** E1 to E3 are built. E4 and E5, and the "2 free" in E1, come with assemblies, so the mockup shows more than the app does today. The dashed line of the pill is whole while the pointer or the keys are on it.
+**As built (#63).** E1 to E3 are built, and E5 with #107. E4 and the "2 free" in E1 wait for joints, so the mockup shows more than the app does today. The dashed line of the pill is whole while the pointer or the keys are on it.
```

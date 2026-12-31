---
id: R-CAM-027.CR-2
target: R-CAM-027
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96), after a review: files left from earlier posts are named, arcs say from where their centre counts, names of files differ for certain, a scale is a factor, commands that may hide a spindle start are refused, and any change of the profile that changes a file makes a dry run due again"
from: d50eb6b157cc
to: 5976af4f2c73
---

## Clauses

@ C9 edit
~ A-PROF-1 MUST forget the confirmation when {+anything in +}the machine's{+ profile changes that changes what a file does:+} travel, axis directions, scales, units, file [-mode or-]{+mode,+} template [-change.-]{+and controller, spindle, speeds and feeds, probe, how Z is set and measured, and tapping.+}

## Files

```diff
--- a/TC-2.md
+++ b/TC-2.md
@@ -10,3 +10,3 @@
 
-**When** both open the dialog; the second then chooses another machine; then the Shapeoko's travel is edited.
+**When** both open the dialog; the second then chooses another machine; then the Shapeoko's travel is edited, and in further runs each other value that changes what a file does.
 
--- a/prose.md
+++ b/prose.md
@@ -7,3 +7,3 @@
 - The profile store must keep, for each member and each machine, whether a dry run has been confirmed, and must turn dry run on by default until that member has confirmed one there.
-- The profile store must forget the confirmation when the machine's travel, axis directions, scales, units, file mode or template change.
+- The profile store must forget the confirmation when anything in the machine's profile changes that changes what a file does: travel, axis directions, scales, units, file mode, template and controller, spindle, speeds and feeds, probe, how Z is set and measured, and tapping.
 - The G-code post must apply all posting checks to a dry run, including the Z travel from the zero point up to the raised safe height, and must refuse a dry run that does not fit, with both values.
@@ -13,3 +13,3 @@
 
-**As built.** The confirmation is kept in the settings of the member on this computer. The check box for it is there only after dry-run files were saved for the machine as it is now, and it asks for a run that the member watched. An answer to the question counts only while the dialog is open.
+**As built.** The confirmation is kept in the settings of the member on this computer. The check box for it is there only after dry-run files were saved for the machine as it is now, and it asks for a run that the member watched. An answer to the question counts only while the dialog is open. The profile is compared as a whole, so that a value added later counts too. Only its name, its sources and what is there to plan with, such as the acceleration, are left out.
 
```

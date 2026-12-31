---
id: DLG-CAM-03.CR-4
target: DLG-CAM-03
kind: correction
version: pending
date: 2026-12-31
issue: "#96"
summary: "as built (#96), after a review: files left from earlier posts are named, arcs say from where their centre counts, names of files differ for certain, a scale is a factor, commands that may hide a spindle start are refused, and any change of the profile that changes a file makes a dry run due again"
pins: [definition@0.12.4]
from: f410ffd572e9
to: 9810384e5e52
---

## Clauses

@ E8 edit
~ The dry run went well | member | Check box shown after dry-run files were saved for this machine; a change of the machine's [-travel,-]{+profile+} [-axes,-]{+that+} [-units,-]{+changes what a+} file [-mode or template-]{+does+} takes the confirmation back
@ S7 insert after S6
+ state files left: files of an earlier post are still there and this post does not replace them → their names: in the warning colour "no longer matching this job" with "Do not run them." for old ones, and "Also there from an earlier post of the same job" with "Look at the name before you start a file." for the others

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -87,2 +87,4 @@
     Text("2 files saved").bold()
+    Text("From an earlier post, and no longer matching this job: router-table-top_C.nc. Do not run them. HackCAD does not delete them.").foregroundStyle(.red)
+    Text("Also there from an earlier post of the same job: router-table-top_A.nc, router-table-top_B.nc. Look at the name before you start a file.")
     HStack(spacing: 8) { CheckBox("The dry run went well").id("E8"); Callout(8) }
```

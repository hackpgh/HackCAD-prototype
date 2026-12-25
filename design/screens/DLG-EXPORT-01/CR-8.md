---
id: DLG-EXPORT-01.CR-8
target: DLG-EXPORT-01
kind: correction
version: pending
date: 2026-12-25
issue: "#70"
summary: "as built (#70): the PDF options, the ways to them, and Qt's PDF writer"
pins: [definition@0.11.2]
from: ad45dcd48720
to: 41acac4fba2a
---

## Clauses

@ E2 edit
~ "Format" choice: "STL", "3MF", "STEP", "DXF", "SVG", "PDF" | the selection | only the formats valid for it; DXF and SVG continue in DLG-EXPORT-02, PDF in [-DLG-EXPORT-03;-]{+DLG-EXPORT-03,+} [-PDF-]{+which+} is [-not-]{+always+} [-shown-]{+enabled+} [-until-]{+and offers+} a [-sheet-]{+new+} [-can-]{+drawing+} [-be-]{+when+} [-exported;-]{+there is none;+} DXF and SVG are shown but disabled, with a tip that says to select a flat face or to right-click a face or a sketch ▸ Export for cutting, until a flat face is selected; with "STEP" a second choice stands beside it, "AP242" at first or "AP214"
@ I1 edit
~ entry: Ctrl/Cmd+E, File ▸ [-Export,-]{+Export (both open DLG-EXPORT-03 instead while Drawing is open),+} "Export" in command search, or "Export" on any toolbar as the toolbars that have it are built; "Export 3MF" on the Print tab opens it with 3MF and the bodies marked for printing

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -11,3 +11,3 @@
     FormLayout {
-      FormRow("Format:") { Choice(items: ["STL", "3MF", "STEP"], now: "STL").id("E2"); Callout(2) }
+      FormRow("Format:") { Choice(items: ["STL", "3MF", "STEP", "DXF", "SVG", "PDF"], now: "STL").id("E2"); Callout(2) }
       FormRow("Quality:") { HStack(spacing: 8) { Choice(items: ["Draft", "Normal", "Fine"], now: "Normal"); Text("0.1 mm").foregroundStyle(.secondary) }.id("E3"); Callout(3) }
```

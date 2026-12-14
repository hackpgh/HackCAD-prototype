---
id: DLG-EXPORT-03.CR-1
target: DLG-EXPORT-03
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 56c93ea4ffc7
to: 3402ebb6e6a3
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,19 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/output"
+@Screen(title: "PDF options", id: "DLG-EXPORT-03", device: .fit, chrome: "windows", window: "dialog")
+
+VStack(alignment: .leading, spacing: 12) {
+  HStack(spacing: 12) { Text("Sheets").bold(); HStack(spacing: 16) { RadioButton("This sheet"); RadioButton("All sheets", checked: true) }.id("E1"); Callout(1) }
+  VStack(spacing: 8) {
+    Image("DLG-EXPORT-03/page.svg").resizable().frame(width: 504, height: 396)
+    HStack(spacing: 10) { PushButton("◀"); Text("Page 1 of 4"); PushButton("▶"); Spacer(); Text("1:4 on Letter").bold(); Callout(2) }
+  }
+  .id("E2")
+  HStack(spacing: 8) {
+    Text("Print at Actual size to keep the scale").id("E3"); Callout(3)
+    Spacer()
+    PushButton("Export PDF", default: true).state(.focused).id("E4"); Callout(4)
+  }
+}
+.padding(16).frame(width: 536)
--- /dev/null
+++ b/page.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 420 330" width="420" height="330" font-family="Helvetica,Arial,sans-serif" font-size="13" stroke-linejoin="round"><rect width="420" height="330" fill="#dde1e5"/><rect x="15" y="15" width="396" height="306" fill="#c3c8ce" stroke="none" stroke-width="1.3" /><rect x="12" y="12" width="396" height="306" fill="#fff" stroke="#9aa1a9" stroke-width="1" /><rect x="21" y="21" width="378" height="288" fill="none" stroke="#222" stroke-width="1.2" /><rect x="36" y="52" width="216" height="101.2" fill="#fff" stroke="#222" stroke-width="1.2" /><rect x="36" y="199.2" width="216" height="6.5" fill="#fff" stroke="#222" stroke-width="1.2" /><path d="M183.5 279.3L150 298.6L150 295.5L183.5 276.2z" fill="#ffffff" stroke="#222" stroke-width="1.1" /><path d="M150 298.6L78.5 257.4L78.5 254.3L150 295.5z" fill="#eef0f2" stroke="#222" stroke-width="1.1" /><path d="M112 234.9L183.5 276.2L150 295.5L78.5 254.3z" fill="#ffffff" stroke="#222" stroke-width="1.1" /><rect x="274" y="199.2" width="101.2" height="6.5" fill="#fff" stroke="#222" stroke-width="1.2" /><path d="M36 52L36 33" stroke="#666" stroke-width="0.8" fill="none" /><path d="M252 52L252 33" stroke="#666" stroke-width="0.8" fill="none" /><path d="M36 38L252 38" stroke="#222" stroke-width="0.9" fill="none" /><path d="M36 38L43 40.5L43 35.5z" fill="#222" stroke="none" stroke-width="0" /><path d="M252 38L245 35.5L245 40.5z" fill="#222" stroke="none" stroke-width="0" /><rect x="133.5" y="30" width="21" height="16" fill="#fff" stroke="none" stroke-width="1.3" /><text x="144" y="42" font-size="12" text-anchor="middle" fill="#222" >24</text><path d="M252 52L297 52" stroke="#666" stroke-width="0.8" fill="none" /><path d="M252 153.2L297 153.2" stroke="#666" stroke-width="0.8" fill="none" /><path d="M292 52L292 153.2" stroke="#222" stroke-width="0.9" fill="none" /><path d="M292 52L294.5 59L289.5 59z" fill="#222" stroke="none" stroke-width="0" /><path d="M292 153.2L289.5 146.2L294.5 146.2z" fill="#222" stroke="none" stroke-width="0" /><rect x="268.6" y="93.6" width="46.9" height="18" fill="#fff" stroke="none" stroke-width="1.3" /><text x="292" y="106.6" font-size="12" text-anchor="middle" fill="#222" >11 1/4</text><text x="144" y="167.2" font-size="11" text-anchor="middle" fill="#222" >Top</text><text x="144" y="218.7" font-size="11" text-anchor="middle" fill="#222" >Front</text><text x="324.6" y="218.7" font-size="11" text-anchor="middle" fill="#222" >Right</text><rect x="219" y="249" width="105" height="20" fill="#fff" stroke="#222" stroke-width="0.8" /><rect x="324" y="249" width="75" height="20" fill="#fff" stroke="#222" stroke-width="0.8" /><text x="223" y="257" font-size="7" fill="#555" >Name</text><text x="223" y="266" font-size="10" fill="#222" >Shelf</text><text x="328" y="257" font-size="7" fill="#555" >Scale</text><text x="328" y="266" font-size="10" fill="#222" >1:4</text><rect x="219" y="269" width="105" height="20" fill="#fff" stroke="#222" stroke-width="0.8" /><rect x="324" y="269" width="75" height="20" fill="#fff" stroke="#222" stroke-width="0.8" /><text x="223" y="277" font-size="7" fill="#555" >Material</text><text x="223" y="286" font-size="10" fill="#222" >Plywood, 3/4 in</text><text x="328" y="277" font-size="7" fill="#555" >Units</text><text x="328" y="286" font-size="10" fill="#222" >Inches</text><rect x="219" y="289" width="105" height="20" fill="#fff" stroke="#222" stroke-width="0.8" /><rect x="324" y="289" width="75" height="20" fill="#fff" stroke="#222" stroke-width="0.8" /><text x="223" y="297" font-size="7" fill="#555" >Date</text><text x="223" y="306" font-size="10" fill="#222" >12 Dec 2026</text><text x="328" y="297" font-size="7" fill="#555" >Sheet</text><text x="328" y="306" font-size="10" fill="#222" >1 of 4</text></svg>
\ No newline at end of file
```

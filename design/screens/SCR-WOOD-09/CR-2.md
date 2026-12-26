---
id: SCR-WOOD-09.CR-2
target: SCR-WOOD-09
kind: revision
version: pending
date: 2026-12-26
issue: "#74"
summary: "as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process"
pins: [definition@0.12.1]
from: 9c336fbc8c31
to: a620da77c309
---

## Clauses

@ E1 edit
~ Chip | every body in the model [-tree-]{+tree, in a column at the right of the names; also in the properties of a selected body+} | icon and word: "print" blue, "cut" amber, "laser" red, "CNC" orange, "cast" slate, "bought" pink, "ref" grey
@ E2 replace
- Chip menu | — | the seven processes, each with one line: "Reference only: checked, never made"
+ Chip menu | — | the seven processes, each with its icon, one line and at the right the word of its chip: "Reference only: checked, never made"; the one that the body has is marked; "Process" in the context menu of a body opens the same menu
@ E3 edit
~ Process filter | top of the model tree | "All" and the processes in [-use-]{+use; it is there once the project has a body+}
@ E4 edit
~ By process | export {+window, a +}window{+ of its own+} | one row per process with its bodies and its files: "Cut · [-12-]{+‹n›+} parts · [-cut-]{+cut-list.csv,+} [-list, plans",-]{+plans.pdf",+} "Laser · 1 part · [-DXF";-]{+‹stock›.dxf", "3D print · ‹n› parts · ‹project›.3mf";+} a project with a [-wiring list-]{+circuit+} or a board also has "Electronics · [-wiring-]{+1+} [-list"-]{+list · wiring-list.csv"; the names of the bodies stand under the title+}
@ E5 insert after E4
+ Folder | — | "Save to" with the folder the member exported to last, else the folder of the project, and "Browse…"
@ S1 edit
~ state ref: → the body is drawn grey and [-see-through-]{+see-through,+} [-with-]{+and its chip has+} a lock [-icon-]{+icon; a reference from the library or a file has the lock before its name too+}
@ S2 edit
~ state filtered: → the tree shows a line "Showing print only · Show [-all"-]{+all", the bodies of that process and their parts, without sketches and steps; a filter whose last body goes returns to "All"+}
@ S3 edit
~ state nothing to write: a group has no file format yet or no parts ready → its row is grey with the reason{+ below it: "Nothing to write yet: HackCAD cannot make these 2 files yet."; the other rows can be exported+}
@ S4 insert after S3
+ state fixed: the body is a reference or a footprint from the library or a file → the menu opens with every process greyed and a line at the top, "This is a reference: it is looked at, not made" or "This is a footprint: only its cuts are made"; Insert as changes it
@ S5 insert after S4
+ state folder is there: → "There is a folder ‹name› already. Replace the files in it that have the same names? Its other files stay." with "Keep" and "Replace"; nothing is written before the answer
@ S6 insert after S5
+ state working: → "Writing the files…"; "Cancel" stops it until the first file is written, then "Stopped; no file was written"
@ S7 insert after S6
+ state done: → "‹n› files written into ‹folder›" with "Show in folder", and "Left out: ‹groups›" when some were; "Cancel" becomes "Close"
@ S8 insert after S7
+ state nothing made: every body is ref or bought → "Nothing here is made: every body is a reference or is bought. Click the chip of a body in the model tree to change that."; "Export all" is disabled
@ I2 replace
- several bodies selected → the change applies to all of them
+ several bodies selected → the change applies to all of them, but for references and footprints among them, which keep theirs; the chip of a body that is not selected changes that body alone
@ I3 edit
~ [-Export-]{+File+} ▸ [-"By-]{+"Export+} [-process"-]{+by process…"+} ▸ "Export all" → writes a folder per [-process-]{+process; the command search finds it too+}
@ I4 insert after I3
+ click a row of the export window → its bodies are selected, so that the view and the tree show them
@ A1 edit
~ chips are never colour alone; they are announced as "Process: [-laser"-]{+laser"; Tab reaches a chip and Space or Enter opens its menu; a change of the filter is announced+}

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -11,3 +11,4 @@
   var body: some View {
-    HStack(spacing: 8) { Text(now ? "✓" : "").frame(width: 12); WoodChip(process: process); Text(line); Spacer() }
+    let look = process == "print" ? ("cube", "#3578d8") : process == "cut" ? ("hammer", "#b47a00") : process == "laser" ? ("bolt", "#e0444a") : process == "CNC" ? ("gear", "#e0590c") : process == "cast" ? ("square.stack", "#6f839c") : process == "bought" ? ("cart", "#d0479a") : ("lock", "#868e96")
+    HStack(spacing: 8) { Image(systemName: look.0).foregroundStyle(look.1).frame(width: 20).background(now ? .separator : .surface); Text(line); Spacer(); Text(process).frame(width: 50, alignment: .leading) }.frame(maxWidth: .infinity)
       .padding(4)
@@ -21,2 +22,3 @@
   var bodies: String
+  var reason: String = ""
   var body: some View {
@@ -24,3 +26,7 @@
       if process == "" { Spacer().frame(width: 74) } else { WoodChip(process: process) }
-      VStack(alignment: .leading, spacing: 1) { Text(title).bold(); Text(bodies).font(.caption).foregroundStyle(.secondary) }
+      VStack(alignment: .leading, spacing: 1) {
+        if reason == "" { Text(title).bold() } else { Text(title).foregroundStyle(.secondary) }
+        Text(bodies).font(.caption).foregroundStyle(.secondary)
+        if reason != "" { Text(reason).font(.caption).foregroundStyle(.secondary) }
+      }
       Spacer()
@@ -60,3 +66,3 @@
     VStack { Floating(width: 400) {
-      HStack(spacing: 8) { Text("Process").bold(); Callout(2) }
+      HStack { Spacer(); Callout(2) }
       VStack(alignment: .leading, spacing: 0) {
@@ -74,11 +80,11 @@
     VStack { Floating(width: 470) {
-      HStack(spacing: 8) { Text("Export").font(.headline); Spacer(); Text("✕") }
-      HStack(spacing: 8) { Text("By process").bold(); Callout(4) }
+      HStack(spacing: 8) { Text("By process").font(.headline); Callout(4); Spacer(); Text("✕") }
       VStack(spacing: 0) {
-        ExportRow(process: "cut", title: "Cut · 12 parts · cut list, plans", bodies: "Cabinet × 5, Drawers × 3, Pod × 4")
-        ExportRow(process: "laser", title: "Laser · 1 part · DXF", bodies: "Pod face")
-        ExportRow(process: "print", title: "Print · 3 parts · 3MF", bodies: "Enclosure, Enclosure lid, Collet rack")
-        ExportRow(process: "", title: "Electronics · wiring list", bodies: "Wires of the pod and the enclosure")
+        ExportRow(process: "cut", title: "Cut · 12 parts · cut-list.csv, plans.pdf", bodies: "Cabinet × 5, Drawers × 3, Pod × 4", reason: "Nothing to write yet: HackCAD cannot make these 2 files yet.")
+        ExportRow(process: "laser", title: "Laser · 1 part · Acrylic, 1-8 in.dxf", bodies: "Pod face")
+        ExportRow(process: "print", title: "3D print · 3 parts · mill-stand.3mf", bodies: "Enclosure, Enclosure lid, Collet rack")
+        ExportRow(process: "", title: "Electronics · 1 list · wiring-list.csv", bodies: "The wires of the circuit", reason: "Nothing to write yet: HackCAD cannot make this file yet.")
       }
       .frame(maxWidth: .infinity).background(.surface).border(.separator).id("E4")
+      HStack(spacing: 8) { Text("Save to"); LineEdit("Documents/HackCAD/exports"); PushButton("Browse…"); Callout(5) }.id("E5")
       HStack(spacing: 8) { Spacer(); PushButton("Cancel"); PushButton("Export all", default: true) }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 Chips live in the model tree of every project type. They are designed here because the woodworking stage is where they first matter.
+
+The menu is a normal menu of the system, not a card in the view, so that it can be used with the arrow keys and closes with Esc. The export has a window of its own, reached from the File menu like Batch export, because it takes no selection and no format. A row stays grey until HackCAD can make its files: the cut list, the plans, the wiring list and the pattern of a casting come with their own tools.
```

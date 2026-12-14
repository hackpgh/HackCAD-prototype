---
id: SCR-ELEC-08.CR-1
target: SCR-ELEC-08
kind: revision
version: 0.4.0
date: 2026-12-14
issue: 145
summary: Mockup added
pins: [definition@0.3.0]
from: 06e9320fe844
to: d736a189e4d3
---

## Clauses

(none)

## Files

```diff
--- /dev/null
+++ b/mockup.mockitdown
@@ -0,0 +1,141 @@
+import QtWidgets
+import "hackcad/shell"
+import "hackcad/elec"
+@Screen(title: "night-light — HackCAD", id: "SCR-ELEC-08", device: .fit, chrome: "none")
+
+struct SheetLine: View {
+  var a: String
+  var b: String
+  var c: String = ""
+  var body: some View {
+    HStack(spacing: 6) { Text(a).font(.caption).foregroundStyle(.black).frame(width: 46, alignment: .leading); Text(b).font(.caption).foregroundStyle(.black); Spacer(); Text(c).font(.caption).foregroundStyle(.black) }
+  }
+}
+struct SheetHead: View {
+  var text: String
+  var body: some View { Text(text).bold().foregroundStyle(.black) }
+}
+
+WindowAndStates(title: "night-light — HackCAD") window: {
+AppWindow(type: "Electronics", units: "mm · 0.01", selected: "Build sheet", hint: "The sheet always shows the current layout") tools: {
+  ToolSets()
+  Separator()
+  ToolButton("Back to the board")
+  Separator()
+  ToolButton("Board"); ToolButton("Place part"); ToolButton("Route"); ToolButton("Make jumper"); ToolButton("Auto layout ▾"); ToolButton("Design check"); ToolButton("Build sheet", checked: true); ToolButton("Board to 3D")
+} left: {
+  Label("Model tree")
+  TreeWidget {
+    TreeWidgetItem("Netlist")
+    TreeWidgetItem("Breadboard layout", hasChildren: true)
+    TreeWidgetItem("Milled board", expanded: true) {
+      ProcessChip(process: "CNC")
+      TreeWidgetItem("Parts × 6", hasChildren: true)
+      TreeWidgetItem("Connections 10 / 10", hasChildren: true)
+      TreeWidgetItem("J1 jumper")
+    }
+  }
+  .frame(maxHeight: .infinity)
+  Label("Library")
+  ListWidget { ListWidgetItem("Boards"); ListWidgetItem("Parts"); ListWidgetItem("Proto") }
+} viewport: {
+  VStack(spacing: 0) {
+    Spacer()
+    VStack(alignment: .leading, spacing: 12) {
+      HStack { Text("Build sheet · night-light · 1:1 on Letter").bold().foregroundStyle(.black); Spacer() }
+      HStack(alignment: .top, spacing: 18) {
+        VStack(alignment: .leading, spacing: 4) {
+          HStack(spacing: 6) { Callout(1); SheetHead(text: "Top") }
+          Image("SCR-ELEC-08/top.svg").resizable().frame(width: 220, height: 158).id("E1")
+        }
+        VStack(alignment: .leading, spacing: 4) {
+          HStack(spacing: 6) { Callout(2); SheetHead(text: "Underside: what you see while soldering") }
+          Image("SCR-ELEC-08/underside.svg").resizable().frame(width: 220, height: 158).id("E2")
+        }
+        .frame(width: 290)
+        VStack(alignment: .leading, spacing: 6) {
+          HStack(spacing: 6) { Callout(8); Text("Measure this line: it must be 50 mm.").font(.caption).foregroundStyle(.black) }
+          VStack(spacing: 0) {
+            Rectangle().fill(.black).frame(width: 154, height: 4)
+            HStack { Text("0").font(.caption).foregroundStyle(.black); Spacer(); Text("50 mm").font(.caption).foregroundStyle(.black) }
+          }
+          .frame(width: 154).id("E8")
+        }
+        Spacer()
+      }
+      Divider()
+      HStack(alignment: .top, spacing: 26) {
+        VStack(alignment: .leading, spacing: 5) {
+          HStack(spacing: 6) { Callout(3); SheetHead(text: "Assembly order (low parts first)") }
+          VStack(alignment: .leading, spacing: 5) {
+            SheetLine(a: "1  J1", b: "5V jumper", c: "0.3 in, red")
+            SheetLine(a: "2  U1", b: "2 × 15 female headers", c: "for the Nano")
+            SheetLine(a: "3  R1", b: "220 Ω", c: "red-red-brown")
+            SheetLine(a: "4  R2", b: "10 kΩ", c: "brown-black-orange")
+            SheetLine(a: "5  D1", b: "LED 5 mm red", c: "long leg to R1")
+            SheetLine(a: "6  S1", b: "Tactile 6 mm")
+            SheetLine(a: "7  LDR1", b: "GL5528")
+          }
+          .id("E3")
+        }
+        .frame(width: 330)
+        VStack(alignment: .leading, spacing: 14) {
+          VStack(alignment: .leading, spacing: 5) {
+            HStack(spacing: 6) { Callout(4); SheetHead(text: "Jumpers") }
+            VStack { SheetLine(a: "J1", b: "0.3 in · 7.6 mm", c: "red") }.id("E4")
+          }
+          VStack(alignment: .leading, spacing: 5) {
+            HStack(spacing: 6) { Callout(6); SheetHead(text: "Drill sizes") }
+            VStack(alignment: .leading, spacing: 5) {
+              Text("12 × 0.9 mm · parts and jumpers").font(.caption).foregroundStyle(.black)
+              Text("30 × 1.0 mm · headers").font(.caption).foregroundStyle(.black)
+              Text("4 × 3.2 mm · mounting").font(.caption).foregroundStyle(.black)
+            }
+            .id("E6")
+          }
+        }
+        .frame(width: 210)
+        VStack(alignment: .leading, spacing: 5) {
+          HStack(spacing: 6) { Callout(7); SheetHead(text: "Bought parts") }
+          VStack(alignment: .leading, spacing: 5) {
+            SheetLine(a: "1", b: "Arduino Nano")
+            SheetLine(a: "2", b: "15-pin female header")
+            SheetLine(a: "1", b: "Resistor", c: "220 Ω")
+            SheetLine(a: "1", b: "Resistor", c: "10 kΩ")
+            SheetLine(a: "1", b: "LED 5 mm", c: "red")
+            SheetLine(a: "1", b: "Tactile switch", c: "6 mm")
+            SheetLine(a: "1", b: "Photoresistor", c: "GL5528")
+          }
+          .id("E7")
+        }
+        .frame(width: 200)
+      }
+      Spacer()
+    }
+    .padding(24).frame(width: 860, height: 660).background(.white).border(.separator)
+    Spacer()
+  }
+  .frame(width: 904, height: 682)
+} right: {
+  VBoxLayout(spacing: 10) {
+    Label("Build sheet").bold()
+    HBoxLayout(spacing: 6) { Label("Paper:"); ComboBox(items: ["Letter", "A4"], currentText: "Letter").id("E9"); Callout(9) }
+    Label("1 page")
+    HBoxLayout(spacing: 6) { PushButton("Print at 1:1", default: true).id("E10"); Callout(10); Spacer() }
+    HBoxLayout(spacing: 6) { PushButton("Save as PDF").id("E11"); Callout(11); Spacer() }
+    Spacer()
+  }
+  .padding(6)
+} history: {
+  Step(label: "Netlist"); Step(label: "Breadboard"); Step(label: "Promote"); Step(label: "Auto layout"); Step(label: "J1")
+  RollbackBar()
+}
+} states: {
+  OtherState(when: "One more list on the sheet of a stripboard", width: 330) {
+    HBoxLayout(alignment: .top, spacing: 8) {
+      Callout(5)
+      VStack(alignment: .leading, spacing: 4) { Text("Strip cuts").bold(); Text("c12 · d12 · e12 · f12") }.id("E5")
+      Spacer()
+    }
+  }
+}
--- /dev/null
+++ b/top.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 220 158" width="220" height="158" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="220" height="158" fill="#fff"/><rect x="2" y="2" width="215.6" height="154" fill="#bfe3cb" stroke="#6b7278" stroke-width="1.4" rx="4.62" /><circle cx="12.78" cy="12.78" r="4.928" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="12.78" cy="145.22" r="4.928" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="206.82" cy="12.78" r="4.928" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="206.82" cy="145.22" r="4.928" fill="#fff" stroke="#6b7278" stroke-width="1" /><path d="M56.3 46.7L56.3 20.5L140.6 20.5" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M172.9 20.5L183.7 20.5" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M191.5 20.5L191.5 32.8L206.8 32.8L206.8 125.2" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M134.5 93.6L134.5 69.8L23.6 69.8L23.6 8.8L191.5 8.8L191.5 20.5" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M118.9 46.7L118.9 69.8" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M111 46.7L111 32.8L156 32.8L156 125.2" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M56.3 93.6L56.3 146.8L170.5 146.8L170.5 97.5L179.1 97.5L179.1 85.2" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M194.5 60.5L194.5 72.8L179.1 72.8L179.1 85.2" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M199.1 85.2L206.8 85.2" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M182.2 125.2L206.8 125.2" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M118.9 93.6L118.9 102.4L148 102.4L148 60.5" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M171.5 60.5L179.1 60.5" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><rect x="26.64" y="38.96" width="121.968" height="61.6" fill="none" stroke="#444" stroke-width="1" stroke-dasharray="5 4"/><circle cx="32.8" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="32.8" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="32.8" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="32.8" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="40.6232" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="40.6232" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="40.6232" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="40.6232" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="48.4464" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="48.4464" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="48.4464" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="48.4464" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="56.2696" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="56.2696" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="56.2696" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="56.2696" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="64.0928" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="64.0928" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="64.0928" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="64.0928" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="71.916" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="71.916" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="71.916" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="71.916" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="79.7392" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="79.7392" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="79.7392" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="79.7392" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="87.5624" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="87.5624" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="87.5624" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="87.5624" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="95.3856" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="95.3856" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="95.3856" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="95.3856" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="103.209" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="103.209" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="103.209" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="103.209" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="111.032" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="111.032" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="111.032" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="111.032" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="118.855" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="118.855" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="118.855" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="118.855" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="126.678" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="126.678" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="126.678" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="126.678" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="134.502" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="134.502" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="134.502" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="134.502" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="142.325" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="142.325" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="142.325" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="142.325" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="140.6" cy="20.48" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="140.6" cy="20.48" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="172.94" cy="20.48" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="172.94" cy="20.48" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="183.72" cy="20.48" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="183.72" cy="20.48" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="191.543" cy="20.48" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="191.543" cy="20.48" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="179.1" cy="60.52" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="179.1" cy="60.52" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="194.5" cy="60.52" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="194.5" cy="60.52" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="179.1" cy="85.16" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="179.1" cy="85.16" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="199.12" cy="85.16" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="199.12" cy="85.16" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="156" cy="125.2" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="156" cy="125.2" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="182.18" cy="125.2" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="182.18" cy="125.2" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="147.992" cy="60.52" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="147.992" cy="60.52" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="171.462" cy="60.52" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="171.462" cy="60.52" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><text x="86.7" y="62.06" text-anchor="middle" fill="#222" font-size="7.5" >U1</text><text x="156.616" y="22.328" text-anchor="middle" fill="#222" font-size="7.5" >R1</text><text x="180.64" y="34.34" text-anchor="middle" fill="#222" font-size="7.5" >D1</text><text x="186.8" y="54.36" text-anchor="middle" fill="#222" font-size="7.5" >LDR1</text><text x="189.88" y="81.464" text-anchor="middle" fill="#222" font-size="7.5" >R2</text><text x="164.008" y="139.06" text-anchor="middle" fill="#222" font-size="7.5" >S1</text><path d="M147.992 60.52Q159.69600000000003 42.04 171.4616 60.52" fill="none" stroke="#c62828" stroke-width="1.8" /><text x="175.404" y="49.74" text-anchor="middle" fill="#c62828" font-size="7.5" >J1</text></svg>
\ No newline at end of file
--- /dev/null
+++ b/underside.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 220 158" width="220" height="158" font-family="Helvetica,Arial,sans-serif" font-size="12"><rect width="220" height="158" fill="#fff"/><rect x="2" y="2" width="215.6" height="154" fill="#bfe3cb" stroke="#6b7278" stroke-width="1.4" rx="4.62" /><circle cx="206.82" cy="12.78" r="4.928" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="206.82" cy="145.22" r="4.928" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="12.78" cy="12.78" r="4.928" fill="#fff" stroke="#6b7278" stroke-width="1" /><circle cx="12.78" cy="145.22" r="4.928" fill="#fff" stroke="#6b7278" stroke-width="1" /><path d="M163.3 46.7L163.3 20.5L79 20.5" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M46.7 20.5L35.9 20.5" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M28.1 20.5L28.1 32.8L12.8 32.8L12.8 125.2" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M85.1 93.6L85.1 69.8L196 69.8L196 8.8L28.1 8.8L28.1 20.5" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M100.7 46.7L100.7 69.8" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M108.6 46.7L108.6 32.8L63.6 32.8L63.6 125.2" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M163.3 93.6L163.3 146.8L49.1 146.8L49.1 97.5L40.5 97.5L40.5 85.2" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M25.1 60.5L25.1 72.8L40.5 72.8L40.5 85.2" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M20.5 85.2L12.8 85.2" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M37.4 125.2L12.8 125.2" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M100.7 93.6L100.7 102.4L71.6 102.4L71.6 60.5" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><path d="M48.1 60.5L40.5 60.5" fill="none" stroke="#c4782f" stroke-width="2.8" stroke-linejoin="round" stroke-linecap="round" /><rect x="70.992" y="38.96" width="121.968" height="61.6" fill="none" stroke="#444" stroke-width="1" stroke-dasharray="5 4"/><circle cx="186.8" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="186.8" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="186.8" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="186.8" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="178.977" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="178.977" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="178.977" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="178.977" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="171.154" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="171.154" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="171.154" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="171.154" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="163.33" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="163.33" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="163.33" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="163.33" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="155.507" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="155.507" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="155.507" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="155.507" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="147.684" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="147.684" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="147.684" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="147.684" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="139.861" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="139.861" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="139.861" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="139.861" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="132.038" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="132.038" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="132.038" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="132.038" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="124.214" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="124.214" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="124.214" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="124.214" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="116.391" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="116.391" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="116.391" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="116.391" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="108.568" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="108.568" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="108.568" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="108.568" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="100.745" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="100.745" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="100.745" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="100.745" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="92.9216" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="92.9216" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="92.9216" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="92.9216" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="85.0984" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="85.0984" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="85.0984" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="85.0984" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="77.2752" cy="46.66" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="77.2752" cy="46.66" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="77.2752" cy="93.5992" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="77.2752" cy="93.5992" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="79" cy="20.48" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="79" cy="20.48" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="46.66" cy="20.48" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="46.66" cy="20.48" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="35.88" cy="20.48" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="35.88" cy="20.48" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="28.0568" cy="20.48" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="28.0568" cy="20.48" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="40.5" cy="60.52" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="40.5" cy="60.52" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="25.1" cy="60.52" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="25.1" cy="60.52" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="40.5" cy="85.16" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="40.5" cy="85.16" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="20.48" cy="85.16" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="20.48" cy="85.16" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="63.6" cy="125.2" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="63.6" cy="125.2" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="37.42" cy="125.2" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="37.42" cy="125.2" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="71.608" cy="60.52" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="71.608" cy="60.52" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><circle cx="48.1384" cy="60.52" r="3.234" fill="#d9924a" stroke="#6b4a20" stroke-width="0.8" /><circle cx="48.1384" cy="60.52" r="1.386" fill="#fff" stroke="none" stroke-width="0" /><text x="132.9" y="62.06" text-anchor="middle" fill="#222" font-size="7.5" >U1</text><text x="62.984" y="22.328" text-anchor="middle" fill="#222" font-size="7.5" >R1</text><text x="38.96" y="34.34" text-anchor="middle" fill="#222" font-size="7.5" >D1</text><text x="32.8" y="54.36" text-anchor="middle" fill="#222" font-size="7.5" >LDR1</text><text x="29.72" y="81.464" text-anchor="middle" fill="#222" font-size="7.5" >R2</text><text x="55.592" y="139.06" text-anchor="middle" fill="#222" font-size="7.5" >S1</text><path d="M71.608 60.52Q59.90399999999999 42.04 48.13839999999999 60.52" fill="none" stroke="#c62828" stroke-width="1.8" stroke-dasharray="3 2"/><text x="44.196" y="49.74" text-anchor="middle" fill="#c62828" font-size="7.5" >J1</text></svg>
\ No newline at end of file
```

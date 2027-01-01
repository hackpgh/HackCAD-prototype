---
id: DLG-CAM-07.CR-2
target: DLG-CAM-07
kind: revision
version: pending
date: 2026-12-31
issue: "#100"
summary: What HackCAD does not read in the files of a board is named or refused, and what the member has to check before and after the cut is said (#100)
pins: [definition@0.12.4]
from: b6ddfa594b38
to: ee0b4439c937
---

## Clauses

@ E5 insert after E4
+ Picture | files | One side of the copper as lines, with the outline and the holes, and below it "Top copper, seen from above" or "Bottom copper, seen from above through the board"; the bottom as soon as one is chosen, because that is the side that can be the wrong way round
@ E6 insert after E5
+ Dust | fixed text | "Milling circuit board makes fine glass dust: use dust extraction and a fitting dust mask, and do not blow or sweep it off."

## Files

```diff
--- /dev/null
+++ b/copper.svg
@@ -0,0 +1 @@
+<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 300 201" width="300" height="201"><rect width="300" height="201" fill="#fff"/><g fill="none" stroke="#333" stroke-width="1.5"><rect x="6" y="6" width="288" height="189" rx="10"/><circle cx="50" cy="50" r="12"/><circle cx="50" cy="50" r="5"/><circle cx="50" cy="150" r="12"/><circle cx="50" cy="150" r="5"/><circle cx="240" cy="60" r="12"/><circle cx="240" cy="60" r="5"/><circle cx="240" cy="110" r="12"/><circle cx="240" cy="110" r="5"/><path d="M62 46H228M62 54H228M62 146H150L232 101M62 154H153L238 122"/><circle cx="270" cy="170" r="9"/></g></svg>
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -37,2 +37,14 @@
     }
+    HStack(alignment: .top, spacing: 6) {
+      VStack(alignment: .leading, spacing: 4) {
+        Image("DLG-CAM-07/copper.svg").resizable().frame(width: 200, height: 134)
+        Text("Top copper, seen from above").font(.caption).foregroundStyle(.secondary)
+      }
+      .frame(maxWidth: .infinity, alignment: .leading).id("E5")
+      Callout(5)
+    }
+    HStack(alignment: .top, spacing: 6) {
+      Text("Milling circuit board makes fine glass dust: use dust extraction and a fitting dust mask, and do not blow or sweep it off.").font(.caption).foregroundStyle(.secondary).frame(maxWidth: .infinity, alignment: .leading).id("E6")
+      Callout(6)
+    }
     Spacer()
--- a/prose.md
+++ b/prose.md
@@ -2,2 +2,4 @@
 
+**What cannot be read is said.** Copper that HackCAD does not read would be cut away. So E3 names what a file has beyond filled shapes and lines, and stops the job when that may be copper, such as a hatch or a clip path. It also names every hole without copper, and says when a bottom fits the holes both ways. Then only the member can compare E5 with the drawing.
+
 The files stay as they are: the project keeps what was read. A changed file is imported again as a new board.
```

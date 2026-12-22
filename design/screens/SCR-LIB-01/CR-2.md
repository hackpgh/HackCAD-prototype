---
id: SCR-LIB-01.CR-2
target: SCR-LIB-01
kind: correction
version: 0.16.8
date: 2026-12-21
issue: "#55"
summary: "as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template)"
pins: [definition@0.11.1]
from: dcb991b79cab
to: 075373d0a0ec
---

## Clauses

@ E2 edit
~ Shelves | [-from-]{+a tree: with a tool set chosen in the switcher, its shelves; in Model, those of+} the project type and [-the-]{+of each+} tool [-sets-]{+set+} that [-are-]{+is+} on | for 3D print: Hardware, Printer parts, Storage; Motion and Electronics with their tool sets; "All shelves" at the end.
@ E3 edit
~ Part card | picture, [-name,-]{+name+} [-most-]{+and+} [-used-]{+the+} [-size-]{+middle one of its sizes; in search results also its shelf+} | [-drag-]{+click+} [-it into the viewport,-]{+it,+} or [-click-]{+Enter+} [-it-]{+on it,+} to open its details.
@ E4 replace
- Details | size list, settings, "Dimensions from …" with a link, and the insert choice | —
+ Details | a page of the rail in place of the cards: name, picture, size list, the settings of the chosen size, the insert choice, "Dimensions from …" naming the source as plain text, and "Back to the parts" | —
@ I1 edit
~ entry:[- I, or-] a click on the rail; below 1440 px window width the rail is an icon strip that opens over the viewport.

## Files

```diff
--- a/mockup.mockitdown
+++ b/mockup.mockitdown
@@ -45,3 +45,3 @@
         HStack(spacing: 8) { Label("Insert as:").frame(width: 70); SegmentedControl(items: ["Reference", "Part", "Footprint"], selection: "Footprint").frame(width: 220) }
-        HStack(spacing: 4) { Text("Dimensions from"); Link("maker's datasheet", destination: "#") }
+        Text("Dimensions from the maker's datasheet")
         HStack(spacing: 6) { Text("Check against the maker's datasheet before you cut.").font(.caption).foregroundStyle(.secondary).id("E5"); Callout(5) }
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 The rail on the left holds every ready-made part. What is shown first depends on the project type, and nothing is out of reach: the search always covers all shelves.
+
+The details of a part open inside the rail, in place of the cards, so the viewport stays clear; "Back to the parts" returns to the same list. The source of the dimensions is plain text, never a link: a library file that holds a link is not read at all.
```

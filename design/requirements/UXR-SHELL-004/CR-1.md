---
id: UXR-SHELL-004.CR-1
target: UXR-SHELL-004
kind: revision
version: 0.5.0
date: 2026-12-14
summary: "SRC-34 (developer prompt 2026-12-14): text sizes in points relative to the system fonts, never below them (C1); unusable tools keep 4.5:1 contrast (C7)"
pins: [definition@0.4.0]
from: 94f73e1f140f
to: d83b05a0981d
---

## Clauses

@ meta.satisfies
- [F-APP-5.AC5]
+ [F-APP-5.AC5, F-APP-5.AC7]
@ meta.source
- [SRC-16#p10, SRC-16#p35]
+ [SRC-16#p10, SRC-16#p35, SRC-34]
@ C1 replace
- The app MUST use the system font at 13 px for body text, 11.5 px for secondary text and 15 px for panel titles, with tabular figures for numbers, at 100 % scale.
+ The app MUST use the system font, with tabular figures for numbers, at these sizes at 100 % scale, given in points and never in device pixels so that they hold at any display density: body text and the names on buttons and tools at the system's standard control size (13 pt on macOS, the desktop's default on Windows and Linux) and never smaller; secondary text, such as a tool's description, 1.5 pt smaller than body text and never smaller than 11 pt on macOS or 8 pt on Windows and Linux; panel titles 2 pt larger than body text.
@ C7 insert after C6
+ The name of a tool or control that cannot be used at the moment MUST keep a text contrast of at least 4.5:1, the secondary grey of the theme, and MUST be told apart by more than its colour: it has no hover highlight and pausing on it gives the reason.
@ V1 edit
~ Layout tests at 1280 × 800, at 100 % and 200 %, in each theme, find nothing cut off or [-overlapping.-]{+overlapping, and font checks at device pixel ratio 1 and 2 find the same point sizes.+}

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -1 +1,3 @@
 These sizes apply to every screen in every area.
+
+Sizes are in points, relative to the system's own fonts, so that 13 pt on a Retina laptop is the same physical size as every other Mac app's buttons; device pixels would make the text shrink on dense screens. The interface scale (DLG-SHELL-03.E1) only ever enlarges from here. A tool that cannot be used yet is not faded to a pale grey that is hard to read (SRC-34): it uses the theme's secondary grey, has no hover, and says why on a pause.
```

---
id: F-APP-5.CR-1
target: F-APP-5
kind: revision
version: 0.4.0
date: 2026-12-14
summary: "SRC-34 (developer prompt 2026-12-14): text readable on high-density screens at 100 %, never below the system's standard sizes, unusable tools still legible (C8, AC7)"
from: 6e2b57eb93c0
to: aa3763fd2047
---

## Clauses

@ meta.source
- [SRC-15#p57, SRC-15#p58, SRC-17#p10, SRC-16#p8, SRC-16#p10, SRC-16#p34, SRC-16#p35]
+ [SRC-15#p57, SRC-15#p58, SRC-17#p10, SRC-16#p8, SRC-16#p10, SRC-16#p34, SRC-16#p35, SRC-34]
@ C8 insert after C7
+ Text is readable on any display, including high-density laptop screens, without changing the scale: never smaller than the system's own standard sizes, and clear even on tools that cannot be used at the moment. Must.
@ AC7 insert after AC6
+ On a high-density laptop screen at 100 % scale, the tool names above the viewport are at least the size of the system's standard control text, and the names of tools that cannot be used yet keep a contrast of at least 4.5:1 (SRC-34) (UC-2).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7 +7,3 @@
 **Done when.** Each installer runs on a clean computer without a warning; the tutorials work offline; the app starts in under 3 seconds and turns a 500,000-triangle model at 60 frames per second on the hardware floor; a part can be made with the keyboard alone; nothing is cut off at 200 %; and a tampered package is refused.
+
+**Readable text (SRC-34).** Text sizes follow the system's own fonts, measured in points, so they hold on a high-density laptop screen as on a desktop monitor, and the interface scale only ever makes them larger. A tool that cannot be used yet still has a readable name; it is told apart by more than faint grey.
```

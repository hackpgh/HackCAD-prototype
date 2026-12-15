---
id: F-APP-5.CR-2
target: F-APP-5
kind: clarification
version: 0.4.1
date: 2026-12-15
issue: "#168"
summary: "audit (#168): F-VIEW-1 cites SRC-35 and SRC-36, gains the icon row (C8, AC9-AC12) as built; smoothness and typical part replaced by 60 fps at 500,000 triangles; F-APP-5 AC5 gets the 1280 x 800 window; F-HIST-5 C2 and C4 get 150 ms and 1 second"
from: aa3763fd2047
to: ac95d49dc47b
---

## Clauses

@ AC5 edit
~ At 200 % scale{+ in a 1280 × 800 window+} no control is cut off or [-unreachable-]{+unreachable, by scrolling or collapsing where needed+} (UC-2).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -6,3 +6,3 @@
 
-**Done when.** Each installer runs on a clean computer without a warning; the tutorials work offline; the app starts in under 3 seconds and turns a 500,000-triangle model at 60 frames per second on the hardware floor; a part can be made with the keyboard alone; nothing is cut off at 200 %; and a tampered package is refused.
+**Done when.** Each installer runs on a clean computer without a warning; the tutorials work offline; the app starts in under 3 seconds and turns a 500,000-triangle model at 60 frames per second on the hardware floor; a part can be made with the keyboard alone; nothing is cut off at 200 % in a 1280 × 800 window; and a tampered package is refused.
 
```

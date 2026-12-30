---
id: F-ASM-2.CR-1
target: F-ASM-2
kind: correction
version: 0.12.4
date: 2026-12-30
issue: "#402"
summary: "#402 audit: a suggested joint is always a fixed joint; other types are chosen with the Joint tool"
from: b833cff58ef0
to: 2ea666c97c2c
---

## Clauses

@ C2 edit
~ Dropping a library part near matching holes, shafts or faces proposes [-the-]{+how to seat it,+} most likely [-joint,-]{+first,+} [-and-]{+always as a fixed joint;+} the member accepts or [-cycles-]{+cycles, and makes a moving joint with the Joint tool+} (SRC-15#p10, SRC-16#p15, Must).

## Files

```diff
--- a/prose.md
+++ b/prose.md
@@ -7,3 +7,3 @@
 - Joints are fixed (also called fastened), slider, revolute, cylindrical, planar and ball (AS-2, Must).
-- Dropping a library part near matching holes, shafts or faces proposes the most likely joint, and the member accepts or cycles (SRC-15#p10, SRC-16#p15, Must).
+- Dropping a library part near matching holes, shafts or faces proposes how to seat it, most likely first, always as a fixed joint; the member accepts or cycles, and makes a moving joint with the Joint tool (SRC-15#p10, SRC-16#p15, Must).
 - Joints have limits that accept parameters and the part's own values (SRC-27#p12, step 11, Must).
@@ -16,3 +16,3 @@
 - The carriage slides along the rail, stops at 0 and at 500 mm with travel = 500, and stops at 700 mm after travel is changed to 700 (SRC-27#p12, step 11) (UC-1).
-- A NEMA 17 dropped on a bracket is proposed with its shaft on the hole axis and its flange on the face; accepting it joins the motor, and the next suggestion turns it by 90° (SRC-16#p15) (UC-2).
+- A NEMA 17 dropped on a bracket is proposed with its shaft on the hole axis and its flange on the face; accepting it joins the motor with a fixed joint, and the next suggestion turns it by 90° (SRC-16#p15) (UC-2).
 - Each drawer slides from 0 to its slide's travel of 22 in, and the second and third drawers copy the first one's joint (SRC-23#p15, step 14) (UC-1).
```

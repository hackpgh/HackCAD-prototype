---
id: F-ASM-1.CR-1
target: F-ASM-1
kind: clarification
version: 0.12.1
date: 2026-12-25
issue: "#354"
summary: "AC3 measurable: frame rate and drag response of a 500-part assembly (#354)"
from: f485efa6858e
to: 3507b0702d39
---

## Clauses

@ AC3 replace
- An assembly of 500 parts can be turned, selected and dragged without noticeable delay (UC-2).
+ While an assembly of 500 parts with 2 million triangles is turned, it keeps at least 30 frames per second on the minimum hardware, and dragging one jointed part in it answers within 33 ms a step (UC-2).

## Files

(none)

---
id: UXR-SHELL-004.CR-2
target: UXR-SHELL-004
kind: correction
version: 0.6.4
date: 2026-12-15
issue: "#157"
summary: "as built (#157): the width below which the side panels become rails grows with the interface scale"
pins: [definition@0.4.0]
from: d83b05a0981d
to: f6802d289fb9
---

## Clauses

@ C3 edit
~ The smallest supported window MUST be 1280 × 800, and side panels MUST collapse to icon rails below 1440 [-px.-]{+px at 100 % scale, and at a larger scale below as many times that width.+}

## Files

(none)

---
id: UXR-SHELL-005
title: Units and values in fields
status: active
version: 0.1.0
rev: 0
maturity: draft
area: SHELL
serves: [F-APP-1]
satisfies: [F-APP-1.AC2]
source: [SRC-16#p10, SRC-15#p5]
hash: 1c62843aadca
pins: [definition@0.12.1, design@0.17.1]
---

C1: Values MUST show in the project's units: fractional inches to 1/32 (woodworking), millimetres (3D print, electronics), three decimals (machining).
C2: Any unit typed MUST be accepted and converted, such as 25mm, 1-3/8, 1 3/8in and 0.75".
C3: Hovering a value MUST show it in the other unit system.
C4: Rounding for display MUST NOT change the stored value.
V1: A 25 mm value in an inch project shows as 31/32, hovers as 25 mm, and is still 25 mm after a switch of units.

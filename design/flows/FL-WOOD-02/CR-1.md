---
id: FL-WOOD-02.CR-1
target: FL-WOOD-02
kind: correction
version: 0.17.3
date: 2026-12-27
issue: "#371"
summary: "design audit (#371): woodworking screens, use cases and flow as built, the new criteria for measured sizes and refused cabinet sizes, the link of a printer value, decimals where a length is no whole 1/32 in, Space in Test fit"
pins: [definition@0.12.3]
from: 96a3b15938b4
to: da57632c6895
---

## Clauses

@ N2 edit
~ action "In DLG-WOOD-01 the member types width, depth and height, and clicks OK" [DLG-WOOD-01] → [-N3-]{+N11+}
@ N5 edit
~ action [-"The-]{+"With the cabinet selected the+} member clicks [-the-]{+Add+} [-front opening, then Drawers;-]{+drawers;+} sets 3, Graduated and [-the…"-]{+the slides" [DLG-WOOD-01]+} → N6
@ N11 insert after N10
+ decision "no room inside?" → N12 "yes" | N3 "no"
@ N12 insert after N11
+ action "It is refused with the smallest size that works; the member types another" [DLG-WOOD-01] → N2

## Files

(none)

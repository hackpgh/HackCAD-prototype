---
id: F-CAM-2
title: 2.5D operations
status: active
version: 0.2.0
rev: 0
page: FEAT.CAM
slot: features
order: 2
source: [SRC-15#p20, SRC-15#p27, SRC-15#p34, SRC-15#p46, SRC-15#p54, SRC-15#p56, SRC-20#p19, SRC-22#p15]
requires: [F-CAM-1, F-CAM-3, F-MACH-3]
hash: 079863e6a457
pins: [definition@0.12.4]
---

G1: The pockets, holes and text already on the model turn into toolpaths, so a member does not describe the same shape twice.
C1: Machining intent on a feature records the operation, the tool, the depth and the side, and is evaluated like any other feature (MX-2, Must).
C2: The operations are facing, pocket, contour with holding tabs, drill, bore, tap, countersink, engrave and V-carve (CM-2, Must).
C3: A hole's type chooses its operations, such as spot, drill and tap for a tapped hole (UF-45, Could).
C4: Every operation name carries a one-line explanation (UF-45, Could).
C5: Toolpaths follow the model: an edit regenerates them in under 2 s for 2.5D work (SRC-15#p56, Must).
AC1: The router table top's job opens with five operations made from the model, with no operation entered by hand (SRC-20#p19, step 17) (UC-1).
AC2: The outline is cut last and leaves tabs that hold the part in the blank (SRC-20#p22, step 20) (UC-1).
AC3: Picking the side plate's tapped-hole group creates spot, drill and Tap M5 operations (SRC-22#p15, step 13) (UC-2).
AC4: The bearing bore is cut to the model's Ø22 H7 limits, 22.000 to 22.021 mm, with a 0.1 mm spring pass (SRC-22#p15, step 13) (UC-2).
AC5: Changing a pocket's size or depth updates its toolpath in under 2 s, and the job shows that it must be simulated again (UC-3).
AC6: A pocket with a corner or slot too narrow for the chosen bit says so and names the narrowest place, and never cuts outside the pocket (UC-1).

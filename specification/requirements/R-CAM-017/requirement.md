---
id: R-CAM-017
title: Flipped setup on registration pins
status: active
version: pending
rev: 1
page: REQ.CAM
slot: reqs
order: 17
source: [F-CAM-1.AC4, F-CAM-1.AC5, F-CAM-1.C4]
constrained_by: [A-CAM-1]
design: [DLG-CAM-02.E1, DLG-CAM-02.E3, DLG-CAM-02.E4, DLG-CAM-02.E6, DLG-CAM-02.S1, DLG-CAM-02.S2]
requires: [R-CAM-009, R-CAM-003]
hash: cc47dfdcc473
pins: [specification@0.21.4]
refs: [A-CAM-1]
---

C1: A-CAM-1 MUST turn the blank by 180 degrees about the stock's centre line parallel to X or to Y, so that a flip on X takes (x, y, z) to (x, -y, -z) measured from the stock's centre.
C2: A-CAM-1 MUST place two pins on the flip axis, one in each margin, with a default diameter of 6.35 mm, and with at least 3 mm of material between a hole and both the stock's edge and the part.
C3: A-CAM-1 MUST refuse to place pins when the margin is narrower than the pin's diameter plus 6 mm, giving the margin that is needed.
C4: A-CAM-1 MUST make drilling the pin holes the first operation of the first setup, through the stock and 6 mm into the spoilboard.
C5: A-CAM-1 MUST work out where each pin hole lies after the flip and report an error naming the pin and the distance when it misses its hole by more than 0.05 mm.
C6: A-CAM-1 MUST treat a failed pin check as a reason that blocks posting; a turned setup after the first that has no two pins MUST count as failed.
C7: A-CAM-1 MUST move the outline cut to the last setup and cut it last there when it places pins.
C8: A-CAM-1 MUST NOT give a path to a cut that comes closer than 1 mm to a pin, MUST name the pin, and for an outline MUST name the margin that the bit needs.
C9: A-CAM-1 MUST refuse a typed pin hole that leaves less than 3 mm to the edge of the blank or to the side of the part; it MUST take a pin that stands in the part and say that its hole stays there.
C10: A-CAM-1 MUST give all pins of a job one diameter, and MUST say how long a pin may be: 6 mm in the spoilboard and half the thickness of the blank.
V1: The router table's pins are at (0.25, 7.5) and (20.75, 7.5) in, and land on themselves after the flip.

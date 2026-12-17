---
id: R-ELEC-010
title: Hand-drawn traces and the board design check
status: active
version: 0.2.0
rev: 0
page: REQ.ELEC
slot: reqs
order: 10
source: [F-ELEC-2.C2, F-ELEC-2.AC5, SRC-19#p10, SRC-28#p14]
requires: [R-ELEC-009]
constrained_by: [A-ELEC-1, A-UI-1]
design: [SCR-ELEC-02.E7, SCR-ELEC-02.E8, SCR-ELEC-02.E9, SCR-ELEC-02.S3, SCR-ELEC-02.I4, SCR-ELEC-02.I6, SCR-ELEC-02.A2, UXR-ELEC-003]
hash: e54efc28cc53
pins: [specification@0.10.15]
---

C1: A-ELEC-1 MUST store a trace as a chain of straight segments on one copper layer with a width and a net, starting and ending on a pad, a via or another trace of the same net.
C2: A-ELEC-1 MUST mark a trace drawn by hand as locked, and let the member lock and unlock any trace.
C3: A-ELEC-1 MUST report the pins joined by copper, vias and jumpers as connected, and show an airwire for each connection of the netlist that they do not make.
C4: A-ELEC-1 MUST list as design errors: copper of different nets closer than the clearance, a trace under the smallest width, a drill hole closer than 1 mm to the outline or 0.5 mm to another hole, a part or pad beyond the outline, parts whose outlines overlap on the same side, and copper in a keep-out area.
C5: A-ELEC-1 MUST give with each design error its kind, position, the items involved, and the measured and required values.
C6: A-ELEC-1 MUST count open connections apart from errors.
C7: A-UI-1 MUST run the check when Design check is clicked and show "<e> errors · <u> unrouted", with a row per finding that zooms to its place.
C8: A-UI-1 MUST let the member drag a segment, add a bend, delete a trace, and delete and re-route a net, each as one undo step.
V1: Two 0.6 mm traces whose centres are 0.9 mm apart give one clearance error with 0.30 measured and 0.40 required.

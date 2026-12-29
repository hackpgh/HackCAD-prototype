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
pins: [specification@0.21.3]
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
<!-- file: TC-1.md -->
---
id: TC-1
title: Traces and connections
verifies: [C1, C2, C3]
---

GoogleTest.
Given two pads of net D9, when a trace with one bend is drawn between them, then D9 has no airwire and the trace is locked.
When the trace ends in free space or on a pad of net A0, then it is refused.
When the trace is deleted, then one airwire for D9 is back.
<!-- file: TC-2.md -->
---
id: TC-2
title: One fault each
verifies: [C4, C5, C6]
---

GoogleTest.
Given rules 0.6 / 0.4 mm, when two parallel 0.6 mm traces of nets A0 and D2 have centres 0.9 mm apart, then there is one clearance error with nets A0 and D2, measured 0.30 and required 0.40.
And each of these gives exactly one error of its kind: a 0.3 mm trace, a 1 mm hole whose edge is 0.8 mm from the outline, two holes 0.4 mm apart, a pad beyond the outline, two overlapping parts on the top, a trace in a keep-out area.
And two overlapping parts on opposite sides give none.
And a board without faults but with one airwire reports 0 errors and 1 unrouted.
<!-- file: TC-3.md -->
---
id: TC-3
title: Check and edit on screen
verifies: [C7, C8]
---

Qt Test.
Given a board with one clearance error and two airwires, when Design check is clicked, then the line reads "1 error · 2 unrouted" and clicking the row centres the view on the error.
When the trace segment is dragged 1 mm away and the check is run again, then it reads "0 errors · 2 unrouted"; one undo brings the error back.
<!-- file: prose.md -->
**Requirement.** A member draws a trace from pad to pad with bends between. A trace belongs to one net and one copper side, and keeps the width of the rules. Hand-drawn traces are locked, which means that automatic tools never move them; any trace can be locked or unlocked. Segments can be dragged, bends added, and a net deleted or re-routed. Each of these is one undo step.

A connection counts as made when copper, vias or jumpers join its pins. The rest are drawn as dashed blue airwires.

Design check lists errors with their place and values:

- copper of different nets closer than the clearance;
- a trace narrower than the bit allows;
- a drill hole closer than 1 mm to the edge or 0.5 mm to another hole;
- a part or pad beyond the outline, or two parts overlapping on one side;
- copper in a keep-out area.

Open connections are counted separately. A finished board reads "0 errors · 0 unrouted".

**Rationale.** Manual editing stays first class: it is the fallback whenever automatic layout disappoints (SRC-28#p14, SRC-15#p62). The hole distances are assumed values for 1.6 mm copper-clad board.

**Verification.** Core tests build small boards with one fault each. A shell test routes a net by hand and reads the result line.

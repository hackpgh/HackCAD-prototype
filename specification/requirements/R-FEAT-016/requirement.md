---
id: R-FEAT-016
title: Make holes by screw or insert
status: active
version: pending
rev: 2
page: REQ.FEAT
slot: reqs
order: 16
requires: [R-HIST-005, R-FEAT-009]
source: [F-FEAT-5.AC1, F-FEAT-5.AC2, F-FEAT-5.AC3, F-FEAT-5.AC4, F-FEAT-5.AC5, F-FEAT-5.AC6]
constrained_by: [A-EVAL-1, A-KERN-1, A-LIB-1, A-UI-1, M-FEAT-1, M-LIB-1]
design: [SCR-MODEL-08.E1, SCR-MODEL-08.E2, SCR-MODEL-08.E3, SCR-MODEL-08.E4, SCR-MODEL-08.E5, SCR-MODEL-08.E7, SCR-MODEL-08.S1, SCR-MODEL-08.S2, SCR-MODEL-08.S3, SCR-MODEL-08.I1, SCR-MODEL-08.I2, SCR-MODEL-08.A1]
hash: 3288339f64b3
pins: [specification@0.21.3]
refs: [A-EVAL-1, A-LIB-1, A-UI-1]
---

C1: A-EVAL-1 MUST make Simple, Counterbore, Countersink, Tapped, Heat-set insert and Slot holes, at one or more positions in one step.
C2: A-LIB-1 MUST supply, for each screw and insert size, the clearance, head, tap-drill and insert dimensions with their source; the step MUST store the size's ID, and of the numbers only those that the member typed over.
C3: A-EVAL-1 MUST go Through until it leaves the last material in its path, or to a depth measured to the full diameter (for a tapped hole the depth of the thread, with the drill three pitches deeper), with a 118° drill point below it for drilled holes: all types but Heat-set insert and Slot, which end flat.
C4: A-EVAL-1 MUST sink a countersunk hole so deep that the top of the screw's head is level with the surface.
C5: A-EVAL-1 MUST place holes on a flat face by X and Y in the face's plane, measured from the project's origin as seen on the face with X level, on sketch points, or centred on a round edge, and follow when these move.
C6: A-EVAL-1 MUST make a slot of the hole's width whose centres are the given length apart, along a line, an edge or an angle; "±" MUST mean half that length to each side.
C7: A-UI-1 MUST fill in the sizes from the chosen screw or insert, mark a screw's size that the member typed over as their own, with a way back to the standard size, and keep an insert's sizes locked.
C8: A-UI-1 MUST warn in amber when a blind hole breaks through the other side, for a tapped hole also when its drill leaves less than 1 mm, and show the hole in red when it misses the part.
C9: A-EVAL-1 MUST refuse a size the library does not have, a Custom size without a diameter, a hole that neither goes Through nor has a depth, and a Modelled thread on anything but a Tapped hole of a library screw.
V1: Each type is made once in a block and compared with the table values.

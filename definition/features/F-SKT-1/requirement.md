---
id: F-SKT-1
title: Sketch on any face or plane
status: active
version: pending
rev: 7
page: FEAT.SKT
slot: features
order: 1
source: [SRC-44, SRC-43, SRC-40, SRC-38, SRC-15#p10, SRC-15#p14, SRC-15#p23, SRC-15#p45, SRC-16#p12, SRC-18#p19, SRC-20#p6, SRC-23#p8, SRC-27#p6, SRC-27#p8, SRC-37]
requires: [F-APP-1, F-VIEW-1]
hash: 1c4ffa320851
pins: [definition@0.11.2]
refs: [UC-1, UC-2]
---

G1: A member can start drawing on any flat part of the model without building a plane first, and the drawing stays with that face when the model changes.
C1: Must: start a sketch on any planar face, datum plane or origin plane (SK-1).
C2: Must: accept a face of any body, including a library part and a body other than the active part.
C3: Must: keep the sketch attached to its face, so the sketch follows when the face moves or changes size (SK-1).
C4: Must: keep a sketch whose face has disappeared, flagged, so that it can be attached again.
C5: Should: offer a sketch on a plane through the face when the face is too small or faces the wrong way to sketch on (UF-05).
C6: Must: offer a tangent plane at the picked point, or a projected sketch, when the picked face is curved.
C7: Must: show where a sketch lies in the model, its plane, extent and orientation, when the member selects it outside the sketch (SRC-37).
C8: Must: let the member hide and show the solid model while drawing a sketch, without stopping the model from following the sketch (SRC-37).
C9: Must: keep the axes of the origin, and the sketch's own two axes, visible while a sketch is open, leaving out only the grey reference planes (SRC-43).
C10: Must: let nothing but the sketch be picked while a sketch is open, except where a tool asks for an edge or a face of the model to refer to (SRC-44).
C11: Must: show which face the open sketch lies on, in a way that cannot be taken for a part of the sketch (SRC-44).
AC1: A sketch started on a planar face has its origin at the face's centroid, and the view turns to look straight at the face (UC-1). (SRC-20#p6, step 4)
AC2: A sketch on the top face of a 20 in board that is then made longer moves with the face, and its shapes keep their distances to the sketch origin (UC-1). (SRC-20#p6, step 4)
AC3: A sketch starts on the end face of a rail and on the top face of a motor, neither of which belongs to the part being designed (UC-1). (SRC-27#p6, step 5; SRC-27#p8, step 7)
AC4: When the face a sketch sits on no longer exists, the sketch and all its geometry are still in the project, marked as needing a new face (UC-1).
AC5: Picking the narrow front strip of a cabinet top offers a sketch on a plane through it, and choosing the Right plane starts the sketch there (UC-2). (SRC-23#p8, step 7)
AC6: Picking a curved face offers a tangent plane at the picked point instead of refusing (UC-2).
AC7: Selecting a finished sketch drawn on the side face of a box shows, without moving the view, that sketch's shapes on that side face, the extent of its plane, and the side an extrude would go to (UC-1). (SRC-37)
AC8: While a sketch is open, one action hides every body of the model and the next shows them again; a size changed while they are hidden is already in the bodies when they come back, and the choice holds for the member's next sketch (UC-1). (SRC-37)
AC9: With nothing selected, or with a body selected, in a project whose boards hide the origin planes, starting a sketch offers the Top, Front and Right planes by name, and choosing Front starts the sketch on the Front plane (UC-1). (SRC-38)
AC10: Clicking a finished sketch where the 3D view shows it keeps it selected and shown in place, and so does clicking, or drawing a selection box (Shift + drag) beside it, on anything that is not a part; it ends only when something else is picked, it is Shift+clicked, Esc is pressed, or the sketch lists choose otherwise (UC-1). (SRC-38, SRC-40)
AC11: With a sketch open on the Top, Front or Right plane, the X, Y and Z lines of the origin that lie in the plane and the sketch's own x and y stay drawn in their axis colours across the whole view, and no grey origin plane is drawn, whether the bodies are shown or hidden (UC-1). (SRC-43)
AC12: With a sketch open on a face of a part and no tool on, clicking that face, another face, an edge or another part selects nothing on the model and changes nothing; while the tool that copies model edges is on, the same edges and faces can be picked, and after it ends they cannot (UC-1). (SRC-44)
AC13: With a sketch open on a face, that face is tinted as a whole and the rest of the part is not; the sketch's shapes, its shaded regions and its references look the same as on an origin plane (UC-1). (SRC-44)
N1: The origin planes and datum planes are part of every part; sketching needs no set-up step.

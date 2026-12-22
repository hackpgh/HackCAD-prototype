---
id: F-APP-4
title: Hints, error coach and built-in tutorial
status: active
version: 0.11.2
rev: 1
page: FEAT.APP
slot: features
order: 4
source: [SRC-15#p2, SRC-15#p18, SRC-15#p24, SRC-15#p25, SRC-16#p5, SRC-16#p10, SRC-16#p11, SRC-16#p14]
requires: [F-TYPE-3, F-HIST-1]
hash: d05bf1824e9b
pins: [definition@0.4.0]
refs: [UC-1, UC-2, UC-3]
---

G1: A first-time member finishes a simple part for their craft within 15 minutes of a 10-minute tutorial, and is never left stuck.
C1: At every moment the app says the next step in one sentence, with its shortcut (AP-2). Must.
C2: When something fails, the app names what failed, says why in plain words with the measured cause, and offers two fixes that can be applied at once (AP-2). Must.
C3: Every recommended value carries a one-line reason. Should.
C4: Each empty part of the app explains itself and offers the first action. Should.
C5: A 10-minute interactive tutorial ships for each project type: phone stand (3D print), shelf (woodworking), ESP32 case (electronics), drilled bracket (machining) (AP-2). Must.
C6: An animation shows how turning an eccentric spacer closes the gap on a V-wheel (UF-21). Could.
C7: An idler slot carries a note on belt tension with a link to the twang test (UF-22). Could.
AC1: With any tool active, the hint bar names the next action in one sentence followed by the tool's key, and it changes on the next screen update after that action is done (UC-1).
AC2: A fillet, chamfer or shell too large for its edge gives a message with what failed, why, how many later steps wait and the largest size that builds, found within 1 second, and applying that fix repairs the model (UC-2).
AC3: A failure never opens a dialog with no way forward; the model stays usable (UC-2).
AC4: Each tutorial can be completed from start to finish by following its steps, and a step is ticked only when the member has really done it (UC-3).
AC5: In a moderated test, 80 % of new members finish their first part within 15 minutes (UC-3).
AC6: Inserting V-wheels with eccentric spacers offers the animated hint, and making an idler slot offers the tension note (SRC-27#p11, step 10; SRC-27#p13, step 12) (UC-1).
AC7: An empty project, sketch, model tree and library shelf each say why they are empty and name the first action (UC-1).
AC8: A value field with a recommended value shows the one-line reason for it beside the field (UC-1).

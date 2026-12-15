---
id: F-APP-4
title: Hints, error coach and built-in tutorial
status: active
version: 0.2.0
rev: 0
page: FEAT.APP
slot: features
order: 4
source: [SRC-15#p2, SRC-15#p18, SRC-15#p24, SRC-15#p25, SRC-16#p5, SRC-16#p10, SRC-16#p11, SRC-16#p14]
requires: [F-TYPE-3, F-HIST-1]
hash: b1e7423bf31d
pins: [definition@0.4.0]
---

G1: A first-time member finishes a simple part for their craft within 15 minutes of a 10-minute tutorial, and is never left stuck.
C1: At every moment the app says the next step in one sentence, with its shortcut (AP-2). Must.
C2: When something fails, the app names what failed, says why in plain words with the measured cause, and offers two fixes that can be applied at once (AP-2). Must.
C3: Every recommended value carries a one-line reason. Should.
C4: Each empty part of the app explains itself and offers the first action. Should.
C5: A 10-minute interactive tutorial ships for each project type: phone stand (3D print), shelf (woodworking), ESP32 case (electronics), drilled bracket (machining) (AP-2). Must.
C6: An animation shows how turning an eccentric spacer closes the gap on a V-wheel (UF-21). Could.
C7: An idler slot carries a note on belt tension with a link to the twang test (UF-22). Could.
AC1: With any tool active, the hint names the next action, and it changes as soon as that action is done (UC-1).
AC2: A fillet too large for its edge gives a message with the largest radius that works, and applying that fix repairs the model (UC-2).
AC3: A failure never opens a dialog with no way forward; the model stays usable (UC-2).
AC4: Each tutorial can be completed from start to finish by following its steps, and a step is ticked only when the member has really done it (UC-3).
AC5: In a moderated test, 80 % of new members finish their first part within 15 minutes (UC-3).
AC6: Inserting V-wheels with eccentric spacers offers the animated hint, and making an idler slot offers the tension note (SRC-27#p11, step 10; SRC-27#p13, step 12) (UC-1).

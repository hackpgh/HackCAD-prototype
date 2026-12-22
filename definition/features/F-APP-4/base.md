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
<!-- file: prose.md -->
**Problem.** Members give up on CAD programs when they do not know the next step or cannot tell why something was refused. Manuals do not help in the middle of a task.

**Change.** A hint always says the next step in one sentence, with the shortcut. When something fails, the error coach says what failed and why, with the measured cause, and offers two fixes as buttons, for example "Fillet too large for this edge · Try 1.5 mm · Edit fillet". Recommended values carry a one-line reason, and empty panels say what to do first. Failures never end in a dead-end dialog.

A 10-minute tutorial for each project type lets a newcomer build something real: a phone stand (3D print), a shelf (woodworking), an ESP32 case (electronics) or a drilled bracket (machining). Each step is ticked when it has been done. Two small hints come from the camera slider tutorial: an animation of an eccentric spacer closing the gap on a V-wheel, and a belt tension note on idler slots.

**Done when.** The hint follows what the member does; a too-large fillet can be fixed with one click; every tutorial runs from start to finish; and 80 % of new members finish their first part within 15 minutes in a moderated test.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Know what to do next
---

**Actor:** New member. **Precondition:** A tool is active or a panel is empty.

**Goal:** Continue without asking someone or leaving the app.

**Outcome:** The member has done the next step and the advice has moved on.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Get unstuck after a failure
---

**Actor:** Member. **Precondition:** A feature cannot be built with the values given.

**Goal:** Understand the cause and repair the part.

**Outcome:** The model builds again with a value the member accepted, or the feature is open for editing.
<!-- file: usecases/UC-3.md -->
---
id: UC-3
title: Learn by building something
---

**Actor:** New member. **Precondition:** HackCAD is installed; no experience is needed.

**Goal:** Build a first real part for their own craft in about 10 minutes.

**Outcome:** A finished tutorial project that the member made, and the confidence to start their own.

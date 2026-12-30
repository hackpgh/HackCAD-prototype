---
id: F-SKT-9
title: Sketch text
status: active
version: 0.2.0
rev: 0
page: FEAT.SKT
slot: features
order: 9
source: [SRC-15#p14, SRC-15#p15, SRC-18#p18, SRC-18#p25, SRC-23#p12, SRC-24#p22]
requires: [F-SKT-2]
hash: 7fb03cebffd4
pins: [definition@0.12.1]
---

G1: A member can put words on a part, such as button labels, and cut or raise them like any other shape.
C1: Should: place a line of text in a sketch and turn it into closed outlines that can be extruded or engraved (SK-5, text part).
C2: Should: let the member choose the font and the height, and change the words later (SK-5, text part).
AC1: Typing STOP gives closed outlines of those four letters at the chosen height, and the holes inside O and P stay open (UC-1). (SRC-23#p12, step 11)
AC2: Changing the words later updates what was made from them, without placing the text again (UC-1).
AC3: A project with text opens with the same outlines on a computer that lacks the font (UC-1).
N1: Only sketch text is in scope for 1.0. Equation curves, the other half of SK-5, are post-1.0 backlog.
N2: Cutting or raising the outlines, also on curved faces, belongs to F-FEAT-11.
<!-- file: prose.md -->
**Problem.** Panels need labels and toys need names. Importing lettering from a drawing program is an extra tool to learn, and the words can no longer be edited.

**Change.** Text is a sketch tool: click, type, pick a font and a height. The letters become outlines that can be engraved, raised or cut through. The words stay editable, so correcting a label updates the part. The outlines are stored in the project, so it looks the same on a computer that does not have the font.

This feature covers text only. Curves from equations are planned for after 1.0.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Label a panel
---

**Actor.** A member making a control panel or a nameplate.

**Precondition.** A sketch is open on the face to be labelled.

**Goal.** Put readable words on the part.

**Outcome.** The words are closed outlines at the chosen size, ready to be engraved or raised, and can still be edited.

---
id: F-SKT-3
title: Constraints in plain words
status: active
version: 0.2.0
rev: 0
page: FEAT.SKT
slot: features
order: 3
source: [SRC-15#p14, SRC-15#p15, SRC-15#p40, SRC-18#p6, SRC-18#p7, SRC-18#p8, SRC-18#p9]
requires: [F-SKT-2]
hash: 1e5e08398046
---

G1: A member always knows which rules hold a sketch together, in words they understand.
C1: Must: offer the geometric rules coincident, horizontal, vertical, parallel, perpendicular, tangent, equal, symmetric, midpoint, concentric, collinear, on curve and lock (SK-3).
C2: Must: add the obvious rules while the member draws, show each one as it is added, and let the member draw without them (SK-3).
C3: Must: show by colour and by a second cue whether geometry is free, fully defined or in conflict (SK-3).
C4: Must: list every rule of the sketch in plain words, grouped by the selected item, and let each be hidden or removed (SK-7).
C5: Must: mark the rules beside the geometry they belong to, with a choice of all marks, dimensions only, or none (SK-7).
C6: Must: offer only the rules that are valid for the current selection, most likely first (SK-7).
AC1: A line drawn nearly level becomes horizontal and its mark appears; drawn with auto rules held off, it stays as drawn (UC-1).
AC2: The list of a rectangle's rules reads in words such as "Top edge is horizontal", with no constraint jargon or entity numbers (UC-2).
AC3: Removing a rule from the list frees the geometry it held, and the colour changes to show it (UC-2).
AC4: With two lines selected, the offered rules are ones two lines can take; Concentric is not among them (UC-1).
AC5: A fully defined sketch is black and a partly free one has blue in it, and the two are distinguishable without colour (UC-2). (SRC-23#p8, step 7)
AC6: Hiding a rule's mark leaves the rule in force (UC-2).
N1: "Constraint" is the tool's name in menus; the text a member reads about a sketch says what the rule does.
<!-- file: prose.md -->
**Problem.** The biggest trouble members have with FreeCAD is not knowing which rules exist, what is still free, and why a sketch suddenly refuses an edit.

**Change.** HackCAD answers the first question on screen all the time. Obvious rules are added as you draw, and each shows a small mark beside its geometry. A list names every rule in plain words, such as "Top edge is horizontal", and any rule can be hidden or removed there. If you cannot remember what a rule is called, select the items and HackCAD lists only the rules that make sense for them.

Free geometry is blue with open handles, and fully defined geometry is black with solid handles, so the state also reads without colour.
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Make a sketch keep its shape
---

**Actor.** A member who wants lines to stay level, equal or centred.

**Precondition.** A sketch with some geometry is open.

**Goal.** Tell the sketch which relationships must hold.

**Outcome.** The rules are in force and marked. Most were added while drawing, and the rest were picked from a short list that fits the selection.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Find out why a sketch behaves as it does
---

**Actor.** A member, often opening someone else's sketch.

**Precondition.** The sketch has rules.

**Goal.** See every rule and take out the one that is in the way.

**Outcome.** The member has read the rules in plain words and removed or hidden the ones they chose.

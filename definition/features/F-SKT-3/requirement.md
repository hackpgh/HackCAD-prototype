---
id: F-SKT-3
title: Constraints in plain words
status: active
version: 0.12.1
rev: 3
page: FEAT.SKT
slot: features
order: 3
source: [SRC-38, SRC-15#p14, SRC-15#p15, SRC-15#p40, SRC-18#p6, SRC-18#p7, SRC-18#p8, SRC-18#p9, SRC-37]
requires: [F-SKT-2]
hash: c7e3578d433d
refs: [UC-1, UC-2]
pins: [definition@0.10.1]
---

G1: A member always knows which rules hold a sketch together, in words they understand.
C1: Must: offer the geometric rules coincident, horizontal, vertical, parallel, perpendicular, tangent, equal, symmetric, midpoint, concentric, collinear, on curve and lock (SK-3).
C2: Must: add the obvious rules while the member draws, show each one as it is added, and let the member draw without them (SK-3).
C3: Must: show by colour and by a second cue whether geometry is free, fully defined or in conflict (SK-3).
C4: Must: list every rule of the sketch in plain words, grouped by the selected item, and let each be hidden or removed (SK-7).
C5: Must: mark the rules beside the geometry they belong to, with a choice of all marks, dimensions only, or none (SK-7).
C6: Must: offer only the rules that are valid for the current selection, most likely first (SK-7).
C7: Must: keep the marks and size labels readable when the sketch is shown small, by leaving out those that would crowd or cover one another, and bring them back when the member zooms in (SRC-37).
AC1: A line drawn nearly level becomes horizontal and its mark appears; drawn with auto rules held off, it stays as drawn (UC-1).
AC2: The list of a rectangle's rules reads in words such as "Top edge is horizontal", with no constraint jargon or entity numbers (UC-2).
AC3: Removing a rule from the list frees the geometry it held, and the colour changes to show it (UC-2).
AC4: With two lines selected, the offered rules are ones two lines can take; Concentric is not among them (UC-1).
AC5: A fully defined sketch is black and a partly free one has blue in it, and the two are distinguishable without colour (UC-2). (SRC-23#p8, step 7)
AC6: Hiding a rule's mark leaves the rule in force (UC-2).
AC7: Zoomed out until a sketch of 40 rules is about 150 px across, no mark or size label overlaps another; the marks of rules in conflict are still shown, the member is told how many marks are left out, and zooming back in shows every mark again, with every rule still in force (UC-2). (SRC-37)
AC8: While a rule is pointed at, in the list or at its mark, the curves it ties together are drawn 4 px wide over a 12 px halo and its points as 9 px dots, in every theme and without relying on colour, and pointing away returns the sketch as it was (SRC-38) (UC-2).
N1: "Constraint" is the tool's name in menus; the text a member reads about a sketch says what the rule does.

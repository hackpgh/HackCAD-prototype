---
id: SCR-LIB-01
title: Library rail
status: active
version: pending
rev: 10
area: LIB
maturity: draft
serves: [F-LIB-1, F-LIB-3 (E6 E8 S4 S5), F-SKT-13 (E9 S6 I5)]
satisfies: [F-LIB-1.AC1, F-LIB-1.AC4, F-LIB-1.AC7, F-LIB-3.AC1, F-SKT-13.AC1, F-SKT-13.AC2, F-SKT-13.AC4, F-SKT-13.AC3, F-SKT-13.AC6, F-SKT-13.AC7, F-SKT-13.AC8]
source: [SRC-44, SRC-15#p18, SRC-15#p51, SRC-16#p5, SRC-16#p14, SRC-18#p34, SRC-18#p40]
hash: 8121bb0889e2
pins: [definition@0.12.4]
refs: [DLG-ELEC-08, DLG-LIB-03, DLG-LIB-04, DLG-SKETCH-05, SCR-LIB-02]
---

E1: Search box | top of the rail | finds names, sizes, tags and standards on all shelves; results from the project type's shelves come first.
E2: Shelves | a tree: with a tool set chosen in the switcher, its shelves; in Model, those of the project type and of each tool set that is on | for 3D print: Hardware, Printer parts, Storage; Motion and Electronics with their tool sets; "All shelves" at the end; for woodworking: Lumber, Sheet goods, Hardware and Router bases, side by side.
E3: Part card | picture, name and the middle one of its sizes; for a part without sizes its screw and number of holes, or its opening; in search results also its shelf | click it, or Enter on it, to open its details.
E4: Details | a page of the rail in place of the cards: name, picture, size list (left out for a part without sizes), for a router base or plate its screw, its holes, its bolt circle where it has one and its centre opening, the settings of the chosen size, the insert choice, "Dimensions from …" naming the source as plain text, "Back to the parts", and for the admin on a space part with a kept earlier version "Bring back version <n>" | —
E5: Check note | under the source | "Check against the maker's datasheet before you cut."
E6: Owner line | on shared parts | "Shared by Ana", with Suggest change, which opens a box under it: the suggestion's text, a changed copy chosen from the open project's parts (or none), and Send; Suggest change is off, saying why, on one's own part or a part with no owner.
E7: Measure from my plate | button under the cards of the Router bases shelf | opens DLG-LIB-03; on the shelf Boards, Measure my display in the same place opens DLG-ELEC-08; neither is shown on other shelves or while a search is on.
E8: My library / Space / Built-in | filter chips under the search | all on by default; Space is off, and its tip says why, when no space folder is chosen; for the admin a badge after Space with the number of parts waiting, and for an owner the number of open suggestions on their parts, both counted in one badge, which is left out when nothing waits (DLG-LIB-04 I1).
E9: Shape for the sketch | in E4 in place of the insert choice, only while a sketch is open | "Seen from" with three pictures of the part's outline at the chosen size: Top, Front, Side; the tick "With inner edges", off at first; then the buttons Add to this sketch and Show as reference, and the line "Only its shape comes in, the part is not added to the project".
S1: no results: "No match for 'nema 99' · Show all shelves · Import STEP · Reference box".
S2: shelf empty: "Nothing here yet · Publish a part to this shelf".
S3: search shows parts of other shelves: each result names its shelf.
S4: space library not reachable: a grey line under the chips "Space library offline · parts already used in projects still work" and Retry; the shelves show the parts as last read.
S5: sent to the space: a line under the chips for each of the member's own parts, "<name>: Waiting for approval", or "<name>: returned · <reason>"; other members do not see them.
S6: shape not available: while the outlines are being made the sides and both buttons are grey; a side from which the part has no outline that can be used is grey, with the reason as its hover text; a shape with curves that cannot have rules comes in held together as one, and a line says so.
I1: entry: a click on the rail; below 1440 px window width the rail is an icon strip that opens over the viewport.
I2: typing filters after each key; Enter opens the first result.
I3: drag a card into the viewport or onto a face → SCR-LIB-02.
I4: double-click a card → the part is placed at the origin, or on the selected face.
I5: while a sketch is open: Add to this sketch or Show as reference in E9 puts the shape on the pointer, held at the part's centre; it snaps to points of the sketch and to its origin; R turns it by 90°, M mirrors it, a click or Enter places it as one step of undo and Esc leaves it out; a card dragged onto the canvas asks first (DLG-SKETCH-05); double-click a card opens its details; the picked size and side are kept for the next time in the same sketch.
A1: the shelves are a tree and the results a list, both usable by keyboard; Enter on a result starts placing with the arrow keys.

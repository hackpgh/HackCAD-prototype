---
id: SCR-LIB-01
title: Library rail
status: active
version: 0.1.0
rev: 0
area: LIB
maturity: draft
serves: [F-LIB-1, F-LIB-3 (E6 E8 S4 S5)]
satisfies: [F-LIB-1.AC1, F-LIB-1.AC4, F-LIB-1.AC7, F-LIB-3.AC1]
source: [SRC-15#p18, SRC-15#p51, SRC-16#p5, SRC-16#p14, SRC-18#p34, SRC-18#p40]
hash: 2338ba0fd8fb
pins: [definition@0.2.0]
---

E1: Search box | top of the rail | finds names, sizes, tags and standards on all shelves; results from the project type's shelves come first.
E2: Shelves | from the project type and the tool sets that are on | for 3D print: Hardware, Printer parts, Storage; Motion and Electronics with their tool sets; "All shelves" at the end.
E3: Part card | picture, name, most used size | drag it into the viewport, or click it to open its details.
E4: Details | size list, settings, "Dimensions from …" with a link, and the insert choice | —
E5: Check note | under the source | "Check against the maker's datasheet before you cut."
E6: Owner line | on shared parts | "Shared by Ana", with Suggest change.
E7: Measure from my plate | button on the Router bases shelf | opens DLG-LIB-03.
E8: My library / Space / Built-in | filter chips | all on by default.
S1: no results: "No match for 'nema 99' · Show all shelves · Import STEP · Reference box".
S2: shelf empty: "Nothing here yet · Publish a part to this shelf".
S3: search shows parts of other shelves: each result names its shelf.
S4: space library not reachable: a grey line "Space library offline · parts already used in projects still work" and Retry.
S5: waiting for approval: the owner's card says "Waiting for approval"; other members do not see it.
I1: entry: I, or a click on the rail; below 1440 px window width the rail is an icon strip that opens over the viewport.
I2: typing filters after each key; Enter opens the first result.
I3: drag a card into the viewport or onto a face → SCR-LIB-02.
I4: double-click a card → the part is placed at the origin, or on the selected face.
A1: the shelves are a tree and the results a list, both usable by keyboard; Enter on a result starts placing with the arrow keys.
<!-- file: prose.md -->
The rail on the left holds every ready-made part. What is shown first depends on the project type, and nothing is out of reach: the search always covers all shelves.

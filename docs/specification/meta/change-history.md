---
title: Change history
spec_version: 0.1.0
status: approved
updated: 2026-01-01
page_id: META.CHANGES
---

# Change history

Every version, newest first, with every page it changed. Generated from `changes/` by `vio-docs build`.

| Version | Date | Pages | Summary |
|---|---|---|---|
| 0.21.4 | 2026-12-30 | `ARCH.1`, `ARCH.2`, `REQ.APP`, `REQ.ASM`, `REQ.CAM`, `REQ.DRW`, `REQ.ELEC`, `REQ.FAB`, `REQ.FEAT`, `REQ.HIST`, `REQ.LIB`, `REQ.MACH`, `REQ.SKT`, `REQ.TYPE`, `REQ.VIEW`, `REQ.WOOD` | audit after 22 issues (#402): clauses corrected to the code, missing test cases, store and architecture gaps |
| 0.21.3 | 2026-12-27 | `ARCH.1`, `ARCH.2`, `REQ.ASM`, `REQ.FAB`, `REQ.PRM`, `REQ.WOOD` | specification audit (#371): as built |
| 0.21.2 | 2026-12-27 | `ARCH.1`, `ARCH.2`, `REQ.FAB`, `REQ.LIB`, `REQ.PRM`, `REQ.PRT`, `REQ.TYPE`, `REQ.WOOD`, `REQ.XCH` | The change records of #355 to #357, #364 and #73 to #78, as built (#371) |
| 0.21.1 | 2026-12-25 | `ARCH.1`, `ARCH.2`, `REQ.APP`, `REQ.DRW`, `REQ.LIB`, `REQ.SKT`, `REQ.VIEW`, `REQ.XCH` | Specification audit: clauses as built for the offline sample gallery, part shapes, part references, the PDF options and the section view; stored entities for sheets, variants, print, layouts and space records; criteria linked and test cases filled (#354) |
| 0.21.0 | 2026-12-25 | `ARCH.1`, `ARCH.2`, `REQ.APP`, `REQ.DRW`, `REQ.FEAT`, `REQ.LIB`, `REQ.PRM`, `REQ.PRT`, `REQ.SKT`, `REQ.VIEW`, `REQ.XCH` | The change records of the issues up to #341, and the specified work of #342 to #348 (#354) |
| 0.20.18 | 2026-12-22 | `ARCH.1`, `REQ.APP`, `REQ.DRW`, `REQ.ELEC`, `REQ.FEAT`, `REQ.LIB`, `REQ.XCH` | audit (#320): clauses and test cases for the new definition criteria; A-API-1 lists the printer, library, cutting and circuit functions; suspects reviewed |
| 0.20.17 | 2026-12-22 | `REQ.FEAT` | as built (#136): snap fits, living hinges and springs |
| 0.20.16 | 2026-12-22 | `REQ.ELEC` | As built (#115): the first part makes the netlist too (R-ELEC-001 C1); Export circuit in the File menu until the breadboard view is built (SCR-ELEC-01 E15); the netlist and circuit file implemented (R-ELEC-001, R-ELEC-002) |
| 0.20.15 | 2026-12-22 | `REQ.XCH` | DXF and SVG export for cutting, as built (#71) |
| 0.20.14 | 2026-12-22 | `REQ.DRW` | As built (#67): New sheet's too-large state offers Use Tabloid; the Drawing workspace's sheet list has Delete sheet in a sheet's menu, a view's properties include tangent edges and reference bodies and its scales follow the document's units; R-DRW-001 TC-2 is on Tabloid, where the plate's views fit at 1:4 |
| 0.20.13 | 2026-12-21 | `REQ.APP` | As built (#64): hint bar and error coach |
| 0.20.12 | 2026-12-21 | `REQ.SKT` | As built (#61): R-SKT-038 TC-1 and R-SKT-039 anchors, snapping and tests as run |
| 0.20.11 | 2026-12-21 | `ARCH.1`, `ARCH.2`, `REQ.APP`, `REQ.LIB` | as built (#55): library file fields, C API of the library, test cases as run |
| 0.20.10 | 2026-12-21 | `REQ.FEAT` | R-FEAT-019 TC-4 verifies C8 and names the tests of its refusal (#310) |
| 0.20.9 | 2026-12-21 | `ARCH.2` | specification audit (#307): kept geometry in M-DOC-1, suspects settled |
| 0.20.8 | 2026-12-21 | `ARCH.1`, `REQ.FEAT`, `REQ.XCH` | Shapes kept in a project are read by a checked reader (#306) |
| 0.20.7 | 2026-12-21 | `REQ.XCH` | R-XCH-008 as built: a mesh corner attracts within 6 px as it is seen on the sketch's plane; DLG-EXPORT-05 is its dialog |
| 0.20.6 | 2026-12-21 | `ARCH.1`, `REQ.XCH` | STEP import and export and mesh references as built (#53) |
| 0.20.5 | 2026-12-21 | `ARCH.1`, `REQ.XCH` | as built (#51): STL export, the check of closed solids and the export functions of the C interface |
| 0.20.4 | 2026-12-21 | `ARCH.2`, `REQ.SKT` | as built (#300): the origin of a sketch, its mark, its menu and its dialog; rules keep the origin of their making |
| 0.20.3 | 2026-12-21 | `REQ.SKT` | R-SKT-055 as built: the rulers show only while the view looks straight at the plane, on plates of the canvas colour, named in the text colour, without the unit; zero moves in at the ends of an edge (#299) |
| 0.20.2 | 2026-12-21 | `REQ.SKT` | R-SKT-054 as built: the origin planes show while a new place is picked for the open sketch (#298) |
| 0.20.1 | 2026-12-20 | `REQ.PRT` | Printer profiles and bed check as built: R-PRT-001 C7 and TC-4, R-PRT-002 C5, R-PRT-003 C1 C2 C4 C5 C6 |
| 0.20.0 | 2026-12-20 | `ARCH.2`, `REQ.SKT` | Axes, rulers and sketch origin: R-SKT-054, R-SKT-055, R-SKT-056, M-SKT-1 F12 (#298 #299 #300) |
| 0.19.16 | 2026-12-20 | `ARCH.1`, `ARCH.2` | specification audit: M-FEAT-1 condition, A-API-1 hc_execute_later, A-EVAL-1 step types and modules as built; suspects settled (#292) |
| 0.19.15 | 2026-12-20 | `REQ.FEAT` | R-FEAT-026 as built (#47): the profile in the sketch's own X and Y; the gap grows a cut and shrinks a join or new body; C7 the edges of another body read as it was at the step; TC-2 and TC-3 givens as built |
| 0.19.14 | 2026-12-20 | `REQ.PRM` | Conditional features as built (#46): the condition on the Magnet holes cut, replacement by another parameter, Only when on the history menu |
| 0.19.13 | 2026-12-20 | `REQ.FEAT` | As built (#45): named fits, sockets and test fits corrected to the build |
| 0.19.12 | 2026-12-20 | `REQ.TYPE` | As built (#41): Draft is an own tool of 3D print, after Shell (R-TYPE-017 C2, R-TYPE-001 notes) |
| 0.19.11 | 2026-12-20 | `REQ.FEAT` | R-FEAT-013 C4 and TC-4, R-FEAT-014 C2 as built (#41) |
| 0.19.10 | 2026-12-20 | `REQ.HIST` | As built (#35): R-HIST-016 and R-HIST-017 match the rebuild while sketching |
| 0.19.9 | 2026-12-19 | `ARCH.1` | as built (#282): A-EVAL-1 names Inputs::left by step ID and solid_of() in place of left_by() |
| 0.19.8 | 2026-12-19 | `ARCH.1`, `REQ.FEAT`, `REQ.HIST`, `REQ.VIEW` | audit (#278): test cases for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11; A-EVAL-1 and A-API-1 as built; R-VIEW-002 release attribution |
| 0.19.7 | 2026-12-19 | `REQ.SKT` | R-SKT-006 C3 as built (#277): a later step that fails does not lose the sketch's face |
| 0.19.6 | 2026-12-19 | `REQ.SKT` | R-SKT-006 C1 as built (#276): the sketch plane is found on its face as the body stood before the sketch |
| 0.19.5 | 2026-12-19 | `REQ.VIEW` | As built (#268): R-VIEW-002 C18, the plain-drag hint shows once the project has a step |
| 0.19.4 | 2026-12-19 | `REQ.VIEW` | As built (#267): Shift + wheel on macOS pans sideways; how a plain two-finger drag or wheel notch chooses between zoom and pan (R-VIEW-002) |
| 0.19.3 | 2026-12-19 | `REQ.SKT` | As built (#265): R-SKT-052 TC-2 holds a length on the octagon's seventh side; the prose says where a polygon's record is kept, what Width reads, and that rounded corners block a new count |
| 0.19.2 | 2026-12-19 | `REQ.APP` | as built (#264): the Name field of Properties (R-APP-029) and C8 of R-APP-028 |
| 0.19.1 | 2026-12-19 | `REQ.APP` | as built (#269): R-APP-028 C7, no command for the same name |
| 0.19.0 | 2026-12-19 | `REQ.VIEW` | SRC-42: a chosen step comes to the middle of the 3D view (R-VIEW-017), on demand with Shift+F, Zoom to fit on a step and a setting (R-VIEW-018); choosing a step ends the first framing (R-VIEW-002 C9) |
| 0.18.0 | 2026-12-19 | `REQ.APP`, `REQ.SKT`, `REQ.VIEW` | SRC-41: rename in place and in Properties (R-APP-028, R-APP-029, R-SKT-038); a polygon keeps its sides and width (R-SKT-052); value fields that say they take typing (R-SKT-053); drag orbits, Option+drag pans, sideways scroll pans, Shift+drag box, provisional (R-VIEW-002, R-VIEW-003, R-SKT-047) |
| 0.17.2 | 2026-12-19 | `ARCH.1`, `REQ.HIST`, `REQ.SKT`, `REQ.TYPE` | Audit #258: as built — the preview in A-EVAL-1, A-API-1 and A-REND-1; test cases for R-HIST-004 C12 and R-SKT-037 C1; R-TYPE-015 CR-2 (#255) and R-HIST-014 CR-1 (#34) were released in 0.14.11 with #250; suspects reviewed and repinned |
| 0.17.1 | 2026-12-19 | `ARCH.1`, `REQ.APP`, `REQ.SKT` | As built (#39): benchmarks compared with the version before on one runner, in two runs, budgets scaled to the runner |
| 0.17.0 | 2026-12-18 | `REQ.SKT` | Leaving a sketch selects it (R-SKT-047 C13, TC-10; #256) |
| 0.16.1 | 2026-12-18 |  | as built (#34): a Used by chip finishes the sketch, opens the step's panel and opens the sketch again when it closes (R-HIST-014 CR-1) |
| 0.16.0 | 2026-12-18 | `REQ.HIST` | A sketch step's picture shows its drawing (R-HIST-011 C2, C9, TC-5; #253) |
| 0.15.2 | 2026-12-18 | `REQ.APP` | The status bar counts solid bodies only: a selected sketch alone leaves the selection summary blank (#252) (R-APP-011 C2, TC-5). |
| 0.15.1 | 2026-12-18 | `REQ.SKT` | A box drag that holds no part keeps a selected sketch, within its drawing or beside it (R-SKT-047 C8, TC-9, #251). |
| 0.15.0 | 2026-12-18 | `REQ.SKT` | A selected sketch stays selected and shown on a click on empty space or on anything that is not a part; only another pick, Shift+click, Esc or the sketch lists end it (SRC-40, #257). (R-SKT-047 C8, TC-8) |
| 0.14.11 | 2026-12-18 | `REQ.HIST`, `REQ.SKT`, `REQ.TYPE` | The in-place sketch label can be read over the planes from every side (R-SKT-047 C6, #250): its screen-reader widget no longer shows as an empty box where the renderer draws into the window. |
| 0.14.10 | 2026-12-18 | `REQ.FEAT` | as built (#254): Revolve takes the axes of the origin and of the sketch |
| 0.14.9 | 2026-12-18 | `REQ.FEAT`, `REQ.TYPE` | As built (#249): a selected sketch can be made a part with Extrude, Revolve, Sweep and Loft |
| 0.14.8 | 2026-12-18 | `REQ.TYPE` | As built (#243): R-TYPE-017 has eleven common tools with Mirror; added tools such as Parameters come last and go into More first |
| 0.14.7 | 2026-12-18 | `REQ.SKT` | as built (#239): the Dimension tool never places a size twice |
| 0.14.6 | 2026-12-18 | `REQ.VIEW` | As built (#242): R-VIEW-016, the ground grid |
| 0.14.5 | 2026-12-18 | `REQ.FEAT` | As built (#43): pattern, mirror, idler end and combine (R-FEAT-018, R-FEAT-019, R-FEAT-020, R-FEAT-035) |
| 0.14.4 | 2026-12-18 | `REQ.FEAT` | Fillet and chamfer as built (#40): R-FEAT-010 CR-1, R-FEAT-011 CR-1, R-FEAT-012 CR-1 |
| 0.14.3 | 2026-12-18 | `REQ.FEAT` | As built (#42): R-FEAT-016 and R-FEAT-017 corrected to the Hole tool and threads as built |
| 0.14.2 | 2026-12-18 | `REQ.VIEW` | As built (#144, Measure): R-VIEW-011 TC-5 uses a cut hole; R-VIEW-012 C1 keeps Shift+M for Midpoint inside a sketch, its tests are named; SCR-SHELL-10 I1 and I5 say so and how Esc closes the panel in a narrow window. |
| 0.14.1 | 2026-12-18 | `REQ.SKT` | As built (#240): a click on a selected sketch's drawing in the 3D view keeps it selected; R-SKT-047 C10 and TC-6 corrected |
| 0.14.0 | 2026-12-18 | `REQ.TYPE` | SRC-39 (#243): Text is a woodworking tool too (CNC toolpaths), not common to every type; Shell stays with 3D print |
| 0.13.0 | 2026-12-18 | `REQ.SKT`, `REQ.TYPE`, `REQ.VIEW` | SRC-38: no second size where the sketch has one, a click on a drawn sketch keeps it selected, a hovered rule stands out, a ground grid in the 3D view, common tools in every type, sketch on a base plane without a selection (#239-#244) |
| 0.12.7 | 2026-12-18 | `ARCH.1`, `REQ.SKT` | audit (#232): A-BLD-1 hidden inline functions of the kernel, R-SKT-046 C9 and TC-6; specification suspects settled |
| 0.12.6 | 2026-12-18 | `REQ.SKT` | As built (#220): every clash that names its rules offers a way out; 3/24 offers two |
| 0.12.5 | 2026-12-18 | `REQ.APP` | As built (#219): R-APP-026 says which screens keep their text with letters twice as wide, and which still do not |
| 0.12.4 | 2026-12-18 | `REQ.FEAT` | As built (#30): Revolve turns about a line of its sketch or one of its axes (no edge yet); Sweep takes lines, arcs or splines of a sketch as its path and follows a face that starts flat; Loft matches start points itself (no moving them yet) |
| 0.12.3 | 2026-12-18 | `REQ.SKT` | R-SKT-046 as built (#228): what a closed curve and a taken-over shape count by; TC-3, TC-5 and V1 start where every mark is drawn |
| 0.12.2 | 2026-12-18 | `REQ.SKT` | R-SKT-047 as built: Shift+click in either list, at most two sketches drawn, the label under the lowest corner with the face in the core's words (#229) |
| 0.12.1 | 2026-12-17 | `REQ.SKT` | As built (#230): bodies switch in a sketch — C6 and S10 also show the bodies for Pick a new source and a new face for a lost face; TC Givens as built; E13 off has no frame or fill |
| 0.12.0 | 2026-12-17 | `REQ.HIST`, `REQ.TYPE` | The picture buttons are named for what they show: Hide/Show tool pictures on the toolbar, Hide/Show step pictures on the history bar (developer's decision); a low window hides the step pictures and their button, as built (R-HIST-011 C8, SCR-MODEL-02 E7) (#38) |
| 0.11.1 | 2026-12-17 | `REQ.TYPE` | As built (#38): R-TYPE-011 and R-TYPE-012 corrected to the picture toolbar |
| 0.11.0 | 2026-12-17 | `REQ.SKT` | SRC-37: R-SKT-046 marks and size labels give way where the sketch is too small to read; R-SKT-047 a selected sketch is drawn in place in the 3D view; R-SKT-048 bodies can be hidden while a sketch is open |
| 0.10.38 | 2026-12-17 | `ARCH.1`, `REQ.HIST` | As built (#33): step pictures and Split view (R-HIST-011, R-HIST-012, A-API-1 P20) |
| 0.10.37 | 2026-12-17 | `REQ.SKT` | R-SKT-037 as built: C8 (no switched-off, rolled-back or dependent features in the list); TC-1 and TC-2 cover it (#37) |
| 0.10.36 | 2026-12-17 | `REQ.SKT` | R-SKT-034, R-SKT-035, R-SKT-036 as built (#26): a group of corners is one radius dimension and equal rules, a chamfer measured on a construction arc, one rule row per group; badges while the shape is selected and no tool is on; the refusal under the field |
| 0.10.35 | 2026-12-17 | `REQ.FEAT`, `REQ.PRM` | Extrude and push-pull as built: the body a join, cut or intersect works on, distances with units and formulas, a minus as the other direction, a parameter made with =name, matching slots cut in one step, a fraction with a unit as one number (#29) |
| 0.10.34 | 2026-12-17 | `REQ.SKT` | as built (#25): R-SKT-032 and R-SKT-033 as built, tests in Qt Test |
| 0.10.33 | 2026-12-17 | `REQ.APP` | R-APP-007 as built (#218): recovery copies go over the space of the copy before the last |
| 0.10.32 | 2026-12-17 | `ARCH.1` | A-UI-1 prose as built (#222): the repair card and the conflict card derive from FloatingCard |
| 0.10.31 | 2026-12-17 | `ARCH.1` | A-EVAL-1 prose as built (#224): a step type states its sizes and where its step goes |
| 0.10.30 | 2026-12-17 | `ARCH.1` | As built (#226): commands and views that need the bodies, and views read apart, are declared in each module's tables |
| 0.10.29 | 2026-12-17 | `REQ.SKT` | as built (#191): R-SKT-023 TC-5 judges the card times on a slower computer by how many times slower it runs |
| 0.10.28 | 2026-12-17 | `ARCH.1`, `REQ.APP`, `REQ.SKT` | Audit 4 (#221): clean-ups, top row, conflict card, autosave bars and the known gaps #218-#220 as built; suspects settled |
| 0.10.27 | 2026-12-17 | `REQ.SKT` | As built (#191): R-SKT-023 TC-5, R-SKT-024 TC-6 and R-SKT-031 TC-5 name the tests of the clash time, every way out and the note of a measured size |
| 0.10.26 | 2026-12-17 | `ARCH.1`, `REQ.SKT` | The other ways out of a clash are looked for beside the window: R-SKT-023 C8 and TC-7, A-API-1 P19 views read apart, A-UI-1 (#177) |
| 0.10.25 | 2026-12-17 | `REQ.APP` | R-APP-007 as built (#217): TC-2 holds the 5 ms in optimised builds; sanitizer, unoptimised and WebAssembly builds are held to half of a change that waits for its copy |
| 0.10.24 | 2026-12-17 | `REQ.APP` | R-APP-026 as built (#189): TC-5, the top row fits the smallest window |
| 0.10.23 | 2026-12-16 | `ARCH.1` | A-UI-1 as built: background work of the shell goes through LatestJob, and Project's read functions assert the window's thread (#183) |
| 0.10.22 | 2026-12-16 | `ARCH.1` | As built (#182): A-UI-1 names the parts the workspace frame was split into and the mode that has the last word |
| 0.10.21 | 2026-12-16 | `ARCH.1` | As built (#188): choosing where a sketch lies is a layer of its own, SketchPlacement, that the sketch mode asks (A-UI-1) |
| 0.10.20 | 2026-12-16 | `ARCH.1` | As built (#181): the families of sketch tools implement SketchTool and the sketch mode asks them in one ordered list (A-UI-1) |
| 0.10.19 | 2026-12-16 | `ARCH.1` | A-TEST-1 as built: the tests of the document store in three files and a random walk with one file of changes per module (#187) |
| 0.10.18 | 2026-12-16 | `ARCH.1` | Each core module offers its commands and views as tables, joined from the list of modules (#186) |
| 0.10.17 | 2026-12-16 | `ARCH.1` | As built (#180): the commands and views of sketches share their argument helpers and their opening; A-DOC-1 and A-API-1 say so |
| 0.10.16 | 2026-12-16 | `ARCH.1` | as built (#184): A-TEST-1 names the shared test fixtures that replace helper code copied between tests |
| 0.10.15 | 2026-12-16 | `ARCH.1`, `ARCH.2`, `REQ.APP`, `REQ.HIST`, `REQ.SKT` | specification audit (#178): the card, naming, rebuild, dimension values, file format and shell as built; test cases backfilled; suspects settled |
| 0.10.14 | 2026-12-16 | `REQ.HIST` | Names, references, their repair and the corpus as they are built: the end faces keep the region as it was chosen, long lists become checksums, a guess never moves a sketch, opening a file changes nothing |
| 0.10.13 | 2026-12-16 | `REQ.SKT` | The measured heights of R-SKT-031 TC-1 with three decimal places, as the app shows them |
| 0.10.12 | 2026-12-16 | `ARCH.1`, `REQ.VIEW` | as built (#36): the labelled bottom view, with the front at its upper side, dotted outlines, dashed pockets, and no ghosts of an outdated model |
| 0.10.11 | 2026-12-16 | `ARCH.1`, `REQ.HIST`, `REQ.TYPE` | As built (#27): a worker thread rebuilds only what changed and keeps the last good model |
| 0.10.10 | 2026-12-16 | `REQ.PRM` | As built (#22), item by item. R-PRM-005: what is being typed stays when the panel closes or the project changes (C11, TC-5). R-PRM-006: leaving a field with an unknown name makes no parameter (C10, TC-6) |
| 0.10.9 | 2026-12-16 | `REQ.SKT` | as built (#20): projected edges, their links and what happens when a source is lost |
| 0.10.8 | 2026-12-16 | `ARCH.1`, `REQ.SKT` | A rule that clashes or repeats, as it is built: the fewest rules that were found, rules of one list row go together, and the wording of the notes; the solver offers the fixes (#19) |
| 0.10.7 | 2026-12-16 | `ARCH.1` | as built: the test of the screens registers how each screen opens in one file per screen (A-TEST-1) |
| 0.10.6 | 2026-12-16 | `ARCH.1` | As built (#18): free directions shown as arrows, the status bar names what is free, Lock position in one step |
| 0.10.5 | 2026-12-16 | `ARCH.1` | as built (#172): the modes of the workspace describe their own hint, properties, bars, Esc, search entries and menu items (A-UI-1) |
| 0.10.4 | 2026-12-15 | `REQ.SKT` | The hint bar names the rules that fight (R-SKT-016.C7), as built (#17) |
| 0.10.3 | 2026-12-15 | `ARCH.1` | as built (#170): the solver's source files |
| 0.10.2 | 2026-12-15 | `ARCH.1` | A-UI-1 as built: what works in the 3D view is a layer of it, in one fixed order (#169) |
| 0.10.1 | 2026-12-15 | `ARCH.1`, `ARCH.2`, `REQ.SKT`, `REQ.VIEW` | audit (#168): specification brought in line with the code as built: size of the view buttons (R-VIEW-015.C11, TC-3), TC-8 for R-SKT-012.C8, A-UI-1, A-SOLV-1, A-REND-1, A-TEST-1 and M-SKT-1 describe what is built |
| 0.10.0 | 2026-12-15 | `REQ.VIEW` | the projection icon is a floor grid, with plainer tooltips (SRC-36, #165) |
| 0.9.3 | 2026-12-15 | `REQ.SKT` | As built (#16): splines, fillets, offsets, trims and mirrors in a sketch; IDs are never used again |
| 0.9.2 | 2026-12-15 | `REQ.VIEW` | R-VIEW-015 as built: tooltips keep off the row of view buttons and go when what they say is no longer true (#163) |
| 0.9.1 | 2026-12-15 | `ARCH.2`, `REQ.PRM` | As built: parameter scopes, values from printer, stock and library parts, and sets (#23) |
| 0.9.0 | 2026-12-15 | `REQ.VIEW` | view buttons as one row of icons under the corner widget, with tooltips (SRC-35, #163) |
| 0.8.12 | 2026-12-15 | `REQ.SKT` | As built (#15): drawing, automatic rules and regions of sketches |
| 0.8.11 | 2026-12-15 | `ARCH.2`, `REQ.SKT` | as built (#14): sketches on planes and faces |
| 0.8.10 | 2026-12-15 | `REQ.TYPE` | As built (#157): the side panels become rails below 1440 px times the interface scale |
| 0.8.9 | 2026-12-15 | `REQ.TYPE` | Toolbar headers that shrink and open the groups of Show all tools (#156) |
| 0.8.8 | 2026-12-15 | `REQ.VIEW` | As built (#154): the axis widget's drag also begins on a ball, after 4 px, and along the ring only the horizon tilts |
| 0.8.7 | 2026-12-15 | `REQ.VIEW` | As built (#153): a pan or orbit that begins just beside the model takes hold of the edge or corner in reach |
| 0.8.6 | 2026-12-15 | `REQ.APP`, `REQ.PRM`, `REQ.SKT`, `REQ.TYPE` | Timed tests fail on the fault and not on a busy computer: autosave with a large project, sending against a server that answers after the checks; no times judged in the iPadOS simulator (#161) |
| 0.8.5 | 2026-12-15 | `REQ.VIEW` | As built (#153): Pan and Orbit say how to stop with guided mode off too, end when another project opens, and leave Option (Alt) with a left drag working |
| 0.8.4 | 2026-12-15 | `REQ.PRM`, `REQ.SKT` | as built (#160): speed tests judge the best of several batches |
| 0.8.3 | 2026-12-15 | `REQ.TYPE` | Readable toolbar text, as built: macOS gives tool buttons a font of 10 pt, so the toolbar sets the app's size (#155) |
| 0.8.2 | 2026-12-15 | `REQ.VIEW` | Move the camera, as built: directions of the wheel with Option and Control, one two-finger drag keeps its move, Alt after scrolling does not open the menu bar (#152) |
| 0.8.1 | 2026-12-15 | `REQ.PRM` | Formulas and chains of parameters of any length on a small stack; at most 100 nested brackets or signs in a row; long loops named in short (#159) |
| 0.8.0 | 2026-12-15 | `ARCH.1`, `REQ.SKT` | As built by #13: the sketch solver's drag methods and PlaneGCS stand-ins (A-SOLV-1), changes of size among the free directions (R-SKT-002 C3), the benchmark comparison as a Python build test (R-SKT-004) |
| 0.7.1 | 2026-12-14 | `REQ.TYPE` | R-TYPE-008 TC-1 says how the 100 ms of C2 is measured (#150) |
| 0.7.0 | 2026-12-14 | `REQ.TYPE`, `REQ.VIEW` | SRC-34: scroll zooms with Option (Alt) to orbit and Control to pan, Option + left drag as the middle button (R-VIEW-002); Pan and Orbit buttons (R-VIEW-013); axis widget and free rotation (R-VIEW-014); shrink groups of the Show all tools bar (R-TYPE-015); readable toolbar text (R-TYPE-016) |
| 0.6.1 | 2026-12-14 | `REQ.APP` | as built (#10): acceptance harness; window pictures also fail on 64 differing pixels in one 32 x 32 square, and a baseline taken another way is not comparable |
| 0.6.0 | 2026-12-14 | `REQ.APP` | R-APP-916 as built (#149): the project view of hc_query also gives the type in use and the precision |
| 0.5.0 | 2026-12-14 | `ARCH.1`, `REQ.APP` | Audit 1 (#146): hc_query owned by new R-APP-916, built interface functions listed in A-API-1, R-APP-003 prose as built |
| 0.4.5 | 2026-12-14 | `ARCH.2`, `REQ.APP`, `REQ.TYPE` | As built (#8): the question before another project takes the place of the open one, failing saves, and what the tests of the window check |
| 0.4.4 | 2026-12-14 | `ARCH.2`, `REQ.APP`, `REQ.TYPE` | As built (#7): units per document and project types as data |
| 0.4.3 | 2026-12-14 | `ARCH.1`, `REQ.VIEW` | As built (#6): the 3D view, its camera and selecting |
| 0.4.2 | 2026-12-14 | `ARCH.1`, `REQ.APP` | As built: project files, autosave and crash recovery (#5) |
| 0.4.1 | 2026-12-14 | `REQ.APP` | Screens match their mockups, as built (#145) |
| 0.4.0 | 2026-12-14 | `REQ.APP` | Screens match their mockups; Fusion style on every system (R-APP-915) |
| 0.3.4 | 2026-12-14 | `ARCH.1`, `REQ.APP` | as built (#3): document store, command log, undo and the C interface |
| 0.3.3 | 2026-12-14 | `ARCH.1`, `REQ.FEAT` | as built (#4): kernel adapter, extrude and mesh |
| 0.3.2 | 2026-12-14 | `REQ.APP` | as built (#2): Clang in the presets, pinned actions, read-only workflow |
| 0.3.1 | 2026-12-14 | `ARCH.1`, `REQ.APP` | Build system as built (#1) |
| 0.3.0 | 2026-12-14 | `ARCH.1`, `ARCH.2`, `REQ.CAM`, `REQ.ELEC`, `REQ.VIEW` | Defer the Genmitsu; add the Measure tool (SRC-32) |
| 0.2.0 | 2026-12-14 | `ARCH.1`, `ARCH.2`, `ARCH.3`, `REQ.APP`, `REQ.ASM`, `REQ.CAM`, `REQ.DRW`, `REQ.ELEC`, `REQ.FAB`, `REQ.FEAT`, `REQ.HIST`, `REQ.LIB`, `REQ.MACH`, `REQ.MOT`, `REQ.PRM`, `REQ.PRT`, `REQ.SKT`, `REQ.TYPE`, `REQ.VIEW`, `REQ.WOOD`, `REQ.XCH` | First definition, design and specification of HackCAD 1.0, from the confirmed ING-2 plan |
| 0.1.0 | 2026-01-01 | `index.md`, `meta/change-history.md` | Initialized. |

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.1.0 | 2026-01-01 | Page created |

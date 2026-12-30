---
title: Change history
def_version: 0.1.0
status: approved
updated: 2026-01-01
page_id: META.CHANGES
---

# Change history

Every version, newest first, with every page it changed. Generated from `changes/` by `vio-docs build`.

| Version | Date | Pages | Summary |
|---|---|---|---|
| 0.12.4 | 2026-12-30 | `FEAT.ASM`, `FEAT.CAM`, `FEAT.ELEC`, `FEAT.FEAT`, `FEAT.MACH`, `FEAT.SKT`, `FEAT.VIEW`, `FEAT.WOOD` | definition audit (#402): criteria made measurable as built, suggested joints are fixed joints, two missing requires |
| 0.12.3 | 2026-12-27 | `FEAT.FAB`, `FEAT.LIB`, `FEAT.PRM`, `FEAT.WOOD` | definition audit: woodworking, process-per-part and stock criteria made measurable as built (#371) |
| 0.12.2 | 2026-12-27 | `FEAT.FAB` | The change records of #355 to #357, #364 and #73 to #78, as built (#371) |
| 0.12.1 | 2026-12-25 | `FEAT.APP`, `FEAT.ASM`, `FEAT.CAM`, `FEAT.DRW`, `FEAT.LIB`, `FEAT.PRM`, `FEAT.PRT`, `FEAT.SKT`, `FEAT.VIEW`, `FEAT.XCH` | definition audit: measurable bars, built behaviour of the print, library, drawing, section and sketch work, missing requires (#354) |
| 0.12.0 | 2026-12-25 | `FEAT.APP`, `FEAT.DRW`, `FEAT.LIB`, `FEAT.SKT` | The change records of the issues up to #341, and the specified work of #342 to #348 (#354) |
| 0.11.2 | 2026-12-22 | `FEAT.APP`, `FEAT.CAM`, `FEAT.DRW`, `FEAT.ELEC`, `FEAT.FEAT`, `FEAT.LIB`, `FEAT.VIEW`, `FEAT.XCH` | definition audit 10: measurable bars, built behaviour, requires (#320) |
| 0.11.1 | 2026-12-21 | `FEAT.PRT`, `FEAT.XCH` | definition audit: as built #48 #51 #53 #306, measurable criteria (#307) |
| 0.11.0 | 2026-12-20 | `FEAT.SKT` | Axes stay visible in a sketch (F-SKT-1 C9 AC11); new F-SKT-12 Sketch rulers and origin (#298 #299 #300) |
| 0.10.2 | 2026-12-20 | `FEAT.FEAT`, `FEAT.HIST`, `FEAT.PRM` | definition audit: shell, draft, split, fit, edge profile, conditions and final-result criteria as built (#292) |
| 0.10.1 | 2026-12-19 | `FEAT.SKT`, `FEAT.VIEW` | definition audit (#278): AC16 turn by drag as built, AC10 box as Shift + drag; suspects reviewed and re-pinned |
| 0.10.0 | 2026-12-19 | `FEAT.VIEW` | SRC-42: the chosen step comes to the middle of the view (F-VIEW-1 C12, C13, AC17-AC19, UC-4) |
| 0.9.0 | 2026-12-19 | `FEAT.APP`, `FEAT.SKT`, `FEAT.VIEW` | SRC-41: names for parts, sketches and steps (F-APP-6); polygon sides as a property and plain typed fields (F-SKT-2); sideways scroll pans, drag orbits, Option+drag pans, Shift+drag boxes (F-VIEW-1) |
| 0.8.1 | 2026-12-19 | `FEAT.VIEW` | audit (#258): Measure note brought in line with the build (#144); 35 suspect requires citations reviewed and re-pinned |
| 0.8.0 | 2026-12-18 | `FEAT.SKT` | A selected sketch stays selected and shown on a click on empty space or on anything that is not a part; only another pick, Shift+click, Esc or the sketch lists end it (SRC-40, #257). (F-SKT-1 AC10) |
| 0.7.1 | 2026-12-18 | `FEAT.FEAT` | as built (#254): Revolve takes the axes of the origin and of the sketch |
| 0.7.0 | 2026-12-18 | `FEAT.TYPE` | SRC-39 (#243): Text is a woodworking tool too (CNC toolpaths), not common to every type; Shell stays with 3D print |
| 0.6.0 | 2026-12-18 | `FEAT.SKT`, `FEAT.TYPE`, `FEAT.VIEW` | SRC-38: no second size where the sketch has one, a click on a drawn sketch keeps it selected, a hovered rule stands out, a ground grid in the 3D view, common tools in every type, sketch on a base plane without a selection (#239-#244) |
| 0.5.1 | 2026-12-18 | `FEAT.FEAT`, `FEAT.HIST`, `FEAT.SKT`, `FEAT.TYPE` | definition audit: picture toolbar, step pictures, revolve/sweep/loft, drafting styles and corners as built (#232) |
| 0.5.0 | 2026-12-17 | `FEAT.SKT` | SRC-37: sketch marks give way when small on screen (F-SKT-3); a selected sketch shows where it lies, and bodies can be hidden while sketching (F-SKT-1) |
| 0.4.6 | 2026-12-17 | `FEAT.APP`, `FEAT.SKT` | definition audit: conflict card, top row at wide letters and autosave bars as built (#221) |
| 0.4.5 | 2026-12-16 | `FEAT.SKT` | definition audit: F-SKT-5 C5 trimmed to what is built (#178) |
| 0.4.4 | 2026-12-16 | `FEAT.HIST`, `FEAT.SKT` | definition audit: measurable bars for built features (#178) |
| 0.4.3 | 2026-12-15 | `FEAT.VIEW` | AC13 measures the buttons for the view, not the cube or the axis widget (#168) |
| 0.4.2 | 2026-12-15 | `FEAT.VIEW` | Definition audit (#168): F-VIEW-1 view controls stated as capability |
| 0.4.1 | 2026-12-15 | `FEAT.APP`, `FEAT.HIST`, `FEAT.VIEW` | Definition audit (#168): F-VIEW-1 icon row and SRC-35/36, measurable bars in F-VIEW-1, F-APP-5, F-HIST-5 |
| 0.4.0 | 2026-12-14 | `FEAT.APP`, `FEAT.TYPE`, `FEAT.VIEW` | SRC-34: free rotation and navigation without a middle button (F-VIEW-1), shrinkable tool groups (F-TYPE-3), readable text on high-density screens (F-APP-5) |
| 0.3.2 | 2026-12-14 | `FEAT.CAM`, `FEAT.VIEW` | F-CAM-7 and F-VIEW-6: original wording restored: the audit's measure could not be met by an ordinary image, or was weaker than the intent (#146) |
| 0.3.1 | 2026-12-14 | `FEAT.CAM`, `FEAT.FEAT`, `FEAT.TYPE`, `FEAT.VIEW` | definition audit 1 (#146) |
| 0.3.0 | 2026-12-14 | `FEAT.CAM`, `FEAT.ELEC`, `FEAT.VIEW` | Defer the Genmitsu; add the Measure tool (SRC-32) |
| 0.2.0 | 2026-12-14 | `FEAT.APP`, `FEAT.ASM`, `FEAT.CAM`, `FEAT.DRW`, `FEAT.ELEC`, `FEAT.FAB`, `FEAT.FEAT`, `FEAT.HIST`, `FEAT.LIB`, `FEAT.MACH`, `FEAT.MOT`, `FEAT.PRM`, `FEAT.PRT`, `FEAT.SKT`, `FEAT.TYPE`, `FEAT.VIEW`, `FEAT.WOOD`, `FEAT.XCH` | First definition, design and specification of HackCAD 1.0, from the confirmed ING-2 plan |
| 0.1.0 | 2026-01-01 | `index.md`, `meta/change-history.md` | Initialized. |

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.1.0 | 2026-01-01 | Page created |

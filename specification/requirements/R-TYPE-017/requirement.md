---
id: R-TYPE-017
title: Common tools in every project type
status: active
version: 0.21.4
rev: 9
page: REQ.TYPE
slot: reqs
order: 17
source: [F-TYPE-1.C6, F-TYPE-1.AC6, F-TYPE-1.C4, F-TYPE-1.N1, SRC-38, SRC-39]
constrained_by: [A-PROF-1, A-UI-1]
requires: [R-TYPE-001, R-TYPE-006, R-TYPE-007]
design: [SCR-SHELL-05.E2, SCR-SHELL-05.S4, SCR-SHELL-05.I8, SCR-MODEL-01.E3]
hash: 9bc29376da5c
refs: [A-PROF-1, A-UI-1, R-TYPE-006]
---

C1: A-PROF-1 MUST ship one list of common tools, shared by every project type, as data: `sketch`, `extrude`, `revolve`, `sweep`, `loft`, `edges`, `hole`, `pattern`, `mirror`, `combine` and `measure`, in this order.
C2: A-PROF-1 MUST list in each built-in type profile only its own tools: woodworking `cut_from_stock`, `glue_up`, `joinery`, `cabinet`, `drawers`, `turning`, `engrave`, `inlay`, `cut_list`, `print_plans`, `arrange`, `exploded_view`, `text`; print3d `split`, `shell`, `draft`, `fits`, `print_features`, `edge_profile`, `colour`, `orient`, `text`; electronics `board`, `place_part`, `route`, `enclosure`, `design_check`; machining `metal_bar`, `hole_wizard`, `thread`, `pocket`, `chamfer`, `tolerance`, `mark_machined`.
C3: A-UI-1 MUST offer, in the Model set of the toolbar of every project type while "Show all tools" is off, the common tools first, then the type's own tools, then those the app adds to the Model set (such as Parameters), each tool once, of each only those that can use the selection (R-TYPE-006 C3).
C4: A-UI-1 MUST move the type's own tools and those the app adds into "More ▾", last first, before any common tool, when the toolbar has no room for all of them.
C5: A-UI-1 MUST begin the All crafts group shown while "Show all tools" is on with the common tools, in the order of C1.
C6: A-PROF-1 MUST drop from the tools of a space profile those that are common, so that each is offered once, in the place of C3.
C7: A-UI-1 MUST count a finished sketch in the selection as something Sketch, Extrude, Revolve, Sweep, Loft and Measure can use, and no other common tool.
V1: A new project of each type, with nothing selected, shows the common tools first and then its own; a narrow window moves its own tools into More first.

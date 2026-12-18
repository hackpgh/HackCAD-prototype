---
id: F-TYPE-1
title: Project type at creation, switchable, Show all tools
status: active
version: 0.2.0
rev: 0
page: FEAT.TYPE
slot: features
order: 1
source: [SRC-15#p4, SRC-15#p5, SRC-15#p6, SRC-15#p19, SRC-18#p29, SRC-18#p30]
requires: [F-TYPE-2]
hash: e18ca5a61664
pins: [definition@0.3.1]
---

G1: The app starts out fitted to what the member is making, without ever locking a tool away.
C1: Creating a project asks what the member is making: Woodworking, 3D print, Electronics or Machining (PT-1). Must.
C2: The type sets the starting units, tools, library shelves, drawing style and export choices (PT-1). Must.
C3: The type can be changed at any time without changing the model (PT-1). Must.
C4: Every tool can be reached from every type (PT-1). Must.
C5: Extra tool sets can be added when the project is created or later, without changing its type (TU-1). Must.
AC1: Choosing 3D print, naming the project and creating it opens an empty project in millimetres (SRC-25#p2, step 1) (UC-1).
AC2: Choosing Woodworking gives inch fractions and the Lumber, Sheet goods and Hardware shelves (SRC-26#p2, step 1) (UC-1).
AC3: Switching the type of a finished project changes no dimension, feature or body (UC-2).
AC4: A tool belonging to another type can be found and used in fewer than three actions (UC-2).
AC5: Adding Motion and Electronics to a 3D print project adds their tools and shelves and leaves the type as 3D print (SRC-24#p2, step 1) (UC-1).
<!-- file: prose.md -->
**Problem.** A CAD program that shows everything overwhelms a newcomer, and one that hides things frustrates everyone else. Woodworkers, printers, electronics builders and machinists each need a different small set of tools first.

**Change.** A new project starts with one question: what are you making? Woodworking, 3D print, Electronics or Machining then sets the starting units, tools, library shelves, drawing style and export choices. The model underneath is the same for all four. The type can be changed at any time without changing the model, and every tool stays reachable from every type. A project that crosses crafts adds tool sets (for example Motion and Electronics on a 3D print project) when it is created or later. The type itself does not change.

**Done when.** A 3D print project opens empty in millimetres; a woodworking one opens in inch fractions with Lumber, Sheet goods and Hardware; switching the type changes no size or feature; and a tool from another type can be used in fewer than three actions (assumed).
<!-- file: usecases/UC-1.md -->
---
id: UC-1
title: Start a project for my craft
---

**Actor:** Member. **Precondition:** HackCAD is running with no project open.

**Goal:** Get the right units, tools and parts for what they are making, without knowing tool names.

**Outcome:** An empty project of the chosen type is open, with any extra tool sets added.
<!-- file: usecases/UC-2.md -->
---
id: UC-2
title: Use a tool from another craft
---

**Actor:** Member. **Precondition:** A project of one type is open and needs a tool another type shows.

**Goal:** Use that tool, or change the type, without starting again.

**Outcome:** The tool has been used, and nothing already modelled has changed.

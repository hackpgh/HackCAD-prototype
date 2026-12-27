---
title: "Features: Parameters and variants"
def_version: 0.12.3
status: draft
updated: 2026-12-27
page_id: FEAT.PRM
---

# Features: Parameters and variants

### F-PRM-1 — Named parameters and =name fields

**Requires:** F-APP-1

**Problem.** The same wall thickness is typed in ten places, and nine of them are changed. The relationship between sizes lives only in the member's head.

**Change.** Any number can have a name. Type =r_corner instead of a number; if the name is new, HackCAD asks for its value and creates it. An existing dimension can be turned into a parameter, and several equal ones can be tied to one. Formulas such as travel + 100 or 3 in + 5 mm work in every field.

A value from a parameter always shows its name and its number together, and shows where else it is used. A formula that loops back to itself is refused with the loop named. Deleting a parameter that is in use asks what should replace it.

**F-PRM-1.UC-1 — Size a project from a few numbers**

**Actor.** A member planning a part or a machine.

**Precondition.** A project is open.

**Goal.** Enter the main sizes once and let the rest follow.

**Outcome.** The sizes have names, derived sizes are calculated, and one change updates every use.

**F-PRM-1.UC-2 — Name a number while working**

**Actor.** A member who notices that a number will be needed again.

**Precondition.** A value is being typed, or a dimension already exists.

**Goal.** Give the number a name without leaving the work at hand.

**Outcome.** The parameter exists and drives that value, and it can be used anywhere else.

### F-PRM-2 — Parameter scopes and sets

**Requires:** F-PRM-1, F-TYPE-2

**Problem.** A clearance belongs to the printer, a thickness to the plywood and a hole spacing to the project. Mixed into one list, they get edited in the wrong place.

**Change.** Each parameter has a home. Project parameters are the default. A part may have its own, so the same name can mean different values in two parts. Printer and material values, such as printer.slip and stock.thickness, can be used in any formula but are changed only where they belong. A library part's settings, such as rail.length, can be driven by a project parameter.

A set of parameters can be copied to another project, for example the sizes of the Gridfinity system.

**F-PRM-2.UC-1 — Use values that belong to the printer, the stock or a part**

**Actor.** A member designing a part that must fit.

**Precondition.** The project has a printer or a stock chosen.

**Goal.** Let the fit and the thickness come from the real printer and material.

**Outcome.** The formulas use those values, and changing the printer or the stock updates the part.

**F-PRM-2.UC-2 — Bring a system's sizes into a new project**

**Actor.** A member starting another part of a modular system.

**Precondition.** One project already holds the system's parameters.

**Goal.** Reuse them without typing them again.

**Outcome.** The new project has its own copy of the set, and name clashes were settled by the member.

### F-PRM-3 — Design tables, variants and configurator

**Requires:** F-PRM-1, F-FEAT-2, F-XCH-1, F-XCH-2

**Problem.** A storage bin is needed in four sizes. Copying the model four times means fixing every later mistake four times.

**Change.** A variant is a named set of parameter values with a quantity. The table shows a picture for each, and choosing a row takes the model to those sizes. All variants can be shown together, which reveals a size that does not work before anything is printed.

Every variant can be exported in one step. File names are built from the values, such as bin-2x1x3.3mf, so each file says what it is.

**F-PRM-3.UC-1 — Make a family of sizes from one model**

**Actor.** A member with a parametric part.

**Precondition.** The part's main sizes are parameters.

**Goal.** Define the sizes that are needed and see that each one works.

**Outcome.** The project holds a named set of variants, each seen and checked.

**F-PRM-3.UC-2 — Export the whole family**

**Actor.** A member ready to print.

**Precondition.** The project has variants.

**Goal.** Get one correctly named file per variant.

**Outcome.** The files are written with names that state their sizes, and the model is unchanged.

### F-PRM-4 — Conditional features

**Requires:** F-PRM-1, F-HIST-1

**Problem.** Some members want magnets in their storage bins and some do not. Two copies of the model drift apart.

**Change.** Any feature can have a condition: it is built only when a yes/no parameter says so. With magnets = yes the bin has its eight magnet holes; with magnets = no they are gone.

A switched-off feature stays in the history, greyed, and shows its condition, so nobody wonders where the holes went.

**F-PRM-4.UC-1 — Offer an option on a part**

**Actor.** A member publishing a part that others will adjust.

**Precondition.** The optional feature exists, and so does a yes/no parameter.

**Goal.** Let one switch add or remove the option.

**Outcome.** The feature appears and disappears with the parameter, and the history explains why.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.3 | 2026-12-27 | definition audit (#371): 0.71 in is birch plywood; plain 3/4 in plywood is 23/32 in |
| 0.12.1 | 2026-12-25 | requires the STL and 3MF writers used by the batch export (#354) |
| 0.10.2 | 2026-12-20 | as built: shell, draft, split, fit, edge profile, conditions and final-result acceptance criteria made measurable (#292) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.12.1 | 2026-12-25 | requires the STL and 3MF writers used by the batch export (#354) |
| 0.10.2 | 2026-12-20 | as built: shell, draft, split, fit, edge profile, conditions and final-result acceptance criteria made measurable (#292) |
| 0.2.0 | 2026-12-14 | Page created |

---
title: "Features: Woodworking"
def_version: 0.12.4
status: draft
updated: 2026-12-30
page_id: FEAT.WOOD
---

# Features: Woodworking

### F-WOOD-1 — Stock library

**Requires:** F-LIB-1, F-PRM-2

**Problem.** Lumber is sold by names, not sizes. Members who type 3/4 for plywood find that nothing fits the dadoes they cut.

**Change.** The library has the common lumber and sheets with their real sizes next to their names, and a space can edit them to match its supplier. One click makes a stock the project's stock; its true thickness is then available everywhere as `stock.thickness`. Rough boards can be listed with the size they will be milled to, so that joints use the milled size and the shopping list uses the rough one.

**F-WOOD-1.UC-1 — Start from what the store sells**

**Actor:** a woodworker starting a project. **Precondition:** a project is open.

**Goal:** model with the sizes the wood really has.

**Outcome:** the project has a stock whose true thickness drives parts and joints.

**F-WOOD-1.UC-2 — Plan with rough lumber**

**Actor:** a woodworker buying hardwood. **Precondition:** the lumber yard sells rough boards.

**Goal:** model the milled size, and know the rough size to buy.

**Outcome:** the stock entry holds both sizes.

### F-WOOD-2 — Cut parts from stock with grain

**Requires:** F-WOOD-1, F-FEAT-1, F-FAB-1

**Problem.** "Grain: along width" means nothing before the part exists, and a box with the right size still does not say what it is made of.

**Change.** Parts are cut from a stock, as in the shop. The member drags a rectangle on the sheet, or cuts a length from a board, and types the sizes. An arrow shows the grain while they draw, and the choices are named by the edges of the part, such as "along the 20 in side". The part remembers its stock, grain and cuts, so the cut list makes itself.

**F-WOOD-2.UC-1 — Cut a part from a sheet or board**

**Actor:** a woodworker. **Precondition:** a stock has been chosen.

**Goal:** a part of the right size, from the right material, with the grain the right way.

**Outcome:** a part linked to its stock and grain, ready for joints and the cut list.

### F-WOOD-3 — Joinery

**Requires:** F-WOOD-2

**Problem.** Cut a groove in one board and the other board must get longer. Doing both by hand, in two sketches, is where cabinets go wrong on screen and then in the shop.

**Change.** Select two parts that meet, choose the joint, and both change together. Dado, rabbet, mortise and tenon, dowel, pocket hole and box joint are available. Sizes start from the parts' real thickness and follow it. When a joint makes a part longer, HackCAD points at the part and adds a note to its line in the cut list, so nobody cuts the apron an inch short.

**F-WOOD-3.UC-1 — Join two parts**

**Actor:** a woodworker with two parts that touch or meet. **Precondition:** both parts were cut from stock.

**Goal:** a joint that fits, without working out both halves.

**Outcome:** both parts are changed, and stay matched.

**F-WOOD-3.UC-2 — See what the joint did to my parts**

**Actor:** a woodworker checking sizes. **Precondition:** a joint with a tenon or a groove was made.

**Goal:** know which parts are now longer, and by how much.

**Outcome:** lengthened parts are pointed out in the model and in the cut list.

### F-WOOD-4 — Cabinet, drawers, glue-up, mill-to

**Requires:** F-WOOD-3

**Problem.** Five panels, three boxes of five parts each, three fronts, and every size depends on the plywood's thickness and the slides' gap. That is where hand-drawn cabinets fail.

**Change.** The member gives a cabinet's outside size and gets five panels with their joints. The properties of the cabinet list every panel, with a way to edit each one or its joint. Add drawers, say how many, choose even or graduated heights and the slides, and the boxes come out the right width. Wide tops are made from boards with their rings alternating, and the app says why. Everything follows when a size changes.

**F-WOOD-4.UC-1 — Build a cabinet from its outside size**

**Actor:** a member building shop furniture. **Precondition:** the project has a sheet stock.

**Goal:** a cabinet that fits its place, without drawing panels.

**Outcome:** five joined panels, each of which can be changed on its own.

**F-WOOD-4.UC-2 — Fit drawers to the opening**

**Actor:** the same member. **Precondition:** a cabinet with an open front.

**Goal:** drawers that run on the slides they bought.

**Outcome:** boxes, fronts and slides sized to the opening.

**F-WOOD-4.UC-3 — Make a wide top from boards**

**Actor:** a furniture maker. **Precondition:** a lumber stock is chosen.

**Goal:** a top wider than any board, that stays flat.

**Outcome:** a panel made of listed boards, with alternating rings.

### F-WOOD-5 — Turning profile and 1:1 template

**Requires:** F-WOOD-2, F-XCH-4

**Problem.** At the lathe you set callipers to a diameter and mark where along the blank it goes. A sketch of half a leg, with half-diameters, is no help there.

**Change.** A turning profile is drawn as half an outline beside its axis, but its dimensions read as diameters, at stations measured from the top. A faint mirror image shows the whole leg. One field keeps the top square for the aprons. The profile then prints at full size on ordinary paper, taped together, with the station table and a one-inch square to prove the printer did not shrink it.

**F-WOOD-5.UC-1 — Design a turned leg**

**Actor:** a woodturner. **Precondition:** a square blank exists.

**Goal:** a leg drawn the way it will be turned.

**Outcome:** a leg, square where asked and round elsewhere, with its stations and diameters.

**F-WOOD-5.UC-2 — Take the shape to the lathe**

**Actor:** the same turner. **Precondition:** the leg is finished.

**Goal:** a full-size pattern to hold against the blank.

**Outcome:** a true 1:1 print with stations and diameters.

### F-WOOD-6 — Inlay

**Requires:** F-WOOD-2, F-FEAT-11

**Problem.** Cut a pocket and a matching piece from the same drawing and they will not go together: the bit rounds the corners of one and not the other, and there is no room for glue.

**Change.** Inlay makes both parts from one shape. The member picks the depth, the wood of the insert and a fit in plain words. Inside corners are rounded the same way in both, to the smallest bit that can cut the shape, and the app shows which bit that is. Both parts stay linked to the artwork.

**F-WOOD-6.UC-1 — Inlay a shape in another wood**

**Actor:** a woodworker with access to the CNC. **Precondition:** a closed shape lies on a face.

**Goal:** a pocket and an insert that fit on the first try.

**Outcome:** two matched parts, both marked for the CNC.

### F-WOOD-7 — Plans, cut list, lumber order, sheet layout

**Requires:** F-WOOD-2, F-FAB-1, F-DRW-1, F-XCH-4

**Problem.** The model is done, but the saw needs a list, the lumber yard sells by the board foot, and the bench needs drawings.

**Change.** All of it comes from the model. The cut list groups parts by stock, with grain and quantity. The lumber order goes back to rough sizes and adds waste for the lumber's grade. The sheet layout shows how the parts fit on real 4 × 8 sheets, saw cuts included. Plans print as a set: the whole thing, the exploded view, a page for each distinct part and the joints. Nothing is stored as a list, so nothing goes out of date.

**F-WOOD-7.UC-1 — Know what to buy**

**Actor:** a woodworker before going to the lumber yard. **Precondition:** the parts are cut from stock.

**Goal:** one list of what to buy, with enough for mistakes.

**Outcome:** a cut list and an order in board feet, sheets and pieces.

**F-WOOD-7.UC-2 — Get the most from a sheet**

**Actor:** a woodworker at the table saw. **Precondition:** the project has sheet parts.

**Goal:** as few sheets as possible, with the grain right.

**Outcome:** a printed layout per sheet, with labelled parts.

**F-WOOD-7.UC-3 — Print plans for the shop**

**Actor:** a woodworker going to the shop. **Precondition:** the model is finished.

**Goal:** paper that has everything needed to build it.

**Outcome:** one document with overview, parts, joints and cut list.

### F-WOOD-8 — Test fit and exploded build order

**Requires:** F-WOOD-3

**Problem.** Parts that look right on screen can be a sixteenth short, and glue does not wait while you work out which side goes on first.

**Change.** Test fit looks at every joint and every pair of parts and reports gaps and overlaps with their size and place. It runs by itself after each change of a project that has joints, and offers to fix what it finds. The exploded view plays the build order step by step, so the member can try the glue-up before opening the bottle.

**F-WOOD-8.UC-1 — Check that the joints fit**

**Actor:** a woodworker before cutting. **Precondition:** at least two parts are joined.

**Goal:** find gaps and clashes while they are free to fix.

**Outcome:** a clean report, or a list of places with sizes.

**F-WOOD-8.UC-2 — Rehearse the build**

**Actor:** the same woodworker. **Precondition:** the parts are joined.

**Goal:** know the order in which parts go together.

**Outcome:** an order that can be played, changed and printed.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.4 | 2026-12-30 | #402 audit: the fit numbers as built, and artwork comes from F-FEAT-11 (requires); #402 audit: the plan set is the chosen sheets, with one page for each distinct cut part, as built |
| 0.12.3 | 2026-12-27 | definition audit (#371): requires F-FAB-1 for the cut process; refusal of a too large part made measurable; definition audit (#371): cabinet panels, their list, drawer proportions, boards and refusals stated as built; definition audit (#371): dado depth, meeting tolerance and refusals of a joint made measurable as built; definition audit (#371): plain and birch plywood thickness named, a criterion for measured sizes and opening without the library; definition audit (#371): gap and overlap limits and the played order made measurable; test fit includes bought and reference bodies |
| 0.2.0 | 2026-12-14 | Page created |
| 0.12.3 | 2026-12-27 | definition audit (#371): requires F-FAB-1 for the cut process; refusal of a too large part made measurable; definition audit (#371): cabinet panels, their list, drawer proportions, boards and refusals stated as built; definition audit (#371): dado depth, meeting tolerance and refusals of a joint made measurable as built; definition audit (#371): plain and birch plywood thickness named, a criterion for measured sizes and opening without the library; definition audit (#371): gap and overlap limits and the played order made measurable; test fit includes bought and reference bodies |
| 0.2.0 | 2026-12-14 | Page created |

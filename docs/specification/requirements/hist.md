---
title: "Requirements: History and rebuild"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.HIST
---

# Requirements: History and rebuild

### R-HIST-001 — Rebuild from the first changed step, reusing cached results

**Requirement.** A part is rebuilt by running the steps of each of its bodies in order. Until features can change a body, every extrude is a body of its own. Each step is a pure function: it gets the shape so far, the faces and edges it refers to, and its parameter values, and returns a new shape together with the names of its faces. It reads nothing else. Each result is stored under a hash (at least 128 bits) of everything that went in: step type and version, values, references, the hashes of its inputs and the versions of the kernel adapter and of the kernel. Values are in mm and degrees, so changing the units shown changes no hash; the name of a step is not part of it either. After an edit, only steps with a new hash are evaluated; the rest come from the cache, and other bodies are not touched. A failure is kept like a shape, so a step that cannot work is not tried again and again. A suppressed step, or one whose condition is off, hands its input on unchanged. The same document always gives the same names, counts and volume. One cache serves all projects of the app. It holds 512 MB by default (assumed; triangles are counted exactly, shapes are estimated) and drops the least recently used results first, which costs time but never changes a result. A part with 50 steps rebuilds completely in under 1 s on the hardware floor (8 GB RAM, integrated GPU).

**Rationale.** Pure steps can be tested alone, cached safely and cancelled at any time (SRC-15#p44, SRC-15#p57). Naming depends on repeatable evaluation. Including the step version and the kernel version in the key prevents a file opened in a newer HackCAD from using results of an older one.

**Verification.** A counter shows which steps ran after an edit; repeated evaluations are compared; the 50-step part is timed by the CI benchmarks against their own earlier times. Whether it takes under 1 s on the hardware floor is not measured: no such runner exists. On a fast Mac, 50 joins to one growing body take about 0.76 s, a change in the last step 0.04 s.

---

### R-HIST-002 — Rebuild in the background and drop outdated jobs

**Requires:** R-HIST-001

**Requirement.** Rebuilding never runs on the thread that calls the core, so the window stays responsive. When a newer edit arrives, the running job for that document is stopped before its next step. The kernel cannot be interrupted, so a step in progress finishes first, however long it takes, and only then the newer job starts; what the outdated step made goes to the cache and nowhere else. Steps that were already finished stay in the cache. The shell is told when a job starts, when each step is done, and when the job ends or is cancelled, always with the job number and the document revision. A rebuild is published as a whole: the shell shows the old model until the complete new one is ready. An edit that changes no step, such as the name of a part or a sketch that nothing uses, starts no job.

The results change only when the caller fetches the events or waits, so the numbers of faces and edges never change behind its back. A command that names a face or an edge, such as a sketch on a face or a projected edge, needs the bodies as they are now. It waits at most 100 ms for them (assumed) and is then refused with "The model is still being rebuilt. Try again when that is done."; it is also refused when the body has been replaced since the caller looked. Scripts, the command line and tests wait with one function.

Saving, undoing, switching workspaces and closing need no rebuild. A save writes the document, which is complete at every moment. Closing the app waits for the step in progress, because a thread inside the kernel cannot be ended safely.

**While a sketch is dragged** (as built, #27). Each move of the pointer is one `drag_sketch` command, which is solved at once, so the sketch follows the pointer at every frame. If a step uses the sketch, the command starts a job and the next move stops it before its next step; nothing waits for the pointer to be let go, and no outdated result is shown. The model of the shell does not change meanwhile, and the window answers all the time. Waiting 150 ms for a pause, and rebuilding only when the pointer is let go when a part is heavy, are R-HIST-016 and R-HIST-017, which are not built.

**Rationale.** Dragging produces many edits a second. Only the last one matters, and showing half-finished results would look like a broken model (SRC-15#p42, SRC-15#p45).

**Verification.** A test sends 50 edits in quick succession and looks at the events and the published models. Steps are held by the test, not by a clock, so that slow machines give the same result.

---

### R-HIST-003 — Contain failures and keep the last good model

**Requires:** R-HIST-001

**Requirement.** Each step is in one of five states: built; check (built, but a face or edge was matched by likeness); failed; not built, because an earlier step failed; or suppressed. Any exception from the kernel, and any result that is empty or not a valid closed solid, becomes an error with a code, the measured values and the faces or edges involved. Before giving up, booleans, fillets and shells are tried again with a tolerance of 1e-5 mm and then 1e-4 mm (assumed). A failed step stops its own body only: later steps of that body are marked not built and are not attempted, and other bodies carry on, also those of the same part. A body that uses the failed one keeps its last good shape and is marked as not up to date. The screen keeps the last model that was built to the end, with the banner "Showing the last good model", which names the first failed step, its reason and what to do. A body that never had a shape cannot be shown, so the banner then says only which step needs attention. Everything that reads the body, such as an exporter, is told that it is not up to date and which step failed. A failure never changes the document.

**Rationale.** The sources ask for kernel errors to be caught per step and for the model to stay usable (SRC-15#p57, SRC-15#p61, SRC-16#p14). The "not up to date" flag matters because an old shape on screen must not be exported or milled as if it were the current one. Every exception is caught, also of HackCAD's own code and when memory runs out. A crash inside the kernel that raises none, such as a wild pointer or a full stack, ends the app and is handled by replaying the command log after a restart (F-APP-2).

**Verification.** Faults are injected at each step; states, display shape and document are checked.

---

### R-HIST-004 — Name faces and edges by how they were made

**Requires:** R-HIST-001

**Requirement.** Each face is named after its origin: the step that made it, the sketch line or other element it came from, and its role in that step. `extrude-7/line-3/side` is the side face that step extrude-7 drew from line-3. Names use only IDs that are unique in the document and never reused; renaming a step or moving it in the history does not change them. Kernel numbers, memory order and coordinates never appear in a name.

An edge is named by the faces on both sides of it, and a corner by the faces that meet there. A face that is only trimmed, extended or moved keeps its name. When a cut divides a face, all pieces keep the name and are told apart by their neighbours. When two faces become one, the result answers to both names. Copies made by a pattern or a mirror carry the copying step and the position in front of the original name. If two elements still have the same name, they get a number and are marked weak; a weak name is never trusted by itself (R-HIST-005). The number follows the places of the elements, the lowest first, because the order of the kernel would differ between systems.

An element made from another one, as the round along an edge, has the name of that edge as the reference stores it: `fillet-2/(extrude-1/line-3/side+extrude-1/region(…)/end)/round`. Names of names would double with every step, so a list of more than 256 characters is replaced by its checksum. An edge where a round face meets itself has no name, since nobody can choose it.

Roles per step type:

| Step | Made from | Roles |
|---|---|---|
| Extrude, push-pull | sketch curve; region (sorted IDs of its outline when it was chosen) | side; start, end |
| Revolve | sketch curve; region | side; start, end (under 360°) |
| Sweep, edge profile | profile curve and path segment | side; start, end |
| Loft | pair of profile curves | side; start, end |
| Fillet, chamfer | name of the edge; name of the corner | round or bevel; corner |
| Shell | name of the outer face | inner, rim; liner-outer, liner-inner, rib |
| Draft | — | faces keep their names |
| Hole | hole position ID | bore, head, bottom, cone |
| Thread, modelled | hole or face name | flank, crest, root |
| Split | name of the plane or face | cut; pin, dovetail or boss with number |
| Combine | — | faces keep their names |
| Text and artwork | outline ID | side, top |
| Library footprint | insert ID and element ID in the library part | as in the library part |

The document stores the version of this scheme. If the scheme changes, old names are migrated when the file is opened.

**Rationale.** Open CASCADE builds a new shape on every rebuild and numbers its faces in the order of an internal traversal, so a stored number points at another face after an edit. This is the known weakness of FreeCAD, and experience there shows two further traps that the clauses address: step types that return no names at all (C9), and names that depend on the order in which the kernel reports pieces (C3). Readable names make failures in the corpus easy to diagnose. The sources give the path form and ask for it from the first day (SRC-15#p45, SRC-15#p61).

**Verification.** For each step type a small part is built, an earlier value is changed, and the names are compared. The same names must come out on macOS, Linux and Windows.

---

### R-HIST-005 — Find each reference again after a rebuild, or say that it is a guess

**Requires:** R-HIST-004

**Requirement.** Before a step is built, each of its references gets one of three results.

**Found.** Exactly one element has the stored name. If a cut has divided the element, a step that takes several edges or faces, such as a fillet, uses all the pieces, and a sketch that only needs a plane uses the common plane of the pieces. The member sees nothing. When someone chose one of several pieces, the piece with the same neighbours is taken. If only another piece is left, it has the right name and is still the wrong one, so it is compared like a new one.

**Likely.** The name no longer exists, or it is weak or ambiguous. HackCAD then compares a stored description of the element (its fingerprint) with every element of the same kind and shape type in the same body. The score has four parts:

| Part | Weight | Value from 0 to 1 |
|---|---|---|
| Neighbours | 0.40 | names shared by both neighbour lists ÷ names in either list; for an edge the list is its two faces and the faces at its ends |
| Direction | 0.25 | cosine of the angle between normals, axes or tangents, at least 0; 1 for shapes without a direction |
| Position | 0.25 | 1 − distance between centres ÷ (0.25 × stored diagonal of the body), at least 0 |
| Size | 0.10 | smaller ÷ larger area or length; 1 for corners |

The best element is used if it scores at least 0.80 and is at least 0.10 ahead of the next. The step is then built and marked "check". A sketch does not move to the guess: it can stay where it was, so it does until a person accepts the match, and so does a shape that follows an edge.

**Lost.** Nothing scores high enough, or two elements are too similar to choose between. The step is not built (R-HIST-006). Up to three candidates with a score of at least 0.40 are kept for the repair card. If the step that made the element is suppressed or not built itself, the result is lost at once and that step is named, because switching it on is the right repair.

A guess is never written into the stored reference. It is made again on every rebuild from the last certain description, so guesses cannot build on guesses and drift away. If the original element returns, for example after an undo, the reference is found again and the mark disappears. Files from before fingerprints hold only names; the fingerprints are added while the names are found, and without one there is nothing to compare. The weights and limits are assumed; they are constants in one place and are tuned against the corpus (R-HIST-007).

**Rationale.** Names alone fail when a member deletes a line and draws it again: the new line has a new ID although the part looks the same. Likeness handles that case, but a wrong silent guess is worse than a failure, because it shows up only in the finished part. Hence the high limit, the lead over the second best, and the mark (SRC-15#p45, SRC-15#p61).

**Verification.** Small parts are built so that each result occurs, with scores worked out by hand.

---

### R-HIST-006 — Repair a lost or likely reference

**Requires:** R-HIST-003, R-HIST-005

**Requirement.** A step that misses a face, edge or corner is not built, not even partly: rounding seven of eight edges without a word would be a silent change. The card on the step lists each missing item in words, for example "Edge between Top face and Side 3 · was made by Extrude 1", and highlights the closest match. There is one exception. A sketch whose face has gone is kept on its last known plane with everything in it, is marked "check", and the steps built on it still work, so nothing the member drew is at risk. The same holds when a file is opened by another version that does not find the face: the stored description says where the sketch lay.

The member can use the closest match, pick another element, or remove the item from a step that takes several. For a likely match the member can confirm it or pick another. While picking, the viewport shows the part as it is just before the failed step, since only those elements can be used, and it accepts only the kind that is needed. If nothing similar exists, the card says so and asks for a click.

A repair stores the new name and description, rebuilds from that step, and is one undo step. Deleting a step that others use is allowed after HackCAD has named those steps; their references then become likely or lost like any other. Lost and likely references are saved with the project and look the same after reopening.

**As built** (#28). The card DLG-MODEL-01 is a card at the lower left of the 3D view, opened by Fix in the strip above the view, by the count in the status bar or by the command search. It has Use this one (or Looks right), Pick another, Keep its shape for a projected shape, Edit and Suppress, which are disabled with the reason while no panel or no switch exists, and Undo. All of it works with the keyboard. Not built yet: C1 and C4 for modelling steps, which have no references in a document before #40; C5 does not check that a picked part exists before the step; C7, since no command of the window deletes a step (#32); C9 shows the whole model while picking, not the part before the step (#32).

**Rationale.** The sources ask for a repair that re-picks a lost reference with the closest match highlighted (SRC-16#p14, SRC-15#p61) and for a sketch that is flagged, not deleted, when its face disappears (SRC-15#p45). Keeping the sketch usable on its last plane follows from that and is marked, never silent.

**Verification.** A part is broken on purpose and repaired in each way; the file is saved and reopened in the broken state.
- TC-7 (Qt Test): The card shows the candidates and changes nothing.

---

### R-HIST-007 — Test naming on a corpus of real models

**Requires:** R-HIST-005

**Requirement.** The corpus is a set of models with edits and expected results. A model is a short piece of code that makes its steps from a few sizes; the corpus builds it up to each of its steps, as far as the current stage can, and counts each of these as one model. Code is used rather than files because most step types have no command yet. For each model there is a list of edits, such as "grid = 50", and for each reference the place where its face or edge must be afterwards, written as geometry ("the flat face at Z = 21"), so that the test does not trust the names it checks.

After each edit every reference is right, marked as a guess, lost, or wrong. A wrong one was found with certainty but lies elsewhere. A single wrong reference fails the build. So does a share of less than 95% of edits that rebuild without a failed step. A report shows the results per step type and what has changed since the last accepted run. The corpus runs on all three systems with every change to the core, every fixed naming fault adds its model, and it has at least 200 models by release 1.0. Each step type is covered by a resize, a divided face, a merged face, a line drawn again, a reorder and a suppressed step.

**Rationale.** The 95% target and the 200 models come from the sources (SRC-15#p3, SRC-15#p58), and the plan asks for the corpus from the first modelling stage and for fixes before new features (SRC-29#p7, SRC-29#p9). Zero silent errors is stricter than the sources and follows from the promise never to guess silently.

**Verification.** The harness is tested with a resolver that is wrong on purpose.

---

### R-HIST-008 — Show the history and roll it back

**Requires:** R-HIST-002, R-HIST-003

**Requirement.** The History bar lists the steps of the active part in build order with icon, name and key value ("Fillet 2 · r_top = 12"). New steps are numbered per tool, with the next number never used in that part, so "Fillet 2" never means two different steps; the member can rename them. A click rolls the history back to a step, a double-click edits it, and Roll to end returns. A double-click leaves the bar where it was, although its first click rolls back; a step behind the bar is rolled to, so that it can be opened. An opened step takes what is typed in its first field at once. The position of the rollback bar belongs to the part, is saved with it, and can be undone. Only the steps before the bar are built, and normally they come from the cache. A step made while rolled back is inserted at the bar, and later steps follow it when the history is rolled forward. A sketch that is not fully defined, and the first step built on it, carry a blue dot; they work normally. With the keyboard, Left and Right move between steps, Enter edits and Space suppresses.

**Rationale.** This is the timeline members know from Fusion (SRC-15#p17, SRC-28#p4). Numbers that are never reused keep error messages unambiguous.

**Verification.** A scripted session in the app and unit tests of the commands.

---

### R-HIST-009 — Reorder and suppress steps

**Requires:** R-HIST-008, R-HIST-005

**Requirement.** HackCAD knows for every step which earlier steps it depends on, because it used their sketch, plane, faces, edges or bodies. A step can be dragged to any place that respects this. A place that does not is shown in red, and the hint bar says why: "Fillet 2 needs an edge made by Extrude 1". Suppressing a step switches it off without losing anything; steps that depend on it then fail with the reason "Extrude 1 is suppressed" until it is switched on again. Several selected steps are moved or suppressed together. Each action is one undo step. Suppressed steps are grey and struck through, and hovering a step marks those that depend on it.

**Rationale.** Members experiment by switching steps off, which is also the fallback when a step cannot be repaired (SRC-16#p14). Refusing an impossible order with its reason is friendlier than a row of red steps.

**Verification.** All pairs of a small part are tried against the known dependencies.

---

### R-HIST-010 — Explain a failed step and offer fixes that work

**Requires:** R-HIST-003, R-HIST-006

**Requirement.** A click on a red step opens a card that says what failed and why in two short sentences with real numbers: "Fillet 2 could not be built. The radius 5 mm is larger than the 3 mm wall beside this edge." The first button is a fix. When a single size is too large, HackCAD looks in the background for the largest one that works, with at most 8 trials in 2 s (assumed). It rounds that value down to what the project displays, builds the step with it once, and only then offers "Try 1.5 mm". If the search ends without a value, that button is left out. For a fillet that works at no size it offers a chamfer. Edit, Suppress and Undo last change always follow. What the kernel said stands under Details; an unknown error has a plain general text. The card does not block the window, and it moves on if the fix makes a later step fail.

**Rationale.** Fillets and booleans fail often in this kernel, and members gave up on FreeCAD over messages that explain nothing (SRC-15#p61, SRC-16#p11, SRC-16#p14). A suggestion that then fails itself would destroy trust, so it is always tested first.

**Verification.** A test goes through all error codes; another checks suggested values on a set of failing fillets and shells.

---

### R-HIST-011 — Draw a picture of every step

**Requires:** R-HIST-002, R-HIST-004

**Requirement.** After a rebuild, each step gets a small picture of the part as it was just after that step: 160 × 110 px, seen from the front, right and above. All pictures of a part use one camera, fitted to the finished part, so they can be compared like frames of a film. Faces that the step made or changed are orange. A picture is drawn again only if its step changed, so an edit renews the pictures of that step and the later ones and no others; if the finished part changes size, the camera changes and all are renewed. Drawing waits until no rebuild or preview is running and the new shapes of the steps have been read, so that no picture is made from shapes that are already out of date, and begins with the visible steps; meanwhile the old picture stays with a small spinner. A failed step has a red frame, a triangle and a cross. Steps that are not built are grey with a dashed frame. A small button at the end of the bar shows or hides the pictures; until the member chooses, they are shown in guided mode only. With pictures hidden, the bar shows names and values only. A sketch changes no face, so its picture shows the part as the step before left it, with the sketch drawn over it on its plane: its shapes in the accent colour, its regions lightly filled, and a light rectangle of its plane around them. A sketch on an origin plane before any body is the drawing alone; an empty sketch shows only its plane. While the part has no body yet, the camera fits its sketches.

**Rationale.** The evaluator already holds the shape of every step, so one small render per changed step is enough (SRC-15#p45, SRC-28#p7). The acceptance criterion that earlier pictures are not renewed applies as long as the overall size stays the same.

**Verification.** The renderer counts its pictures; a pixel test looks for orange in the right place.

---

### R-HIST-012 — Enlarge a step and compare it side by side

**Requires:** R-HIST-011, R-HIST-008

**Requirement.** Hovering a step for half a second shows its picture enlarged in the lower-right corner of the viewport; the model does not move. V, or "Split view (V)" on the enlarged picture, opens Split view: the chosen step on the left with its change in orange, and on the right the 3D view itself, which shows the finished part, or the part as rolled back while the history is rolled back. Both can be turned, moved, zoomed, cut and measured. Their cameras move together until "Cameras linked" is clicked. While Split view is open, a click on another step changes the left side only and does not roll the history back. The left side cannot be edited; clicking a face there closes Split view and opens the step that made it through the normal editing banner. V, or "Close split (V)", returns to one view. Nothing in this requirement changes the document.

**Rationale.** Comparing needs both states at once, and there must be only one way to change history (SRC-28#p6, SRC-16#p28). The half second matches the hover time of the tool pictures (SRC-16#p8).

**Verification.** Scripts in the app, with the document revision checked before and after.

---

### R-HIST-013 — Say which step is being edited and offer the way back

**Requires:** R-HIST-008

**Requirement.** While an earlier step is open, an amber banner above the viewport says which one: "Editing step 3 of 9 · Sketch 1". M counts every step of the part, also suppressed ones. The same step has an amber frame in the History bar. Back to latest commits the change, closes the step and goes to the end of the history. If the step cannot be built with its current values, HackCAD first asks whether to keep or discard them (assumed; the sources do not cover this case). The last step needs no banner. All changes made in a step's panel while it is open are undone together; inside an open sketch each action is its own undo step.

**Rationale.** Members lose track of being in the past, which is the main complaint about rolled-back editing (SRC-28#p5). One clear sign and one way out solve it.

**Verification.** A script opens every step of a nine-step part.

---

### R-HIST-014 — List the steps built on an open sketch

**Requires:** R-HIST-013, R-HIST-009, R-HIST-010

**Requirement.** When a sketch that already made something is opened, a strip under the toolbar shows the steps built on it, directly or through other steps, in build order: "Extrude 1 › Fillet 2 › Shell 1". A click on a chip opens that step's panel while the sketch stays open behind it; closing the panel returns to the sketch. If the sketch change makes a step impossible, its chip turns red with a one-line reason such as "wall thicker than the part" and offers Fix. The steps after it turn grey. The sketch change itself is always accepted. A spinner shows which steps are being rebuilt. If there are too many chips, the strip ends in "+3", which opens the full list.

**As built (#34).** A chip finishes the sketch before it opens the step's panel, since one tool works at a time, and opens the sketch again when the panel closes with OK or Cancel; the change made in the panel is its own undo step. A red chip gives its reason beside the chips and in its tooltip, without Fix yet (SCR-MODEL-04 I4). Shell does not exist yet, so the tests use a Pattern and a pocket where the test cases name Shell 1. CR-1 was recorded for #34 but released in specification 0.14.11, the release of #250 (the release of #34 is 0.16.1 and carries no item).

**Rationale.** The path from a sketch to the steps built on it is what members miss most in other tools (SRC-28#p5). Blocking the edit would leave them stuck between two steps that need each other.

**Verification.** A part with a sketch, an extrude, a fillet and a shell is edited until the shell fails.

---

### R-HIST-015 — List the steps that made a face

**Requires:** R-HIST-004, R-HIST-013

**Requirement.** A right-click on a face and Edit lists the steps that made or changed the face, newest first, and then the sketch it came from: "Fillet 2 — r_top", "Extrude 1 — height", "Sketch 1". For a face of a copy, the pattern or mirror is listed before the steps of the original. Hovering an entry highlights its faces; a click opens the step with the editing banner. The list comes from the generator path of the face (R-HIST-004), so a round leads to the edge it replaced and from there to the extrude.

**Rationale.** "That corner is wrong" is how a member thinks. Going from the face to the step avoids a search through the history (SRC-28#p5).

**Verification.** Lists for a round, a trimmed face and a copy.

---

### R-HIST-016 — Show the finished part while its sketch is edited

**Requires:** R-HIST-002, R-HIST-014

**Requirement.** When a sketch is opened that later steps use, the finished part stays on screen. A switch in the banner changes between Result, which is the default each time, and At this step, which shows the part just before the sketch was used. During a drag the sketch follows the pointer at full speed. The solid is rebuilt in the background 150 ms after the pointer stops, and at once when a value is typed or the drag ends. Until the new solid is ready, or if a later step can no longer be built, the last good one stays. The old outline of the faces that changed is drawn dashed until the sketch is finished, so that before and after can be compared.

**Rationale.** Members expect to see what their change does (SRC-28#p7). Separating the sketch from the solid keeps the drag smooth on any part.

**Verification.** A recorded drag in the app, with the number of rebuilds and the frame times.

**As built.** The switch stands in the amber banner, before Back to latest, and only while the open sketch has steps built on it; each opening starts at Result. At this step shows, in place of the bodies of the part, those after the step just before the first step built on the sketch, from the pictures of the history; the rollback and the model stay as they are, and while those pictures are still being read the view keeps the finished part. A drag runs each move at once and leaves its rebuild waiting (`hc_execute_later`); the rebuild is asked for 150 ms after the last move and when the drag ends, and any other change, such as a typed value, rebuilds at once. While a rebuild waits, the views of the core that read the shapes of the bodies answer busy and the pictures of the history are not read. The old outline is made of the edges of the bodies at the opening that are no longer there, compared at a thousandth of a millimetre, cut into dashes in the colour of the edges and drawn through the part; it is hidden with At this step and the bodies switch. The view shows the bodies of the last rebuild that ended, so a running rebuild and a step that fails leave the last good solid, and the Used by chips turn red (R-HIST-014). Until Shell exists, the tests use a pocket cut by a second sketch in its place (TC-1, TC-3), and no frame times are measured (V1): TC-2 checks instead that the sketch shows each move before the next one.

---

### R-HIST-017 — Rebuild on release when a part is heavy

**Requires:** R-HIST-016

**Requirement.** HackCAD measures how long the finished part takes to follow the sketch. If one rebuild takes longer than 1 second, the solid is rebuilt only when the member lets go or types a value, and the hint bar says "Large part: it rebuilds when you let go". The sketch stays as smooth as before. HackCAD returns to rebuilding on a pause when two rebuilds in a row take less than half a second (assumed) or when the sketch is opened again.

**Rationale.** On large models a constant background rebuild helps nobody, and members should know why the picture waits (SRC-28#p8, SRC-29#p10).

**Verification.** A delay is added to one step in a test build; the toaster model is used for the performance check.

**As built.** The time of a rebuild runs from the moment the open sketch asks for it until its bodies are in the view: the rebuild in the core and the fetch of its meshes. Only the rebuilds the sketch asked for count; a typed value or an undo does not change the pace. While on release, the hint bar starts with "Large part: it rebuilds when you let go", before the hint of the shapes, for every member whether or not the hints are on. The test slows a pocket cut by a second sketch with a probe of the core rather than a toaster model.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | audit (#402): a failure without a text shows a general explanation, the kernel's words stand under Details; As built (#393): no picture is drawn from shapes that are out of date while the new ones are being read (V1); TC-3 also starts the second rebuild while the pictures of the first are being drawn, and counts them. Was: after a second change close behind the first, some pictures were drawn twice |
| 0.19.10 | 2026-12-20 | as built (#35): the Result / At this step switch in the banner reads the history pictures; the old outline is the lost edges; drags leave the rebuild waiting in the core; tests use a pocket in place of Shell; on release counts only the sketch's own rebuilds |
| 0.19.8 | 2026-12-19 | audit (#278): test cases backfilled for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11 (tests of #263); A-EVAL-1 as built (Step::after, left_by, preview thread start), A-API-1 hc_wait_rebuild in tests, R-VIEW-002 release attribution |
| 0.17.2 | 2026-12-19 | audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250) |
| 0.16.0 | 2026-12-18 | A sketch step's picture shows its drawing on its plane over the shape of the step before it (C9, TC-5); while the part has no body the camera fits its sketches (C2). Was: a sketch took the picture of the step before it, an empty grey box for a first sketch (developer's bug report, #253) |
| 0.14.11 | 2026-12-18 | as built (#34): a Used by chip finishes the sketch, opens the step's panel and opens the sketch again when it closes (R-HIST-014 C2, SCR-MODEL-04 E5); no Fix on a red chip yet; a step no tool's panel can show is selected and shown (SCR-MODEL-02 I3); the model changes at OK or Back to latest |
| 0.12.0 | 2026-12-17 | The two picture buttons are named for what they show: Hide/Show tool pictures on the toolbar, Hide/Show step pictures on the history bar; a low window hides the step pictures and their button (developer's decision of 2026-12-17, #38) |
| 0.10.38 | 2026-12-17 | as built (#33): step pictures and Split view — the pictures button at the end of the bar, the right pane is the 3D view itself (Part as rolled back), a face click closes the split, hc_fetch_shape_mesh, 128 x 88 in the bar |
| 0.10.15 | 2026-12-16 | as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built |
| 0.10.14 | 2026-12-16 | as built (#28): names, references, their repair and the corpus as they are made; the dialog shows one missing item at a time |
| 0.10.11 | 2026-12-16 | as built (#27): a worker thread rebuilds only what changed and keeps the last good model |
| 0.2.0 | 2026-12-14 | Page created |
| 0.19.10 | 2026-12-20 | as built (#35): the Result / At this step switch in the banner reads the history pictures; the old outline is the lost edges; drags leave the rebuild waiting in the core; tests use a pocket in place of Shell; on release counts only the sketch's own rebuilds |
| 0.19.8 | 2026-12-19 | audit (#278): test cases backfilled for R-FEAT-002 C9, R-HIST-005 C14 C15, R-HIST-006 C11 (tests of #263); A-EVAL-1 as built (Step::after, left_by, preview thread start), A-API-1 hc_wait_rebuild in tests, R-VIEW-002 release attribution |
| 0.17.2 | 2026-12-19 | audit (#258): as built — preview built in A-EVAL-1, A-API-1 (P21), A-REND-1; test cases backfilled for R-HIST-004 C12 and R-SKT-037 C1; release attribution of R-TYPE-015 CR-2 and R-HIST-014 CR-1 (released in 0.14.11 with #250) |
| 0.16.0 | 2026-12-18 | A sketch step's picture shows its drawing on its plane over the shape of the step before it (C9, TC-5); while the part has no body the camera fits its sketches (C2). Was: a sketch took the picture of the step before it, an empty grey box for a first sketch (developer's bug report, #253) |
| 0.14.11 | 2026-12-18 | as built (#34): a Used by chip finishes the sketch, opens the step's panel and opens the sketch again when it closes (R-HIST-014 C2, SCR-MODEL-04 E5); no Fix on a red chip yet; a step no tool's panel can show is selected and shown (SCR-MODEL-02 I3); the model changes at OK or Back to latest |
| 0.12.0 | 2026-12-17 | The two picture buttons are named for what they show: Hide/Show tool pictures on the toolbar, Hide/Show step pictures on the history bar; a low window hides the step pictures and their button (developer's decision of 2026-12-17, #38) |
| 0.10.38 | 2026-12-17 | as built (#33): step pictures and Split view — the pictures button at the end of the bar, the right pane is the 3D view itself (Part as rolled back), a face click closes the split, hc_fetch_shape_mesh, 128 x 88 in the bar |
| 0.10.15 | 2026-12-16 | as built (#178): audit of the specification against the code at cdc21fa8; clauses, tests and prose of the card, naming, rebuild, dimension, files and shell as built |
| 0.10.14 | 2026-12-16 | as built (#28): names, references, their repair and the corpus as they are made; the dialog shows one missing item at a time |
| 0.10.11 | 2026-12-16 | as built (#27): a worker thread rebuilds only what changed and keeps the last good model |
| 0.2.0 | 2026-12-14 | Page created |

---
title: "Requirements: Component library"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.LIB
---

# Requirements: Component library

### R-LIB-001 — Store library parts as data only

**Requirement.** A library part is a normal parametric part in a file, with five additions: which settings a user may change, a table of named sizes (M3 × 8), named connectors for snapping, the footprint it cuts into its neighbour, and information such as shelf, tags, owner, licence and the source of its dimensions. The file contains data only. Nothing in it is ever run, links are not followed, and anything HackCAD does not know makes it refuse the file with the reason. Files over 20 MB, 2,000 steps or 10,000 sizes are refused too (assumed limits). A part without a source says "Source not stated". A project keeps a copy of each library part it uses, with its version, so it opens without the library. In CI every size of every built-in part is built, and a part without a source fails the build.

**Rationale.** One mechanism for built-in parts, gears and members' own parts keeps the library simple (SRC-15#p48, SRC-15#p50). Files from a shared folder must be safe to open (SRC-15#p58).

**Verification.** The shipped parts and faulty files.

**A bad file costs only itself.** A refused file is named with its reason and the rest of the library loads as usual (C8); the member never loses the shelf because of one file.

---

### R-LIB-002 — Find parts in the Library rail

**Requires:** R-LIB-001

**Requirement.** The Library rail shows first the shelves that suit the project type and the tool sets that are on; all others are one click away. Search always covers every shelf: name, sizes, tags and standard, whatever the case, spaces or hyphens ("nema17" finds "NEMA 17"). Every typed word must match. Parts with that exact name come first, then those that begin with it, and parts from the visible shelves before others. Results appear as fast as one types (within 50 ms for 5,000 parts; assumed). Each has a picture, its name and its shelf. The details list sizes and settings, name the source of the dimensions and remind the member to check the maker's datasheet. An empty result offers importing a STEP file or a reference box. The built-in library needs no network.

**Rationale.** A shelf that hides parts of other project types must never mean that a motor cannot be found (SRC-16#p14, SRC-15#p51).

**Verification.** Searches in all project types and a timed test.

---

### R-LIB-003 — Ship a starter set for 3D printing

**Requires:** R-LIB-001

**Requirement.** The first built-in set serves 3D printing: cap screws with socket, button and flat heads from M2 to M8 and #4 to 1/4 in, nuts, lock nuts and washers to match, standoffs, heat-set inserts, a 6 × 2 mm magnet and a 608 bearing. Each has connectors for its axis and its seating face, and knows the hole it needs: a screw its clearance hole and head seat, a nut its pocket, an insert its bore. Later stages add their own shelves.

**Rationale.** These parts occur in nearly every printed project and in the first tutorials (SRC-15#p50, SRC-25#p12). Magnet and bearing are needed there and are therefore part of the set.

**Verification.** A table of nominal values from the standards, kept beside the tests.

---

### R-LIB-004 — Insert a part as Reference, Part or Footprint

**Requires:** R-LIB-001

**Requirement.** A library part comes into the project in one of three ways:

| Mode | For | Parts list | Exports |
|---|---|---|---|
| Reference | designing around it | no | no |
| Part | a part of the project | yes | yes, unless it is bought |
| Footprint | a real part that also cuts its holes into what it sits on | yes | only the holes in the host |

The member picks a size, types settings (a length can be `rail_len`), and chooses the mode; the suggestion comes from the part, otherwise it is Footprint for parts that have one. One line explains the mode. It can be changed later; the cut and the entries in the lists follow. Locked settings cannot be changed. Each insertion is one undo step.

**Rationale.** The three modes and their effect on lists and exports are fixed by SRC-15#p51. Members often wondered why a part was missing from the parts list, so the choice is explained where it is made.

**Verification.** Lists and exports for the three modes.

---

### R-LIB-005 — Snap a dragged part into place and propose how it joins

**Requires:** R-LIB-004

**Requirement.** A dragged part looks for partners: its named connectors are compared with holes, axes, flat faces and the connectors of other parts near the pointer (24 px; assumed). Matching several holes at once counts more than one, equal size and spacing more than mere closeness. The part jumps to the best match, and both sides light up in one colour. After the drop, a chip proposes the joint: "Fixed: flange on this face, shaft in this hole". Enter accepts, Tab shows the next option, Esc leaves the part where it is, not joined, and a second Esc removes it. An accepted part follows its host when that changes. Everything also works with typed coordinates and the keyboard. At this stage the joint always fastens; moving joints come with F-ASM-2.

**Rationale.** Members should be able to drop a motor near its place and be done (SRC-15#p37, SRC-16#p15).

**Verification.** Scripted drags.

---

### R-LIB-006 — Cut a part's footprint into its host

**Requires:** R-LIB-005, R-FEAT-016

**Requirement.** When a part inserted as Footprint is joined, its holes, pockets or slots are cut into the body it sits on. They form one step in that body's history, named after the part. Holes that are already there in the right size are not cut again. If the part is moved, changed to another size or deleted, the cut follows. The gaps come from the fits named in the footprint and the member's printer or machine. Only the touched body is cut unless others are ticked. Cuts that miss the material are reported ("Two holes miss the part") and the part stays.

T-track is part of the library from this stage: its footprint is a slot as wide and deep as the track. Dimensions go to the centre line of the slot, which is how woodworkers measure it.

**Rationale.** One action replaces drawing a bore and four holes, and moving a motor no longer means moving five things (SRC-15#p25, SRC-20#p7, SRC-23#p10).

**Verification.** Cuts for a motor, a T-track and a magnet.

---

### R-LIB-007 — Keep built-in, space and own libraries side by side

**Requires:** R-LIB-001, R-LIB-002

**Requirement.** Parts come from three places: the built-in library, which nobody can change; the space's library, a folder on the shared network drive; and the member's own. Chips show and filter the origin. The network folder is read in the background; if it does not answer within 5 seconds (assumed), HackCAD goes on without it, shows the last known list as offline, and offers Retry. Projects keep working, because they hold copies of the parts they use. If a part on the shelf gets a new version, projects do not change by themselves; the member is offered the update. One faulty file does not hide the others. Files are written so that nobody can read a half-finished one.

**Rationale.** The space needs no server and no accounts, only a folder (SRC-15#p51). Network drives fail, and a class must not stop because of it.

**Verification.** A folder that disappears, answers slowly, and is written by two computers.

---

### R-LIB-008 — Approve parts for the space library

**Requires:** R-LIB-007

**Requirement.** A part published to the space library is on the shelf for everyone at once, unless the space asks for approval. Then it first waits in a folder for requests. Only its owner and the admin see it. The admin opens it, tries its settings, compares it with the earlier version, and approves it or returns it with a reason. Approved parts appear on the shelf for everyone. A part that does not build on the admin's computer cannot be approved. Who is an admin is decided by the network drive: whoever may write to the folder of approved parts. Approval is off until an admin turns it on in Settings, for the whole space; a choice that a space already stored stays. Parts that wait when it is switched off again stay requests. A replaced version is kept.

**Rationale.** The sources differ here: the tutorial shows the part on the shelf at once (SRC-25#p17), the UX design has the admin approve it (SRC-16#p15). The space library is expected to be an open network share, and a makerspace has nobody to approve parts, so the shelf at once is the default (SRC-45). Approval serves those who need the control, for example a business. Using folder permissions avoids accounts and passwords in HackCAD (assumed).

**Verification.** Two accounts with different folder rights.

**As built.** The folders for requests and earlier versions are plain folders of the drive: whoever can read the drive can read them. HackCAD shows a request only to its owner and the admin; it does not hide the files. The owner of a request is the name of the computer account that sent it.

---

### R-LIB-009 — Publish a part with open and locked settings

**Requires:** R-LIB-007, R-LIB-004

**Requirement.** The dialog lists the parameters of the part. Ticked ones can be changed by others, with limits if wanted; the rest are locked. Named sizes are built in the background, and publishing waits until all of them work. Points to snap to, the cut into a neighbour, the source of the dimensions and a picture can be added. The published file holds the part and what it depends on, nothing else from the project. It carries owner, date and version; publishing again gives the next version. A name used by another owner on that shelf is refused. A member who inserts the part can change the open settings within their limits and nothing else. If the space library cannot be written, the part can go to My library.

**Rationale.** The bin stays compatible with every baseplate only if its grid cannot be changed (SRC-25#p17, SRC-15#p29). Building all sizes first keeps broken parts off the shelf.

**Verification.** The tutorial's bin with two members.

---

### R-LIB-010 — Show the owner, take suggestions, and ship the Gridfinity sizes

**Requires:** R-LIB-008, R-LIB-009

**Requirement.** Every shared part names its owner. Others can send a suggestion: a text and, if they like, a changed copy. It is kept beside the part, which itself does not change. The owner sees the number of open suggestions, takes one over as the start of a new version, or closes it with a reply.

HackCAD also has ready-made parameter sets. The first, Gridfinity, contains grid = 42 mm, unit_h = 7 mm, r_cell = 4 mm and base_h = 5 mm. Adding it never overwrites a parameter that already exists.

**Rationale.** Shared parts get better only if a remark reaches the right person without breaking the part for others (SRC-18#p40, UF-72). The Gridfinity numbers are always the same, and typing them invites errors (SRC-15#p29).

**Verification.** Two members and the parameter set.

---

### R-LIB-011 — Publish a project as a sample and start from it

**Requires:** R-LIB-008

**Requirement.** A saved project can be published as a sample with a title, a description and a picture. Motion study, print plates and pin map go along if ticked. Linked files are copied in; the undo list and folder names of the member are not. Samples for the space go through the same approval as parts. The start screen shows the samples with a filter by project type. "Start from this" opens a new project without a file name; saving asks for a place, and the sample never changes. Without the network the built-in samples remain.

**Rationale.** A whole project teaches more than a single part, as the flying toaster shows (SRC-24#p25). File paths may contain a member's name and do not belong in a shared file.

**Verification.** A round trip through the gallery.

---

### R-LIB-012 — Insert the space's machines with their travel

**Requires:** R-LIB-004

**Requirement.** The machines in the space's profile can be inserted as references, for example to build a stand for one. Such a body shows the outside of the machine, its feet, and a dashed see-through box for the space in which its moving parts travel. HackCAD names the parts of the project that reach into that box. A machine can only be a reference, so it never gets into parts lists or exports. The Shapeoko 3 XL is the first one, with its source named; its outside size and bed are the maker's, its travel is that of the machine data (R-CAM-004), and its feet, the height of its bed and the place of the travel above it are estimates, which its source says.

As built (#65), a machine is a part of the library with the machine data of M-LIB-1 F13, on the shelf Machines; the space's profile has no machines yet, so the shelf offers those of the library only. The bodies that reach into the travel box are named in the view and in the machine's menu, and the box is then amber.

**Rationale.** A stand that fits the machine at rest can still be hit by the gantry at the end of its travel (SRC-23#p5).

**Verification.** A stand around the machine.

---

### R-LIB-013 — Show the cut while dragging and the mode in the tree

**Requires:** R-LIB-006

**Requirement.** While a part is dragged as a Footprint, the material it would remove is shown as a red see-through ghost that follows the pointer. Nothing is cut until the member accepts. In the tree each inserted part has a chip that says Footprint, Part or Reference. A click on it changes the mode, and each entry says whether the part is in the parts list and in exports.

**Rationale.** Without these, members found holes they did not expect and missed parts they did (UF-06 in SRC-18#p40; SRC-23#p4).

**Verification.** A drag script and the tree.

---

### R-LIB-014 — Fill the Motion and Profiles shelves

**Requires:** R-LIB-006

**Requirement.** This stage adds what moving machines are made of. Profiles: 2020 and 2040 V-slot and the 40 × 80 mm C-beam, in any length from 10 to 3,000 mm (assumed limits). Motion: MGN9 and MGN12 rails, TR8 lead screws and nuts, 8 mm rods and bearings, NEMA 14, 17 and 23 motors, GT2 pulleys, idlers and belt, V-wheel kits with eccentric spacers, and small ball bearings. Parts that are cut to length are tagged cut and come on the cut list; the others are tagged bought. Every part can be snapped at its axes, ends, slots and holes.

**Rationale.** The slider and the CNC machine tutorials are built from these parts (SRC-27#p4, SRC-27#p11, SRC-22#p5). The sources disagree on rails: the slider tags the rail cut, the CNC tutorial says bought. Both are bought as bars and need a saw, so they are tagged cut here; the member can change the tag. Tooth counts beyond the usual 16 and 20 are assumed.

**Verification.** A table of mounting dimensions with its sources.

---

### R-LIB-015 — Repeat an inserted part together with its holes

**Requires:** R-LIB-006, R-FEAT-018, R-FEAT-019

**Requirement.** Repeating or mirroring an inserted part repeats its holes: four wheels give four bolt holes, eight magnets eight pockets. Each copy cuts the body it touches. Changing the count or the spacing changes parts and holes together, and a copy that is switched off has no hole. Every copy counts in the parts list.

**Rationale.** Otherwise the member would have to repeat the part and then its holes, and keep both equal (SRC-27#p11, SRC-25#p12).

**Verification.** The carriage and the bin.

**An unlinked copy (SRC-45).** Switching Keep linked off makes a mirrored part independent of its original. It is still the same bought part in the same place, so its holes and its line in the parts list stay (C5).

**Two lengths are two lines.** Two rails of 300 mm and one of 500 mm are bought and cut as such, so the list has "300 mm, 2" and "500 mm, 1" (C6). What counts is the value: 300 mm, 30 cm and a parameter worth 300 mm are the same rail, and values less than 0.01 mm apart are equal. Which settings separate lines follows from the file of the part: those that its own steps use, directly or through another setting. In the built-in library these are the lengths of profiles, rails, belts and track and the bore of pulleys and idlers. The depth of the holes for its screws shapes only the host. A line also says what was changed, so that two lines of the same size can be told apart (C7).

---

### R-LIB-016 — Router bases by model, or measured by the member

**Requires:** R-LIB-002, R-FEAT-016

**Requirement.** The Router bases shelf lists bases and insert plates by maker and model, with their size, holes, screws, opening and source. The pattern can be used directly in the Hole tool: choose it at Pattern, then click the round edge of the bit opening, or a point. The holes then get the size of the base's screw. If a model is missing, "Measure from my plate" asks for round or rectangular, the size, the thickness and the holes, and a picture to scale shows which measure comes next. Callipers cannot reach the centres of holes, so the distance from outer edge to outer edge of two opposite holes can be typed, and HackCAD subtracts the hole's diameter. A hole outside the plate turns red. The result is kept in My library as a normal part, marked as measured by the member; it is offered in the Hole tool like a listed one.

A base is listed as a plate of the usual size, drilled for that router, because the makers publish the holes and not the outline of the base; the entry says where plate and opening come from. A base cuts its screw holes and an opening into a blank top; an insert plate cuts the recess it lies in, as deep as it is thick, and the opening below it is left to the member. Holes that are seen from the other side, as when drilling from below, are mirrored; a pattern cannot be turned.

**Rationale.** Router bases differ from model to model, and wrong holes ruin a finished table top (SRC-20#p11, SRC-15#p25).

**Verification.** A listed and a measured plate side by side.

---

### R-LIB-017 — Electronics modules with real holes and ports

**Requires:** R-LIB-006

**Requirement.** The Electronics shelf gets the modules used in the tutorials: ESP32 DevKit, TMC2209 and A4988 stepper drivers, a 5 V buck converter, a one-channel relay and an L298N motor driver. Each has its true outline, height, mounting holes and ports, and zones that must stay free, for example around an antenna. The details name the exact board version that was measured and warn that boards with the same name differ between makers. Boards with holes bring standoffs as their footprint; those without, such as many driver modules, a holder for their edges. Mounting plates and the typed-in reference board are F-ELEC-9.

**Rationale.** Cheap modules have no standard, and the 1 or 2 mm between two makers decide whether a case closes (SRC-27#p19). The models behind "buck converter" and "motor driver" (L298N, and a Pololu step-down board) are assumed. The common LM2596 board was left out: no maker's drawing with its holes was found, and the boards sold under that name differ. It can be typed as a reference board after measuring it.

**Verification.** A table of measured boards, and one check with real boards.

---

### R-LIB-018 — The shape of a library part, seen from a side

**Requires:** R-LIB-001, R-SKT-026, R-SKT-052

**Requirement.** For any library part, at any of its sizes, the core gives the outline seen from the top, the front or the side, on request with the edges seen inside it. It comes with rules and sizes, so that it can be moved and turned but not pulled out of shape. Where a sketch of the part itself has the outline, its own rules are used, so a nut gives a real polygon.

**Rationale.** The library already holds the dimensions a maker needs for a pocket or an opening (SRC-44). A bare set of lines would fall apart at the first drag; with its rules in place, the member only says where it goes. Seen from the side, the same part gives the opening for one that stands on edge.

**Verification.** Shapes are compared with the published sizes and with the bodies.

- TC-1 (GoogleTest): A hex nut from the top and the side.
- TC-2 (GoogleTest): A motor with its inner edges.
- TC-3 (GoogleTest): Every built-in part from three sides.

---

### R-LIB-019 — Bring a library part's shape into the open sketch

**Requires:** R-LIB-018, R-LIB-002, R-SKT-039, R-SKT-040, R-SKT-041

**Requirement.** With a sketch open, the details of a library part offer its shape, seen from three sides, in place of inserting it. The member adds it to the sketch as lines that can be edited, or shows it as a reference, and places it with the pointer. Dropping a card on the canvas asks the same two questions. The part itself does not come into the project.

**Rationale.** A pocket for a nut or an opening for a module needs the shape of the part, not the part (SRC-44). The question of copy or reference is the one that sketches already ask, so there is one thing to learn. A copy does not follow the library, because a cutout that changed by itself after a library update would be a surprise.

**Verification.** Both routes are walked in the window.

- TC-1 (Qt Test): A nut pocket from the library rail.
- TC-2 (Qt Test): A card dropped on the sketch, as a reference.
- TC-3 (Qt Test): Turning, mirroring and Esc.

Snapping only chooses where the shape is put down. No rule comes with it, so a nut that was snapped to a point can still be dragged away; a member who wants it to stay there adds a Coincident rule.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#83): bases carry holes and screw, insert plates a recess and an opening; the pattern is offered in projects with the Router bases shelf; a measured plate has the same hole places, not the same hole size; TC-4 checks every entry |
| 0.21.2 | 2026-12-27 | as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process |
| 0.21.1 | 2026-12-25 | A snap places the shape and adds no rule (#354); Offline, the start screen shows the built-in and the member's own samples and no sample of the space, after 5 s at most (SRC-45) (#354); Source: the criterion for footprint cuts (#354) |
| 0.21.0 | 2026-12-25 | as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes; as built (#60): the member's own samples stay while the space is offline, as they are on this computer; publishing goes on beside the window; as built (#58): the local copy keeps the files and pictures are drawn from it; the update is offered in the model tree's menu and is one step of undo; a faulty file is also named on the rail; approval for the space library is off until a space turns it on, in Settings (#341, SRC-45); as built (#66): parts of a length with ends that move, repeated cuts, counts and the process cut; the holes of a rail; the datasheet reminder also for parts cut to length; as built (#65): parts are dragged into the view with a red ghost of the cut, the mode is a chip on the tree row, and a machine is a library part with its travel box; an unlinked mirrored part keeps its holes and its count (#347, SRC-45) |
| 0.20.18 | 2026-12-22 | audit (#320): coverage notes on test cases for modules tested only indirectly; as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions |
| 0.20.11 | 2026-12-21 | as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.21.2 | 2026-12-27 | as built (#74): the process of every body with its chip, menu and filter, which bodies count in which output, and the export by process |
| 0.21.1 | 2026-12-25 | A snap places the shape and adds no rule (#354); Offline, the start screen shows the built-in and the member's own samples and no sample of the space, after 5 s at most (SRC-45) (#354); Source: the criterion for footprint cuts (#354) |
| 0.21.0 | 2026-12-25 | as built (#322): tests for the template list of New sheet, the panel Undo of Print features, title_block, cutting_job and library_parts replace the coverage notes; as built (#60): the member's own samples stay while the space is offline, as they are on this computer; publishing goes on beside the window; as built (#58): the local copy keeps the files and pictures are drawn from it; the update is offered in the model tree's menu and is one step of undo; a faulty file is also named on the rail; approval for the space library is off until a space turns it on, in Settings (#341, SRC-45); as built (#66): parts of a length with ends that move, repeated cuts, counts and the process cut; the holes of a rail; the datasheet reminder also for parts cut to length; as built (#65): parts are dragged into the view with a red ghost of the cut, the mode is a chip on the tree row, and a machine is a library part with its travel box; an unlinked mirrored part keeps its holes and its count (#347, SRC-45) |
| 0.20.18 | 2026-12-22 | audit (#320): coverage notes on test cases for modules tested only indirectly; as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions |
| 0.20.11 | 2026-12-21 | as built (#55): details are a page of the rail with the source as plain text; cards show the middle size; shelves follow the chosen tool set; the file's shelf, origin, connectors, footprint cuts, metadata, format and name as read; the C API; test cases as run (NEMA 17 from a member folder, the insert's footprint, no network watch, the kept template) |
| 0.2.0 | 2026-12-14 | Page created |

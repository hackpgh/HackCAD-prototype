---
title: "Features: Assemblies"
def_version: 0.12.4
status: draft
updated: 2026-12-30
page_id: FEAT.ASM
---

# Features: Assemblies

### F-ASM-1 — Instances and sub-assemblies

**Requires:** F-LIB-2

**Problem.** A scratch-built machine has hundreds of parts, many repeated (SRC-15#p13). Copies that drift apart, or a view that slows down, make large projects impractical.

**Change.** Each placed part is a light reference to one source, so an edit shows everywhere. Groups of parts fold into sub-assemblies that behave as one part.

**What it covers.**

- Parts, library components, boards and linked files are placed in an assembly as instances of one source (AS-1, Must).
- Instances can be grouped into named sub-assemblies that move as one and can be used more than once (MX-5, Must).
- Assemblies of 500 or more parts stay interactive (MX-5, Must).
- Folded sub-assemblies are drawn in simplified form while the member works elsewhere (SRC-22#p16, step 14, Must).

**Done when.**

- Changing a part changes every place it is used, and each place keeps its position (UC-1).
- The gantry is built as one sub-assembly with two side plates from the same part, one turned 180°, and moves as a unit (SRC-22#p16, step 14) (UC-2).
- An assembly of 500 parts can be turned, selected and dragged without noticeable delay (UC-2).
- An assembly cannot be placed inside itself, directly or through another; the attempt is refused with the reason (UC-2).

**F-ASM-1.UC-1 — Use one part in several places**

**Actor:** Member building something with repeated parts.

**Precondition:** A part exists.

**Goal:** Place it several times.

**Outcome:** Every place shows the same part and follows its edits.

**F-ASM-1.UC-2 — Build a large machine in groups**

**Actor:** Member with a machine of many parts.

**Precondition:** The parts exist in the project or the library.

**Goal:** Keep the project manageable.

**Outcome:** Named groups move as one, and the view stays quick.

### F-ASM-2 — Joints

**Requires:** F-ASM-1, F-PRM-1

**Problem.** Members look for joints in the Model workspace and do not find them (SRC-27#p26). Parts inserted with a mount hide what was cut into the body (SRC-24#p26).

**Change.** Joints are suggested from the parts' own shafts, holes and faces. Make it move leads from the part to its joint, and whatever an inserted mount cuts is a visible step.

**What it covers.**

- Joints are fixed (also called fastened), slider, revolute, cylindrical, planar and ball (AS-2, Must).
- Dropping a library part near matching holes, shafts or faces proposes how to seat it, most likely first, always as a fixed joint; the member accepts or cycles, and makes a moving joint with the Joint tool (SRC-15#p10, SRC-16#p15, Must).
- Joints have limits that accept parameters and the part's own values (SRC-27#p12, step 11, Must).
- Parts that touch and have no joint are held by fixed joints added automatically (SRC-23#p15, step 14, Must).
- A part in the Model workspace offers Make it move, which starts a joint for that part (UF-17, Should).
- A part inserted with its mount shows the mount as its own step in the history, which can be edited or turned off (UF-77, Should).

**Done when.**

- The carriage slides along the rail, stops at 0 and at 500 mm with travel = 500, and stops at 700 mm after travel is changed to 700 (SRC-27#p12, step 11) (UC-1).
- A NEMA 17 dropped on a bracket is proposed with its shaft on the hole axis and its flange on the face; accepting it joins the motor with a fixed joint, and the next suggestion turns it by 90° (SRC-16#p15) (UC-2).
- Each drawer slides from 0 to its slide's travel of 22 in, and the second and third drawers copy the first one's joint (SRC-23#p15, step 14) (UC-1).
- Joints that contradict each other are reported by name, and no part jumps to a wrong place (UC-1).
- The motor mount appears as its own step; turning it off closes the shaft hole and removes the clip while the motor stays (SRC-24#p13, step 12) (UC-3).

**F-ASM-2.UC-1 — Make a part move**

**Actor:** Member with a part that should slide or turn.

**Precondition:** Both parts are in the assembly.

**Goal:** Allow one movement within limits.

**Outcome:** The part moves only as intended and stops at its limits.

**F-ASM-2.UC-2 — Insert a component and join it**

**Actor:** Member adding a bought part.

**Precondition:** The library has the part; the host has matching holes or faces.

**Goal:** Seat the part without entering numbers.

**Outcome:** The part is joined where it belongs, with any missing holes cut if the member chose that.

**F-ASM-2.UC-3 — Review what a mount cut**

**Actor:** Member who inserted a motor with its mount.

**Precondition:** The mount was made with the part.

**Goal:** See and change the holes and clip.

**Outcome:** The mount can be edited or turned off by itself.

### F-ASM-3 — Explode, interference, BOM by process and printed BOM

**Requires:** F-ASM-2, F-FAB-1

**Problem.** Parts that collide are often found after printing or cutting. A mixed project has parts from the printer, the saw, the mill and a shop, and members need one list (SRC-19#p26).

**Change.** An exploded view shows the order of assembly, an interference check finds clashes and tight gaps, and one printed page lists everything to make, cut and buy.

**What it covers.**

- The assembly can be spread apart along its joints to show the build order (SRC-18#p28, Should).
- Overlapping parts are listed and shown, with overlaps intended by a press fit listed apart (AS-3, Should).
- The bill of materials groups parts by how they are obtained, with cut lengths and cable lengths, and prints on one page with the cut list (AS-3, Should; SRC-27#p24, step 23).
- The model tree can be filtered by process (UF-66, Could).

**Done when.**

- The handheld's nine bodies are checked, 0 collisions are reported, and the tightest gap is given as 0.2 mm (SRC-19#p22, step 19) (UC-1).
- With every drawer open and the mill's travel envelope shown, the check reports no overlaps and the pod's 1.4 in distance from the envelope (SRC-23#p16, step 15) (UC-1).
- The camera slider's list fits one page, grouped as print, cut and buy, with the 600 mm rail on the cut list (SRC-27#p24, step 23) (UC-2).
- Reference parts never appear in the list (UC-2).
- Filtering the tree to bought parts hides the rest without changing the model (UC-3).

**F-ASM-3.UC-1 — Check that everything fits**

**Actor:** Member about to make parts.

**Precondition:** The assembly has two or more bodies.

**Goal:** Find clashes first.

**Outcome:** Overlaps and the tightest gap are known, including at full travel.

**F-ASM-3.UC-2 — Print what to make and buy**

**Actor:** Member ready to build.

**Precondition:** Parts have a process.

**Goal:** Get one page to work from.

**Outcome:** A page groups parts by process with quantities and lengths.

**F-ASM-3.UC-3 — See only one kind of part**

**Actor:** Member in a long model tree.

**Precondition:** Parts have different processes.

**Goal:** Find, say, the bought parts.

**Outcome:** The tree shows only the chosen processes.

### F-ASM-4 — Part positioning constraints

**Requires:** F-ASM-1, F-SKT-3

**Problem.** Sketches can be constrained, but parts could only be dropped and dragged (SRC-28#p19). A screen must stay in line with its opening while other parts are rearranged.

**Change.** Whole parts take the same constraints as sketches. Three visible states tell the member, and later the automatic layout, what is fixed and what may still move.

**What it covers.**

- Parts can be centred on, concentric with, at a distance from, aligned with, equally spaced, symmetric, at an angle to, or locked (UF-105, Must).
- Every part is Placed, Partly placed or Free, and the state is always visible and counted (UF-105, Must).
- A contradiction is explained in the same words as in a sketch, and nothing moves (SRC-28#p19, Must).

**Done when.**

- Centring the display on the case's screen opening keeps it centred after the opening moves (SRC-28#p19) (UC-1).
- Four buttons given equal spacing follow one spacing value (SRC-28#p19) (UC-1).
- A layout with six placed and two free parts reads "6 placed · 2 free", and the free parts are told apart without relying on colour (SRC-28#p19) (UC-2).
- A partly placed part can be dragged only in the directions it is still free to move (UC-2).
- Adding a distance that contradicts an existing one is refused with both named, and no part moves (UC-1).

**F-ASM-4.UC-1 — Line a part up with the case**

**Actor:** Member placing a screen or buttons.

**Precondition:** The part and the case exist.

**Goal:** Keep the part in line with an opening.

**Outcome:** The part stays aligned when the case changes.

**F-ASM-4.UC-2 — See what is still free**

**Actor:** Member part way through a layout.

**Precondition:** Some parts are constrained.

**Goal:** Know what can still move.

**Outcome:** Each part's state and the totals are visible.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.4 | 2026-12-30 | #402 audit: a suggested joint is always a fixed joint; other types are chosen with the Joint tool |
| 0.12.1 | 2026-12-25 | N1: the filter of C4 is the one of F-FAB-1.C4 (#354); AC3 measurable: frame rate and drag response of a 500-part assembly (#354) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.12.1 | 2026-12-25 | N1: the filter of C4 is the one of F-FAB-1.C4 (#354); AC3 measurable: frame rate and drag response of a 500-part assembly (#354) |
| 0.2.0 | 2026-12-14 | Page created |

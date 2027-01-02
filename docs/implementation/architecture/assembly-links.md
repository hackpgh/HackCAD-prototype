---
title: Links and motors
---

# Links and motors

How one joint of an assembly moves another, and how a motor or a hand drives a joint, as the code is built (#108). It implements R-MOT-001 and
R-MOT-002 on the screen SCR-MOTION-02, on the joints that [Joints of the assembly](assembly-joints.md) describes.

## What a member can do

- **Links** in the toolbar of Assembly offers Gear pair, Belt between two joints, Lead screw and Rack and pinion for joints that are there; **Belt drive** opens a [panel of its own](belts.md). The panel asks for the joint
  that drives, the one that is driven and the sizes, and says the ratio. OK adds the link; the panel stays open to try it.

| Link | From | To | One turn of the driver |
|---|---|---|---|
| Gear pair | a turn | a turn, the other way round | driver teeth / driven teeth, in turns |
| Belt drive | a turn | a turn the same way, or a slide | teeth / driven teeth, in turns, or teeth x belt pitch |
| Lead screw | a turn | a slide; also the turn and travel of one cylindrical joint | travel per turn: pitch x starts |
| Rack and pinion | a turn | a slide | pi x module x teeth |

- **Sizes come from the parts** where these state them (parameters called teeth, pitch, starts or lead, and module), and follow them. A typed number stays; "Use the part's" follows the part again.
- **Either side moves the other**, in any chain of links, also in loops of parts and inside a sub-assembly. When one of them reaches its limit, all of them stop.
- **Reverse direction** turns the driven side the other way. A change of sizes or direction moves nothing; the link counts on from where the parts stand.
- **Drive together** adds more joints that drive, such as the second screw of a gantry.
- **For the firmware** says the steps per mm or per degree, from the steps per turn of the motor (200) and the microstepping (16).
- **Motor** in the same menu, or **Drive joint** in the menu of a joint in the list, drives any joint that turns or slides. It can be turned with the Turn handle, set to a typed value, or
  given a motor with a speed and **Run**. The speed is the one that the part states, otherwise 60 rpm or 10 mm/s. Stop, Esc or a limit ends a run where it stands, and Undo takes the whole run back.
  Opening the Joint panel or the [exploded view and the check](assembly-explode.md) ends a run without keeping it: the parts go back to where they stood.

## How the parts fit together

```mermaid
flowchart TD
  panel["LinkPanel, DriveBox<br/><small>joints, sizes, handle</small>"] --> mode["LinkMode"]
  mode -->|"link_preview while a new link is chosen"| views["link_views"]
  mode -->|"add_link, edit_link, add_drive"| commands["link_commands"]
  mode --> drive["JointDrive<br/><small>handle and running motor</small>"]
  drive -->|"drive_preview, beside the window"| views
  drive -->|"drive_joint when it ends"| commands
  views --> links["motion_links<br/><small>which movements go together</small>"]
  commands --> links
  links -->|"a ratio between two movements"| solver["solver, solver_ratios"]
```

| File | What it does |
|---|---|
| `src/core/assembly/motion_link.h` | What the project keeps of a link and of a motor, and the ratio of the sizes |
| `src/core/assembly/motion_links.h` | Links at work: what the solver gets, what the parts state, what contradicts, what is incomplete |
| `src/core/assembly/link_commands.h`, `link_views.h` | The commands and the views, listed in [Document](document.md) |
| `src/core/assembly/solver_ratios.cpp` | Free movements that go together, in the equations of the solver and in how far a drive gets |
| `src/shell/link_panel.h`, `drive_box.h`, `link_mode.h` | The panel, its part Drive, and what they do to the project |
| `src/shell/joint_drive.h` | Brings a joint to one value after another in the view, by hand or as its motor does |
| `src/shell/assembly_links.h` | The view `links` as the window reads it; `LinkList::addedSince()` finds the link that a command has made (#463) |

## How a link is held

A link is not a joint: it holds no part in place. It is one more equation between two free movements, *driven = ratio x driver + offset*, solved together with
the equations of the loops. All that goes with a movement by ratios, on both sides, is found first; a value is then brought to the first limit of any of them.

- **Turns are counted, not wrapped.** The value of a joint goes on at 360°, so the driven side never jumps back. After a million turns the ratio was still exact within 0.00036°.
- **The direction** of each link is found once, when it is made, from how the two axes point where the parts stand. It is kept, so it cannot change by itself during a movement. A screw is taken as right-handed.
- **The offset** is what makes a link begin where the parts stand. It is worked out anew when sizes, direction or joints change.
- **A link that contradicts others is refused** and names the one in the way: "This joint is already driven by Belt drive." A loop of links is accepted when its ratios agree.
- **Incomplete links stay.** When a joint is deleted, or the joints come to lie in different sub-assemblies, the link moves nothing and the panel offers Repair. When no joint is left, the link goes too.
- **A model that has changed** can put parts together so that a link no longer fits. The link then takes hold anew, rather than holding up the change.

Links and motors are kept in the project in two lists, `links` and `drives`. Sizes are numbers and not formulas; a formula belongs into the parameter of the part.

**A running motor has a clock of its own.** `JointDrive::advance()` is told how much time has passed, by a timer in the window and by the test itself in a test. The position depends on nothing else. The core works out
each picture beside the window, from the one before. When it is slower than the screen, pictures are left out, and the speed stays right.

## Measured

500 placed parts, of them 200 joints in one chain of belts, one end dragged: 1.3 to 1.4 ms for a step at best on an Apple M5 Pro with macOS 27.3, RelWithDebInfo, beside other builds
(`Links.AreFastWithFiveHundredParts`; the limit of the test is 16 ms). The time in the window with links, other computers, Windows and Linux were not measured. There is no chance, no clock and no order by hash in the solver, but
the same results were tested on one computer only.

## Limits

- [Printed gears](gears.md) makes a pair with its joints, link and motor (#109). [Belts and pulleys](belts.md) lays a belt with its real length and puts a motor at the end of a rail (#110). [Motion studies](motion-studies.md) test a mechanism over its whole movement (#111).
- A link needs joints of the same sub-assembly. The links of a closed sub-assembly are held, but are listed only while it is open.
- A ball joint and a planar joint cannot be linked or driven.
- A left-handed screw is made with Reverse direction.
- Speed and motor cannot be changed while it runs.
- A motor has one steady speed: no load, torque or start.
- Of the library only the N20 gear motor states a speed. These are the speeds without load of the low-power motors at 6 V as Pololu publishes them
  ([Micro Metal Gearmotors](https://www.pololu.com/category/60/micro-metal-gearmotors), checked 2026-12-30). Under load a motor turns slower.
- Nothing was tried by hand yet.

## Tests

| What | Where |
|---|---|
| R-MOT-001 TC-1 to TC-5, R-MOT-002 TC-1 to TC-4 in the core; loops of links, sub-assemblies, opening again, undo, 500 parts | `tests/core/link_test.cpp` |
| The speeds of the N20 | `tests/core/library/motion_test.cpp` |
| The panel, the list, the handle, a run with a clock that the test steps, a sub-assembly | `tests/shell/assembly_links_test.cpp` |
| The wording of SCR-MOTION-02 | `tests/shell/screens/asm_links.cpp` |

## Revision history

| Version | Date | Change |
|---|---|---|
| 5 | 2027-01-01 | Motion studies have a page of their own (#111) |
| 4 | 2026-12-30 | Belts and the motor at a rail have a page of their own (#110) |
| 3 | 2026-12-30 | Making gears has a page of its own (#109) |
| 2 | 2026-12-30 | What ends a run without keeping it (#104) |
| 1 | 2026-12-30 | First version (#108) |
| 2 | 2027-01-02 | `LinkList::addedSince()`, used by the link, gear and belt panels; nothing visible changed (refactor, #463) |

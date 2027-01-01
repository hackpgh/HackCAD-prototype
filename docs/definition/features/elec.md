---
title: "Features: Electronics"
def_version: 0.12.4
status: draft
updated: 2026-12-30
page_id: FEAT.ELEC
---

# Features: Electronics

### F-ELEC-1 — KiCad board link

**Requires:** F-XCH-3, F-LIB-2, F-ASM-2, F-ELEC-2

**Problem.** Members who need a factory-made board design it in KiCad. Their enclosure then has to be rebuilt by hand whenever the board changes, and measurements are copied twice.

**Change.** HackCAD links the KiCad file. The board arrives as a read-only reference with its outline, holes, parts and connectors, and it updates when the file is saved in KiCad. Cases, openings and joints built on it follow. The project says what changed each time. A member who wants to change the board in HackCAD makes a copy, which stops following KiCad.

Files from the current and previous major KiCad version are read. For anything else, a STEP export of the board works as the fallback.

**F-ELEC-1.UC-1 — Use a KiCad board in a project**

Actor: a member whose board is designed in KiCad and ordered from a fab house.
Precondition: the board is saved as a `.kicad_pcb` file, or as KiCad's STEP export.
Goal: have the real board in the project so a case can be built around it.
Outcome: the project holds a read-only board with the same outline, holes, parts and connectors as the file.

**F-ELEC-1.UC-2 — Keep the case in step with a board revision**

Actor: the same member, after changing the board in KiCad.
Precondition: the project holds a linked board with a case built around it.
Goal: get the new revision into the project without redoing the case.
Outcome: the board updates, the case openings and joints follow, and the member knows what changed.

**F-ELEC-1.UC-3 — Take over a KiCad board**

Actor: a member who wants to simplify a KiCad board and mill it in the space.
Precondition: a linked board with one or two copper layers.
Goal: edit the board in HackCAD.
Outcome: an editable board that no longer follows the KiCad file.

### F-ELEC-2 — In-app 1–2 layer boards and route assist

**Requires:** F-ELEC-3, F-LIB-1, F-LIB-2, F-CAM-3, F-CAM-8

**Problem.** Members can mill a board at the space, but general electronics tools are built for factory boards: their default rules do not match an engraving bit, and they know nothing about the case or the machine.

**Change.** HackCAD offers a small board designer for one- and two-layer boards. Members draw the outline, place real parts and connect them by hand or one net at a time with Route assist. Trace width and clearance come from the bit that will cut the board. Where a single-sided board cannot route a connection, a jumper wire hops over.

The finished board is a 3D part for the case and a milling job for the CNC. A job is one G-code file per board side on a machine that can change tools during a job, and one file per tool on one that cannot. Larger designs are pointed to KiCad.

**F-ELEC-2.UC-1 — Draw and route a simple board**

Actor: a member making a controller board for a handheld.
Precondition: an Electronics project; the space's CNC and bit are known.
Goal: a routed one- or two-layer board that the CNC can cut.
Outcome: a board with every connection made and no design errors, at the bit's own rules.

**F-ELEC-2.UC-2 — Turn the board into a part to build around**

Actor: the same member, about to design the case.
Precondition: a board with its parts placed.
Goal: a solid with real component heights.
Outcome: the board and its components exist as 3D bodies, and any unknown height is named.

**F-ELEC-2.UC-3 — Hop over a trace with a jumper**

Actor: a member with a single-sided board and one connection that cannot be a trace.
Precondition: one open connection crosses another trace.
Goal: finish the board without a second copper side.
Outcome: a jumper with two pads completes the connection and is counted as a part to fit.

**F-ELEC-2.UC-4 — Send the board to the mill**

Actor: a member ready to mill the board.
Precondition: a board with no design errors.
Goal: a milling job that matches the board.
Outcome: a job with one file per side where the machine can change tools during a job, tied to the board's current state.

### F-ELEC-3 — One netlist, three views; proto boards

**Requires:** F-APP-1, F-LIB-1, F-VIEW-5

**Problem.** Beginners test circuits on a breadboard but have to redraw them as a schematic and again as a board. Each copy is a chance for a mistake, and a breadboard hides which holes are joined.

**Change.** A project keeps one netlist. Breadboard, board and schematic are views of it, so nothing is converted or copied. On a proto board, parts snap to the holes, a bad position is shown before the part is dropped, and pointing at a hole shows what it is joined to. The wire tool leads the member through each connection still to make.

The schematic is drawn from the same connections and is read-only in version 1. A circuit can also be saved as a file for the separate HackBench simulator.

**F-ELEC-3.UC-1 — Plan and test a circuit on a breadboard**

Actor: a member new to electronics, with parts and a breadboard on the bench.
Precondition: an Electronics project; the circuit's parts are in the library.
Goal: a breadboard plan that works when it is built exactly as shown.
Outcome: every part sits in valid holes and every connection is made.

**F-ELEC-3.UC-2 — Read the same circuit another way**

Actor: a member who wants to check the circuit against a datasheet, or one who cannot read a schematic.
Precondition: a project with a netlist and at least one layout.
Goal: see the circuit as a schematic, a breadboard or a board.
Outcome: the same parts and connections in each view, with differences pointed out.

**F-ELEC-3.UC-3 — Build the circuit on perfboard or stripboard**

Actor: a member who wants a soldered version without milling.
Precondition: a circuit tested on a breadboard.
Goal: plan the bridges, cuts and wires.
Outcome: a second layout with every connection made.

**F-ELEC-3.UC-4 — Take the circuit to the simulator**

Actor: a member or instructor using HackBench.
Precondition: a project with a proto-board layout.
Goal: simulate the board that was designed.
Outcome: a file that holds the netlist, the layout and the part ratings.

### F-ELEC-4 — Promote and auto layout

**Requires:** F-ELEC-2, F-ELEC-3, F-ASM-4, F-CAM-8

**Problem.** Going from a working breadboard to a board normally means starting again in another tool, and routing by hand is where beginners give up.

**Change.** A breadboard is promoted to a milled board or perfboard inside the same project. HackCAD places the parts starting from where they sat, routes the copper at the bit's rules, and says plainly which connection did not fit and why. When a connection has to cross another, a jumper is offered; it is added only when the member accepts it.

The member stays in charge. Parts and traces that were placed or locked do not move. Dragging a part takes its traces along, and a clash is shown at once with three ways to fix it. Automatic placement is a known risk, so it is measured on the tutorial boards before the full feature is built.

**F-ELEC-4.UC-1 — Promote a working breadboard**

Actor: a member whose circuit works on the bench.
Precondition: a breadboard layout with its connections in the netlist.
Goal: the same circuit as a board that can be milled or soldered.
Outcome: a new board layout with the same parts and nets; the breadboard is kept.

**F-ELEC-4.UC-2 — Let HackCAD lay out the board**

Actor: the same member, with no routing experience.
Precondition: a promoted board with a known size and bit.
Goal: a routed board with as few jumpers as possible.
Outcome: a board that is complete, or one that says exactly what is still open and why.

**F-ELEC-4.UC-3 — Move a part on a routed board**

Actor: a member improving the layout.
Precondition: a board with traces.
Goal: move a part without breaking the board.
Outcome: traces have followed, and any clash is either fixed or clearly shown.

**F-ELEC-4.UC-4 — Decide how placement will work**

Actor: the developer, before auto layout is built.
Precondition: promotion and hand routing work on the tutorial boards.
Goal: evidence about automatic placement quality.
Outcome: measurements on both tutorial boards and a recorded decision.

### F-ELEC-5 — Enclosure from board, place from case

**Requires:** F-ELEC-1, F-ELEC-2, F-ELEC-9, F-FEAT-4, F-FEAT-5, F-ASM-4, F-SKT-10, F-PRT-1, F-LIB-3

**Problem.** Cases are usually designed from calliper readings. Ports end up a millimetre off, buttons stick, and a board revision means measuring again.

**Change.** HackCAD builds the case from the board itself. Standoffs grow under the mounting holes, openings are cut where connectors meet the walls, and buttons get openings sized from their caps. If the board changes, the openings follow. It works the same for a drawn board, a KiCad board, a board described by a few measurements, and a plate of ready-made modules.

It also works the other way round. A screen or button can be placed from an opening that already exists in the case. HackCAD always shows which side drives the other, and it refuses loops.

A wrong case is noticed only after hours of printing, so HackCAD says what it checked and what the member has to measure.

**F-ELEC-5.UC-1 — Make a case for a board**

Actor: a member with a board or a plate of modules.
Precondition: the board's outline, holes and ports are known.
Goal: a printable case that fits.
Outcome: a base and a lid with standoffs and openings in the right places.

**F-ELEC-5.UC-2 — Fit buttons and sticks to a case**

Actor: a member building a handheld.
Precondition: controls on a board and a case around it.
Goal: buttons that move freely and stick out by the right amount.
Outcome: an opening for every control, checked in section.

**F-ELEC-5.UC-3 — Line a part up with an existing case**

Actor: a member whose case shape is fixed.
Precondition: a case with openings, and a part to place.
Goal: the part sits exactly at its opening and stays there.
Outcome: the part is positioned from the case, and the driving side is clear.

**F-ELEC-5.UC-4 — Start from a finished handheld**

Actor: a member who wants a handheld, not a lesson.
Precondition: the sample gallery.
Goal: change the size and controls of a working design.
Outcome: an own copy of the sample that can be edited.

### F-ELEC-6 — Wiring list, pin map and machine config export

**Requires:** F-ELEC-3, F-ASM-2, F-ASM-3, F-MOT-1

**Problem.** When a project uses ready-made modules, the wiring lives in the member's head. The code, the parts list and the bench then disagree, and beginners do not know which pins are safe to use.

**Change.** HackCAD keeps a wiring list drawn from the project's netlist. Each connection has a route and a length, and the parts list adds 10% spare. Ready-made pin maps cover common setups, an analog part brings its converter along, and a list of pins can be pasted in.

The same numbers go out to the firmware. Pin names are exported as an Arduino header, and a machine's steps, limits and pins as settings for FluidNC, Marlin or a custom script.

**F-ELEC-6.UC-1 — Wire modules together**

Actor: a member building a machine from ready-made modules.
Precondition: the modules are placed in the project.
Goal: know every wire, where it goes and how long it is.
Outcome: a complete wiring list, with lengths on the parts list.

**F-ELEC-6.UC-2 — Give every control a pin**

Actor: a member who does not know GPIO, ADC or I²C.
Precondition: controls and a controller board are placed.
Goal: a pin map that works.
Outcome: every control has a suitable pin, with a converter added where one is needed.

**F-ELEC-6.UC-3 — Make the firmware match the model**

Actor: a member writing code or configuring a machine.
Precondition: a finished pin map, and for a machine its drives and travel.
Goal: avoid copying numbers by hand.
Outcome: a file with the model's own pins and settings.

### F-ELEC-7 — Electronics part checks, cables and helpers

**Requires:** F-ELEC-6, F-ELEC-9, F-LIB-1, F-ASM-1, F-ASM-2

**Problem.** Some electronics mistakes are dangerous or expensive: an emergency stop that relies on software, a battery pocket with a sharp screw in it, a cable that breaks in a moving axis. Others are just annoying, like a screen window that misses the picture.

**Change.** The library parts carry this knowledge. An emergency stop must break motor power, and the design check says so. A battery pocket asks for three confirmations. Cables have a smallest bend, and their path is checked when the machine moves.

Displays know the offset of their picture area. A display or board that is not listed can be measured with callipers or traced from a phone photo.

**F-ELEC-7.UC-1 — Avoid an unsafe build**

Actor: a member adding an emergency stop or a battery.
Precondition: the part is in the project and wired.
Goal: learn about a dangerous choice before building it.
Outcome: the danger is named, or the safe choice is confirmed.

**F-ELEC-7.UC-2 — Route a cable that survives**

Actor: a member with a cable to a moving part or in a tight case.
Precondition: both ends of the cable are placed.
Goal: a cable path that does not kink or snag.
Outcome: the path is within the cable's limits, or the tight spot is shown.

**F-ELEC-7.UC-3 — Use a part that is not in the library**

Actor: a member with a display or board of unknown make.
Precondition: the real part, callipers, and possibly a phone and a ruler.
Goal: the real sizes in the project.
Outcome: a reference part whose sizes match the real one.

### F-ELEC-8 — Printable build sheet

**Requires:** F-ELEC-3, F-ELEC-4, F-DRW-1, F-XCH-4

**Problem.** Soldering happens away from the screen. When a board is turned over its pads are mirrored, and the wrong pad gets soldered. A jumper length that nobody has in stock is found out too late.

**Change.** Each board and proto board prints as a build sheet at true size: the top, the underside as it looks from below, and everything needed at the bench. That is the jumper lengths, strip cuts, drill sizes, parts to buy and the order to fit them, low parts first. The member can lay the board on the paper to check it.

**F-ELEC-8.UC-1 — Build the board at the bench**

Actor: a member with a milled or proto board, a soldering iron and a printer.
Precondition: a finished board layout.
Goal: fit and solder every part correctly, away from the computer.
Outcome: a true-size sheet that shows both sides, the order and the lists.

### F-ELEC-9 — Modules and measured boards on a mounting plate

**Requires:** F-LIB-1, F-LIB-2, F-FEAT-1, F-FEAT-5, F-FAB-1

**Problem.** Many projects use an ESP32 board, motor drivers and a power converter rather than a custom board. Fixing them down means measuring tiny hole patterns, and the mill's own controller is in no library at all.

**Change.** Common modules are library parts with their real holes, ports and pins. They can be dropped onto a surface with their standoffs, or gathered on a printed mounting plate that puts a standoff under every hole and keeps the modules 2 mm apart.

A board that is not listed is described by its size, holes and ports. That is enough to mount and enclose it.

**F-ELEC-9.UC-1 — Mount several modules on one plate**

Actor: a member building a machine's electronics.
Precondition: the modules are in the project.
Goal: a printable plate that fits every module.
Outcome: a plate with standoffs under all the modules' holes and room between them.

**F-ELEC-9.UC-2 — Fix one module inside a part**

Actor: a member fitting a small controller into a printed body.
Precondition: a body with a flat floor.
Goal: the module held in place, with its port reachable.
Outcome: standoffs on the body and a report of the clearance.

**F-ELEC-9.UC-3 — Describe a board by its measurements**

Actor: a member with a controller that came with a machine.
Precondition: callipers and the real board.
Goal: a stand-in good enough for a case.
Outcome: a reference board with outline, holes and ports.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.12.4 | 2026-12-30 | #402 audit: the bit in the trace-rule criterion given in full; #402 audit: the joined holes of a half breadboard made countable, as built |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.3.0 | 2026-12-14 | The Genmitsu is out of scope until its controller exists (SRC-32) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.11.2 | 2026-12-22 | definition audit 10: measurable bars, built behaviour of #55 #57 #61 #64 #67 #71 #115 #136, missing requires (#320) |
| 0.3.0 | 2026-12-14 | The Genmitsu is out of scope until its controller exists (SRC-32) |
| 0.2.0 | 2026-12-14 | Page created |

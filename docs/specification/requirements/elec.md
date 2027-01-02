---
title: "Requirements: Electronics"
spec_version: 0.21.4
status: draft
updated: 2026-12-30
page_id: REQ.ELEC
---

# Requirements: Electronics

### R-ELEC-001 — Project netlist

**Requirement.** A project has one netlist: the list of parts and of which pins are connected. It is created empty with the first board or breadboard, and every layout in the project uses it.

- A part has a designator, a library part, a value and pins. It also carries the ratings from its library part (logic voltage, pin current, forward voltage and current, inductive, polarity, voltage rating). A rating that is not known is stored as unknown.
- A net has a permanent ID, a name, a role (supply, ground or signal) and pins. A pin is on one net at most.
- New parts get the lowest free number with their prefix: R1, D1, S1, LDR1.
- A net with n pins counts as n − 1 connections.
- Joining two nets merges them when at most one has a given name. Joining two named nets, such as 5V and GND, is refused with both names, unless the member has said which name to keep. Nothing is changed by a refusal.
- Every change is one undoable command. Deleting a part takes its pins off their nets. A named net stays even when it is empty.

The night-light circuit is the standard test circuit of this area. Its parts are U1 (Arduino Nano), R1 (220 Ω), R2 (10 kΩ), D1 (red LED), S1 (button, modelled with two legs) and LDR1 (photoresistor). Its nets, in this order, are 5V {U1 5V, LDR1.1}, D2 {U1 D2, S1.1}, D9 {U1 D9, R1.1}, LED_A {R1.2, D1 anode}, A0 {U1 A0, LDR1.2, R2.1} and GND {U1 GND1, U1 GND2, D1 cathode, S1.2, R2.2}. That makes 1 + 1 + 1 + 1 + 2 + 4 = 10 connections.

**Rationale.** Board, breadboard and schematic can only agree if the connections live in one place (SRC-15#p45). A silent merge of 5V and GND would hide a short circuit. The sources do not list the night light's nets; this list is worked out from its text (10 connections on the board, 9 wires on the breadboard) and is assumed. A real 6 mm tactile switch has four legs; two are used here because the tutorial's 12 holes of 0.9 mm only add up that way.

**Verification.** Core tests load the night-light circuit, count it, merge nets, refuse the 5V to GND joint, and undo each step.

**Files.** The netlist and layouts are two optional keys of the project file, so projects from before the circuit existed open and save unchanged and fields of newer versions survive (C10). A netlist is read from an untrusted file, so its size is bounded and what breaks a rule is refused whole (C11).

---

### R-ELEC-002 — Circuit export for HackBench

**Requires:** R-ELEC-001

**Requirement.** The circuit can be saved as one JSON file for HackBench, the separate breadboard simulator. The file starts with `format` "hackcad-circuit" and `version` 1. It then holds:

- `parts`: designator, library ID, value, pins and ratings. An unknown rating is written as `null`, so the simulator can tell "not known" from "left out".
- `nets`: ID, name, role, and pins written as "U1.D9".
- `layouts`: each proto board with its type, size, where every pin sits, the wires (end holes, bends, style, colour, net), the solder bridges and the strip cuts.

The same circuit always gives the same bytes. A project without parts exports nothing and says so.

**Rationale.** HackBench shares HackCAD's model but not its code, so the file is the contract between them (SRC-28#p18). Reading a circuit made in HackBench is not part of version 1. The key names are assumed, since the sources only list the content.

**Verification.** Core tests export the night light, parse the JSON again, compare it with the netlist, and compare the bytes of two exports on all three platforms.

**Menu.** Until the breadboard view is built, the export sits in the File menu and the command search, only in electronics projects, and is grey with its reason while the circuit has no part (C7).

---

### R-ELEC-003 — Proto board types and their joined holes

**Requires:** R-ELEC-001

**Requirement.** The library offers four kinds of proto board, all with holes 0.1 in (2.54 mm) apart.

| Type | Size | Joined inside |
|---|---|---|
| Breadboard, full | 63 columns, 830 holes | five holes per column on each side of the channel; four rails |
| Breadboard, half | 30 columns, 400 holes | the same |
| Breadboard, mini | 17 columns, 170 holes | the same, without rails |
| Perfboard | 1–100 × 1–100 holes, 24 × 18 to start | nothing, every pad is separate |
| Stripboard | the same | one strip per row, along the columns |
| Bus-pattern board | 1–100 columns, ten rows | like a breadboard with rails, but soldered |

The two halves of a breadboard are 7.62 mm apart (from row e to row f), so a chip or an Arduino Nano can straddle the channel. Sizes outside the limits are refused, and the dialog keeps Add board disabled.

A project can hold several layouts of the same circuit. Each has its own placements and wires, and each starts with the circuit's parts listed under Parts to place. On a new breadboard the top + rail takes the main supply net and the top − rail the main ground net, when the circuit has them. Other rails have no net until a leg with a net is put into them or the member picks one under Power rails in the panel. A board that is added before the circuit has nets starts without them, and they are not filled in later. A proto board can be deleted; the circuit stays.

A layout that is made by Show as breadboard (R-ELEC-045) can be two to four full breadboards, one below the other. They are one layout, but no hole of one is joined to a hole of another. The Add board dialog offers single boards only.

**Rationale.** The map of joined holes is what makes the shorted-part warning, the hover help and the count of open connections possible. The breadboards are those of BusBoard Prototype Systems, from its data sheets BB830 Rev 7, BB400 Rev 7 and BB170 Rev 4.00 (checked 2026-12-28): hole counts, the place of the rail holes and rails that run through from end to end. The BB830 sheet gives no size in millimetres; 165.1 × 52.7 mm is measured from its drawing. Other makers split the rails of a full board in the middle; on such a board the two halves need a wire that HackCAD does not ask for. The bus-pattern board follows the data sheet SB400 Rev 4.00, without its two extra rails and the pads along its centre line. Perfboard and stripboard have the size of their holes, columns × rows × 2.54 mm. The size limits and the 24 × 18 start size are our own.

**Verification.** Core tests count holes and groups for each type and check spacing. A shell test adds a half breadboard through the dialog as in step 1 of the night light tutorial.

---

### R-ELEC-004 — Placing parts on the holes

**Requires:** R-ELEC-003

**Requirement.** A part dragged over a proto board snaps to the holes. While it moves, every hole under its legs shows whether it is good (green ring with a tick) or bad (red ring with a cross).

A position is not allowed, and the drop is refused, when:

- a leg is off the board;
- a hole is already in use;
- a two-row part such as a chip does not straddle the centre channel;
- its legs do not match holes 2.54 mm apart, as with a USB-C socket or a barrel jack: such a part needs an adapter board;
- the leads of a two-lead part are too short or too long for the two holes;
- two legs that must stay apart land in holes that are joined, so the part would be shorted.

The ghost then turns red and one sentence says why: "Both leads of R1 are in column 18, so it does nothing." The marks follow the pointer within 50 ms.

Resistors, diodes and other two-lead parts stretch: the second lead can go to any hole within the part's shortest and longest lead span. The span is shown, for example "R1 · 4 holes" from column 18 to column 22. Parts can also be picked from the list Not on the board yet, which empties as they land. The panel confirms the result, for example "All 30 legs land in free holes".

**Rationale.** Standing a resistor in one column is the most common breadboard mistake, and catching it before the drop worked best in the tutorial review (SRC-21#p16). The 50 ms figure is assumed.

Three limits are known. Holes under the body of a part are not blocked, only the holes its legs use. A part that joins two nets by standing in one column with another part is not refused: the board marks it as an extra connection and the panel names both nets. On a stripboard a part with two rows of legs across the same strips, such as the Nano, counts as shorted until each of those strips is cut between the rows with **Cut strip**. The shortest and longest lead spans of the resistor, the LED and the photoresistor are our own judgement.

**Verification.** Core tests try each reason with a Nano, a resistor and an LED. Shell tests replay steps 2 to 4 of the night light tutorial.

---

### R-ELEC-005 — Joined holes shown on hover

**Requires:** R-ELEC-004

**Requirement.** Pointing at any hole lights up every hole joined to it: the five holes of a half column, a rail, a piece of strip between two cuts, or pads joined by solder bridges. Wires are not followed, because they lead to other holes that can be pointed at themselves.

A tooltip says which holes these are and what is plugged into them: "Column 19, rows f–j: LDR1 leg, R2 leg". If the holes belong to a net, its name is added. Moving to a hole with the arrow keys gives the same text to a screen reader.

On a stripboard and a perfboard the words are "Strip c, columns 1–24" and "Hole c4". The holes of a rail are counted along the rail, so "−16" is the sixteenth hole and not column 16. On a layout of several breadboards the words end with the number of the board, such as "of board 2". Cuts, bridges and wires are counted, whether drawn in the app or held by a project file.

**Rationale.** The proposals call this the most useful single aid for breadboard work (SRC-28#p10): members see how a breadboard is wired inside without having to learn it first.

**Verification.** A core test checks the group for a breadboard column, a rail, a cut strip and bridged pads. A shell test repeats step 4 of the night light tutorial.

---

### R-ELEC-006 — Wires, solder bridges and strip cuts

**Requires:** R-ELEC-004, R-ELEC-005

**Requirement.** The Wire tool joins two free holes. A wire can bend at holes on the way and is either a flat jumper, whose length is recorded in steps of 0.1 in, or a flexible lead. Its colour follows its net: red for a supply such as 5V, black for ground, and another fixed colour for every other net.

- On perfboard and bus-pattern boards, a click between two neighbouring pads makes a solder bridge, and another click removes it. Dragging over a row of pads makes a trail.
- On stripboard, a click on a free hole cuts the strip there, and another click restores it.
- The underside view shows the board turned over, mirrored left to right and labelled "Underside (flipped on X)". Bridges, cuts and underside wires are worked on there, with the top parts as ghosts. A wire on the underside is soldered to its pads, so it may end at a pad that has a leg in it.

A wire that connects pins which were not connected adds that connection to the netlist, and the message under the board says which one, with **Undo** beside it. A wire between holes that are already joined, or between two named nets such as 5V and GND, is refused and nothing changes. Deleting a wire does not change the circuit: its connection shows as open again. Remove connection is a separate command that takes it out of the netlist.

**Rationale.** A wire is how a circuit is built, while the netlist is what it should be. If deleting a wire also deleted the connection, every view would lose it without a word (SRC-28#p12: nothing is silently rewired). The rule for deleting is assumed from that text.

**Verification.** Core tests cover each tool, each refusal and the netlist effects; a shell test checks colours and the underside view.

---

### R-ELEC-007 — Open connections and the next wire

**Requires:** R-ELEC-006

**Requirement.** HackCAD always knows which connections a layout still lacks. For each net it looks at the separate groups of joined holes that hold the net's pins, counting a rail that belongs to the net as a group too. It takes one group less than there are. Each missing connection is drawn as a dashed line, an airwire, along the shortest way.

While the Wire tool is on, the next connection is pointed out: its two strips turn blue with a dashed line between them, and any free hole in each will do. After each wire the next one lights up. Tab skips to the following connection, and after the last it starts again. The order follows the nets in the netlist, shortest first within a net.

The Wires panel ticks each connection when it is made. The status block shows the count, down to "0 unmade". The count and the lines follow a change within 50 ms on a layout with 30 parts.

**Rationale.** Placing nine wires while searching a panel for the next one was slow in the tutorial review (UF-113, SRC-21#p16). With the circuit order of R-ELEC-001, two wires on 5V come first and D2 to S1 is next, as in the tutorial's picture. The 50 ms figure is assumed.

**Verification.** Core tests count the night light before and after each wire. A shell test follows the tool through all nine wires as in step 5.

---

### R-ELEC-008 — Board outline, layers and parts

**Requires:** R-ELEC-001

**Requirement.** A board drawn in HackCAD has an outline, one or two copper layers, silkscreen on both sides, and a drill layer. It is 1.6 mm thick unless the member says otherwise. More than two copper layers are refused. A board with one copper layer has it on the bottom, so that parts with legs stand on the side without copper.

- The outline is a rectangle with rounded corners (radius up to half the shorter side) or a closed sketch. Width, height and radius can be typed while dragging, with Tab between them.
- Parts come from the library with their footprint: pads, drills, silkscreen outline, pin numbers and names. Their position is measured from the board's centre to the middle of the part, for example X −92, Y 22, and is exact. For a control, such as a stick or a potentiometer, it is the middle of the shaft or lever, because that is where the opening of the case goes.
- A part can be on the top or the bottom. On the bottom its footprint is mirrored and its surface pads are on the bottom copper. It is drawn dashed while the top is shown.
- A connector whose middle is dropped within 3 mm of the edge turns to face outward and sits on the outline.
- Dashed guides appear when a part lines up with another to within 0.5 mm.
- Vias exist only on two-layer boards. Keep-out areas stay free of copper, and copper inside them is a design error.

The board appears in the tree with the CNC chip.

The library comes with 13 electronic parts: three controller boards, an LED, a resistor and a photoresistor, four controls, and three sockets for power. Their sizes come from the makers' data sheets, and each part names its sheet. The copper ring around a hole is HackCAD's own size where the sheet gives none. A size that no source states, such as the height of a Raspberry Pi Pico on its pins, is left out and asked for.

**Rationale.** The limit of two layers keeps the board tool small; larger designs use KiCad (SRC-15#p61). The centre as zero point follows from the tutorial's X −92 on a 220 mm board. The 3 mm, 0.5 mm and 1.6 mm values are assumed. Footprint collections are not copied, because of their licences and because their sizes would come without a source.

**Verification.** Core tests check the outline area, placement, mirroring and refusals. A shell test draws the handheld's board as in steps 3 to 5 of its tutorial.

---

### R-ELEC-009 — Trace rules from the milling bit

**Requires:** R-ELEC-008

**Requirement.** The board's rules come from the bit that will cut it. The width of the cut depends on the bit:

- V-bit: tip width + 2 × depth × tan(half the bit angle);
- end mill: its diameter.

The smallest clearance between traces is twice that width, but never under 0.4 mm, rounded up to the next 0.05 mm. The smallest trace width follows the same rule. New traces start at 0.6 mm, or at the smallest width when that is larger.

A 30° V-bit with a 0.1 mm tip, 0.1 mm deep, cuts 0.154 mm wide. The rules are then 0.6 mm traces with 0.4 mm clearance. A 60° bit with a 0.2 mm tip, 0.15 mm deep, cuts 0.373 mm wide, which gives 0.75 mm for both.

The member types the bit at the board: its kind, angle, tip width or diameter, and depth. The bits of the machine are not used yet, because HackCAD has no tool library until CAM is built.

Changing the bit or depth changes the rules. A width or clearance that was typed and that the new bit cannot make becomes the smallest one. Existing traces are not altered, but those that no longer fit are listed. A member can ask for more room, never for less. Without a bit the board uses 0.6 and 0.4 mm and says they are not checked. The panel shows where the numbers come from: "From the 30° V-bit at 0.1 mm".

**Rationale.** SRC-28#p13 gives 0.4 mm as the common minimum for hobby milling, 0.5 to 0.6 mm as safer, and "at least twice the bit width" for clearance. The handheld tutorial uses 0.6 and 0.4 mm with a 30° V-bit. The tip widths, depths and rounding are assumed.

**Verification.** Core tests compute both example bits and an end mill, and try values that are too small. A shell test changes the bit and reads the panel.

---

### R-ELEC-010 — Hand-drawn traces and the board design check

**Requires:** R-ELEC-009

**Requirement.** A member draws a trace from pad to pad with bends between. A trace belongs to one net and one copper side, and keeps the width of the rules. Hand-drawn traces are locked, which means that automatic tools never move them; any trace can be locked or unlocked. Segments can be dragged, bends added, and a net deleted or re-routed. Each of these is one undo step. A trace to a pin that is on no net asks first whether to connect it.

Moving a part leaves its traces where they are, and the connections that are now open show as airwires again. Traces that stretch with the part, and jumpers, come with route assist (R-ELEC-012, R-ELEC-018).

A connection counts as made when copper, vias or jumpers join its pins. The rest are drawn as dashed blue airwires.

Design check lists errors with their place and values:

- copper of different nets closer than the clearance;
- a trace narrower than the bit allows;
- a drill hole closer than 1 mm to the edge or 0.5 mm to another hole;
- a part or pad beyond the outline, or two parts overlapping on one side;
- copper in a keep-out area;
- a hole without copper through a trace, via or pad;
- a surface pad on a side that has no copper.

Open connections are counted separately. A finished board reads "0 errors · 0 unrouted".

**Rationale.** Manual editing stays first class: it is the fallback whenever automatic layout disappoints (SRC-28#p14, SRC-15#p62). The hole distances are assumed values for 1.6 mm copper-clad board.

**Verification.** Core tests build small boards with one fault each. A shell test routes a net by hand and reads the result line.

---

### R-ELEC-011 — Board to 3D

**Requires:** R-ELEC-008

**Requirement.** Board to 3D turns a board into a part of the project: one solid for the board with its holes, and one body for each component at its real height, on the right side.

This works the same for every kind of board: drawn here, linked from KiCad, a proto board, or a reference board described by measurements. All of them are first put in one common form (outline, thickness, holes, components with height, ports and whether they run warm). Enclosures use that same form. It is made of a board that is drawn here, of one that is linked from KiCad and of one that is typed by its size and mounting holes; proto boards are still to come.

A component uses its library model, or a box of its size. If its height is not known, it becomes a flat box of 1 mm and is listed so that the member can type the height. After the board is edited, its solid follows, and joints, sketches and openings on its holes and ports stay attached.

**Rationale.** The case is designed around these bodies, so every opening comes from real parts (SRC-19#p11). One common form means the enclosure tools are written once. The 1 mm height is assumed. The source's handheld has 17 bodies, which depends on its library parts; the test uses the smaller night light.

**Verification.** Core tests check volumes, body counts and naming after an edit; a shell test types a missing height.

---

### R-ELEC-012 — Route assist

**Requires:** R-ELEC-010

**Requirement.** The member picks a net and presses Assist. HackCAD routes that one net at the board's rules. If traces of other nets are in the way, it pushes them aside as long as they stay connected and keep their clearance. It never moves parts, hand-placed vias or locked traces.

On a two-layer board it may change sides through a via, but it prefers a path without one unless that is more than 1.5 times as long. The same board and net always give the same result. One net on a board like the handheld's (220 × 88 mm, 22 connections) takes at most 1 s and can be cancelled.

If there is no path, the board stays exactly as it was and the message names the nets in the way, with a button that unlocks those traces and looks again, one that adds a second copper layer, and Make jumper. A trace drawn by hand is locked, so it makes room only after it was unlocked. A successful route is one undo step, and its bends can be moved afterwards.

**Rationale.** Routing 22 connections by hand was rated a high-severity problem for novices (UF-56, SRC-19#p27). The same push-aside routine is used later for live traces. The grid, the 1.5 factor and the times are assumed.

**Verification.** Core tests route through a narrow gap, against a locked wall, and time a generated board. A shell test does step 7 of the handheld tutorial.

---

### R-ELEC-013 — Controller template and the KiCad suggestion

**Requires:** R-ELEC-012

**Requirement.** The library has a ready-made controller board: D-pad, ABXY, Start, Select, an analog stick with its ADC, and a Raspberry Pi Zero 2 W. Its pins are mapped and its two copper layers are routed at 0.6 mm width and 0.4 mm clearance, with no errors and nothing open. Inserting it gives the member an own board to change, and its nets do not collide with nets already in the project.

HackCAD's board tool is meant for small boards. When a board has more than 50 connections, the panel suggests KiCad once. The member can carry on; Link a KiCad file opens Add board with that card chosen. The template is inserted from the card Game controller of Add board.

**Rationale.** Pin mapping and routing are the hardest part of the handheld for novices; starting from a finished board avoids both (UF-56). The sources say only "a board with many more nets" than the handheld's 22, so 50 is assumed.

**Verification.** A core test checks the shipped template in CI. A shell test raises a board above 50 connections.

---

### R-ELEC-014 — Three views of one netlist

**Requires:** R-ELEC-007, R-ELEC-010

**Requirement.** A switcher at the top left of the viewport changes between Board, Breadboard and Schematic. Over each view stand its name and what it is for. Split shows any two side by side; the tools work on one board at a time, and "Edit here" over the other changes to it. All three show the project's one netlist. The layout used last is remembered until the project is closed.

- Selecting a part, net or connection anywhere highlights it in the other views and in the tree.
- Adding or removing a connection on a board or breadboard changes the netlist. The other layouts are not touched. They show the difference instead: a dashed airwire for a connection they lack, and a red outline with "⚠ Extra connection" for copper or wire that joins something the netlist no longer joins.
- A view with nothing to show offers to add a board or, once available, a breadboard picture.

**Rationale.** Members switch views to check their work, so the views must never drift apart and must never change by themselves: "nothing is silently rewired" (SRC-28#p12).

**Verification.** Core tests change the netlist from one layout and inspect the others. A shell test does step 6 of the night light tutorial.

---

### R-ELEC-015 — First schematic from the netlist

**Requires:** R-ELEC-001, R-ELEC-014

**Requirement.** Clicking Schematic draws the circuit with standard ANSI symbols, straight from the netlist. Every part has one symbol with its designator and value (R1, 220 Ω). Every net is drawn as lines or as matching labels. A dot marks a real junction of three or more ends; lines that only cross have none. Symbols do not overlap, and lines do not run through them. A part without a symbol is drawn as a box with pin names.

A schematic that can be misread leads to a wrong circuit. So every pin is drawn exactly once, two nets never share a piece of line, a bend, an end or a dot, and a name never lies on another name, a symbol or a line. A net that finds no clear way has its name at each of its pins instead of lines.

The same circuit gives the same drawing on every computer. Large circuits are laid out beside the window, which stays usable; above 100,000 pins a sentence takes the place of the drawing.

Adding a part later leaves the other symbols where they are.

The schematic is for reading. There is no way to draw, delete or change a connection in it, and trying shows "Read-only in this version. Change connections on the breadboard or board."

**Rationale.** The night light's schematic step is accepted in the first electronics stage, so a plain but correct drawing is needed there. R-ELEC-046 adds the better layout, moving symbols and IEC symbols.

**Verification.** Core tests read the drawing back into a netlist and compare, for the night light and for random circuits. A shell test looks for editing commands.

---

### R-ELEC-016 — Mill this board

**Requires:** R-ELEC-010

**Requirement.** Mill this board creates the milling job in one click and opens it in the CAM tab. The board side hands over a snapshot: the copper of each side, the holes grouped by diameter (jumper pads included), the outline, the thickness, the rules and bit, and a revision mark. The CAM side (F-CAM-8) makes the toolpaths from it.

- A single-sided board gives one setup, a double-sided board two, with registration pins for the flip.
- There is one G-code file per side. On a machine that can change tools mid-job, the tool changes are inside that file.
- Design errors stop the job and are listed. Open connections only ask for confirmation.
- A gap too narrow for the bit is marked on the board with its width, so it can be fixed there.
- After any edit to the board, the job is marked as out of date and cannot be posted. Update job sends the new board and keeps the job's settings.

For the night light the operations are isolation, 0.9 mm drills (8 holes), 1.0 mm drills (30 holes), 1.2 mm drills (2 holes of the button), and the outline last.

**As built (#125).** The counts above are those of the night light that comes with HackCAD; a jumper (R-ELEC-018) adds its two holes of 0.9 mm and its two pads, which the isolation leaves whole, and makes the job out of date. Copper on a board is traces, pads and vias; there are no filled areas and no copper text. The revision mark counts what is milled: copper with its nets, holes, outline, cut-outs, thickness, rules, bit and depth, rounded to 0.00001 mm; names and silkscreen do not count, and undoing the edit makes the job current again. The gaps are worked out from the board as it is now, also before the job is updated. Update job brings back an operation that the member deleted (switching it off keeps it off). When copper comes to a side that had none, or the last copper leaves a side, the job needs other setups, so HackCAD asks before it makes the job anew. What the job leaves out is listed with its place and does not stop the job. Mill this board never makes a second job for a board that has one.

A board that is linked from KiCad or a STEP file is not milled from here, as HackCAD does not know its copper. Its copper layers can be imported as files instead.

**Rationale.** SRC-21#p14 writes one file per tool change. SRC-16#p26 writes one file per side with pauses for the tool changes, which is enough on a machine that can change tools during a job; the other way stays for machines that cannot. An out-of-date job that could still be posted would mill the wrong board. Toolpaths, simulation and posting belong to the CAM requirements.

**Verification.** Core tests check the snapshot of both tutorial boards and the revision mark. A shell test clicks the button and reads the job. The stage gate is a milled night light.

---

### R-ELEC-017 — Promote a breadboard

**Requires:** R-ELEC-007, R-ELEC-009, R-ELEC-014

**Requirement.** Promote turns a breadboard into a milled board or a perfboard in the same project. Rows, rails and wires are read as connections, and the new layout uses the same netlist. The breadboard is kept as it is.

One dialog asks for:

| Setting | Starts as |
|---|---|
| Board size | Fit to parts; or a stock blank such as 70 × 50 or 100 × 70 mm |
| Copper sides | Single-sided |
| Machine and bit | the CNC that is marked for circuit boards, and the finest V-bit of the space with a known tip width; the resulting trace rules are shown |
| Parts side | Bare side, soldered on the copper side |
| Priority | Fewest jumpers; or Smallest board |

Rails become named nets: GND, or the voltage of the supply pin on them, such as 5V or 3V3. If that is not clear, the dialog asks for a name.

Parts keep the arrangement they had on the breadboard, centred on the board. If the arrangement is larger than the board, it is drawn together along that direction, so that every part stays 2 mm inside the edge. Parts missing from the breadboard are put beside the others and listed. A blank that is too small is refused with the smallest size that works. Connections start as airwires, ready for Route assist or auto layout. A Nano in sockets gets 1.0 mm holes.

**Rationale.** The member tested this arrangement, so the board should still look like it (SRC-28#p13). The night light is about 74 mm long on the breadboard and the blank is 70 mm, so some drawing together is needed; how that is done is assumed, as is the 2 mm edge. Parts that end up overlapping are shown by the design check.

**As built (#129).**

- The machine is not stored with the board. It is only used to say when the board is larger than its travel; Mill this board asks for the machine again or takes the one that is marked.
- Smallest board acts only together with Fit to parts: it draws the parts together as far as they do not touch. A blank is not tried turned by 90°.
- Nets that the breadboard joins can get another name, and a wire of the breadboard then shows that name; no wire, part or hole of it changes.
- A rail name that exists gets a number when HackCAD chose it, such as "GND 2", and is refused when the member typed it.
- No auto layout follows yet (#131).
- The library has no capacitor, so the test for a part beside the breadboard uses a second photoresistor.

**Verification.** Core tests promote the night light to both kinds of board. A shell test does step 7 of the tutorial.

---

### R-ELEC-018 — Jumpers

**Requires:** R-ELEC-011, R-ELEC-012, R-ELEC-016

**Requirement.** A jumper is a short wire soldered on the parts side that hops over a trace. Make jumper (J) works on a selected airwire or trace; overlaps follow with #132. HackCAD adds two jumper pads (a 0.9 mm hole in a 2.0 mm copper ring), joins them with a wire, and routes the rest of the connection in copper.

- The pads are as close together as the rules allow, in steps of 0.1 in, so a pre-cut wire fits. The longest jumper is 2.0 in. If none fits, nothing changes and the reason is given.
- Jumpers are parts named J1, J2 and so on, with their length shown. Their holes go to the drill job, their pads into the copper, and their wires into the parts list (and the build sheet, when there is one).
- Use 0 Ω resistor swaps the wire for a resistor of that span.
- On the breadboard and in the schematic a jumper is just a connection, because electrically it is one.
- Make trace turns a jumper back into copper if there is a path; otherwise the jumper stays and the message says what is in the way.
- A jumper can also be placed by hand: light a net and right-click an empty place of the board. Its pads can have another ring and drill, for one jumper in its panel or for all new ones in the setup of the machine.
- In 3D a jumper is a wire 1 mm above the board.

For the night light's 5V connection, the result is J1 with its pads 0.2 in apart, and all 10 connections are made.

**Rationale.** On a single copper side two crossing connections cannot both be traces. A jumper keeps the board single-sided (SRC-21#p12). Showing the length lets a member see beforehand that the wire is in stock (SRC-21#p16). The limit of 2.0 in is assumed.

**As built (#129).**

- The paper said 0.3 in for the night light. Two rings of 2.0 mm beside one trace of 0.6 mm, with 0.4 mm of gap on both sides, need 3.4 mm, so 0.2 in (5.08 mm) is the shortest that fits.
- A jumper belongs to the board and not to the circuit. It is therefore not in the library: there it would be a part of the schematic (C8).
- Swapped for a resistor it is numbered as one, such as R3, and back again J1. The resistor has the size and the lead span (0.2 to 1.2 in) of the resistor in the library.
- The wire is drawn 0.644 mm thick, which is 22 AWG ([American wire gauge](https://en.wikipedia.org/wiki/American_wire_gauge), after ASTM B258, checked 2027-01-01). The papers name no wire; 22 AWG is a choice of our own.
- A placed jumper cannot be dragged; delete it and place it again. Tidy routing leaves the traces of a net with a jumper as they are. A wire over a part or over another wire is an error of the design check.
- Assist never adds a jumper by itself. Where it finds no way it offers Make jumper.
- A board linked from KiCad takes no jumpers.

**Verification.** Core tests make and undo jumpers on a fixture board. A shell test does step 10 of the tutorial.

---

### R-ELEC-019 — Auto-placement spike: evidence before auto layout

**Requires:** R-ELEC-012, R-ELEC-017, R-ELEC-018

**Requirement.** Before auto layout is built, a short experiment finds out whether automatic placement is good enough on the tutorial boards. It runs without a user interface on two stored boards: the night light (70 × 50 mm, single-sided, 10 connections) and the handheld controller (220 × 88 mm, 22 connections, with its buttons and stick fixed).

At least two methods are compared, each with ten starting seeds: keeping the breadboard arrangement as it is, and improving it from there. Every run records the length and crossings of the airwires, how many connections Route assist then completes without a jumper, how many jumpers the rest need, overlaps, moved fixed parts, and the time. The numbers go to a CSV file that can be reproduced.

A method is good enough when:

- on the night light at least 9 of 10 connections are routed without a jumper and at most 1 jumper is needed, in at least 8 of 10 seeds;
- on both boards no parts overlap, no fixed part has moved, and placement takes at most 2 s.

The result is written on the issue: each target met or not, the chosen method and its weights, pictures of the best and worst board, and the decision. If nothing meets the targets, auto layout starts with the plain breadboard arrangement and the router does the rest. The experiment stops after three working days, whatever it has by then, and its code is not shipped.

**Rationale.** Poor automatic placement is a named risk: members would give up on promotion or mill boards with needless jumpers (SRC-15#p62). The night light target comes from the tutorial, which shows 9 of 10 routed and one jumper. The number of seeds, the 8 of 10 share, the 2 s and the three days are assumed.

**Verification.** The measuring code is tested on a tiny board with known answers. The developer reviews the note before the auto layout work starts.

---

### R-ELEC-020 — Link a KiCad board

**Requires:** R-ELEC-011

**Requirement.** Choosing Link a KiCad file reads a `.kicad_pcb` file and adds it as a read-only board: outline, thickness, holes, parts with position, rotation and side, and the connectors at the edge as ports. It uses the same common form as a drawn board, so cases and assemblies treat them alike.

- Files of the current and the previous major KiCad version are read: 10 and 9 when this was built. Other versions are refused with the version found and the advice to link a STEP export.
- A part's body is its STEP model if that file is on the computer. Otherwise it is a box from its courtyard, with a height from HackCAD's library or 2 mm, marked "estimated".
- From a STEP export, the largest flat solid is the board, its through holes are the holes and the other solids are the parts.
- The project remembers the path, a content hash and the last loaded board. It therefore opens on a computer that does not have the KiCad file.
- A damaged file, or one whose board outline is not closed, is refused with the place, and nothing is added.
- What is in the file but not taken over is named with its kind and its place, for example a loose line on the outline layer, an unknown layer, a copper area or a 3D model that is not on this computer. Missing 3D models come last, for the list ends after 200 things and a large board can miss a model for every part.
- The file is read by a process of its own with limits on size, depth and counts. Above 400 pad holes none of them is cut into the 3D board, and above 20,000 pieces the traces are left out; both are said.
- The parts of a linked board do not join the project's netlist, so they cannot be wired here. Make a copy (R-ELEC-022) brings them in.
- Like a drawn board, a linked one is not offered on a mounting plate.

The board has a violet chip "Linked · KiCad" with a lock. Any attempt to edit it answers "This board comes from KiCad. Change it there, or click Make a copy."

**Rationale.** Members who order factory boards use KiCad, and its file format changes between versions, so support is limited to two and STEP is the fallback (SRC-15#p61). The reader is written in the project: the format is plain text, and only a small part of it is needed. The chip is violet as in SRC-19#p5, although SRC-16#p9 keeps violet for reference overlays only. The 2 mm height and 3 mm edge distance are assumed.

**Verification.** Core tests read sample files of both versions, a STEP export and broken files. A shell test links the handheld board as in step 2b. The sample files were written for the tests from the public description of the format; the repository holds no file of somebody else. By hand, 39 demo boards that KiCad itself saved (branches 9.0 and 10.0 of its source, 2027-01-01) were compared with what an independent script finds in them: 38 are read, with the same outline, holes, pads and sides; one is damaged as published and is refused.

---

### R-ELEC-021 — Reload a linked board when its file changes

**Requires:** R-ELEC-020

**Requirement.** While the project is open, HackCAD watches the linked file. Within 2 s of a finished save it loads the board again and updates everything that is built on it. The same check is made when the project is opened. If the content is the same, nothing happens.

A reload starts only at these two moments and by the Reload button. The system tells the app that the file changed; there is no regular check, so on a network drive that reports no changes the reload comes when the project is opened again. A changed 3D model file alone starts none. While another tool or a sketch is open, the new board waits until it is closed. A reload is one undo step; undoing it does not load the file again, and steps that could be redone are gone after it. A path that came from another computer is not opened until Reload is clicked.

Parts, pads, holes and connectors keep their identity, through KiCad's own identifiers or, for STEP files, by position and size. Joints therefore stay attached, and an opening in the case moves as far as its connector did.

A banner says what changed: "Controller board reloaded from KiCad: 2 parts moved, 1 hole added." Show changes lists the items. If something the case relied on was removed, the feature that used it turns red and the banner names it.

If the file is missing or half written, the last good board stays. The banner then says so and offers Locate file, or the reload is tried again at the next change.

**Rationale.** The link is only worth having if a board revision does not break the case (SRC-15#p45). Saying what changed lets the member look at the right place. The 2 s and the matching distance are assumed.

**Verification.** Core tests compare two versions of a board and check joints and openings; until openings for ports are built (R-ELEC-027), a cut with the connector's body stands for the opening. A shell test overwrites the linked file while the app is open.

---

### R-ELEC-022 — Make a copy of a linked board

**Requires:** R-ELEC-020, R-ELEC-010

**Requirement.** Make a copy turns a linked KiCad board into an ordinary HackCAD board that can be edited. It brings the outline, holes, parts, nets, traces and vias. A short question first says that the copy no longer follows KiCad. The linked board stays in the project, and later changes in KiCad reach only that one.

A board with more than two copper layers cannot be copied, and the message says how many it has. A board linked as a STEP file has no connections in it, so its copy has only the outline, holes and parts.

The copied parts join the project's netlist. Each is a block of the same height; the 3D model from KiCad is not taken over. The copy lies around its own centre, like a drawn board. A board whose traces were left out because there are too many cannot be copied, and the message says so.

**Rationale.** The link is read-only so that there is one master. A copy is the deliberate way out (SRC-19#p5). Two copper layers are the limit of HackCAD's board tool.

**Verification.** Core tests copy boards with two and four layers and reload the original.

---

### R-ELEC-023 — Electronics modules and their standoffs

**Requires:** R-ELEC-011

**Requirement.** The Electronics shelf has ready-made modules: ESP32 DevKit, ESP32-C3 SuperMini, TMC2209 and external stepper drivers, a 5 V buck converter, 1-channel relay module, DRV8833 motor driver, 4-axis FluidNC controller and an 8-LED WS2812B strip. Each has its real outline, mounting holes, ports, named pins, height and the source of its sizes, and says whether it runs warm.

A module dropped on a flat face can be inserted as Part + standoffs. The body gets a standoff (5 mm high to start) under every mounting hole. A module without holes gets four corner supports. The standoffs move with the module and go when it is deleted.

Design check then reports the smallest gap around each module, for example "3 mm clear around every part". It also says whether each port lines up with an opening to within 1 mm.

**Rationale.** Modules with their real holes mean that nothing has to be measured (SRC-27#p19). The ESP32-C3 SuperMini has no mounting holes on common versions, so the tutorial's standoffs are corner supports here. The heights and the 1 mm are assumed.

Measured parts are named by maker and version, because boards sold under the same name differ. A size that its source does not state is marked as our own in the part, never presented as measured.

**Verification.** Core tests insert modules with and without holes and measure the clearance. A shell test repeats step 19 of the flying toaster.

---

### R-ELEC-024 — Mounting plate for several modules

**Requires:** R-ELEC-023

**Requirement.** Mounting plate takes the modules in the view and builds one printed plate for them. Under every mounting hole stands a standoff, made for a heat-set insert or for a screw straight into the plastic. Four modules with four holes each give 16 standoffs.

Modules that are too close move apart until there is 2 mm between every two, moving as little as possible. The plate fits the modules with 3 mm to spare on each side and is 3 mm thick with 5 mm standoffs; all of these can be changed. A typed size that is too small is refused with the size needed.

Moving a module later moves its standoffs, and a fitted plate grows with it. The plate has the print chip, and is described like a board, so that Enclosure accepts it. A plate works with modules that are placed in the model; a module that hangs on a joint is refused.

**Rationale.** A plate gives modules the role of a board, so the same case tool works for both (SRC-27#p21). The slider's plate is 74 × 66 mm with its own modules; that size depends on library dimensions, so the tests use modules of known size. The margins and heights are assumed, the 2 mm spacing is not.

**Verification.** Core tests use test modules of known size. A shell test does step 18 of the camera slider.

---

### R-ELEC-025 — Reference board typed from measurements

**Requires:** R-ELEC-011

**Requirement.** A board that is in no library is described by a few measurements: length, width, thickness, mounting holes, ports and the height of its tallest part. Four holes are given by their spacing and are centred, so a 100 × 70 mm board with holes 92 × 62 mm apart has them 4 mm from each edge. Each hole can be moved afterwards. A hole outside the board is refused.

Ports are added by clicking an edge and typing width, height and height above the board.

Sizes can be typed in any unit. An inch project accepts "100 mm" and keeps it as typed. The board is a reference: it is not exported or listed as a part to buy, but enclosures use it like any other board.

**Rationale.** The mill's own controller is not in the library, and these few numbers are enough for standoffs and openings (SRC-23#p13).

**Verification.** Core tests compute the hole positions and refusals. A shell test repeats the first half of step 12 of the mill stand in an inch project.

---

### R-ELEC-026 — Enclosure from a board

**Requires:** R-ELEC-011, R-ELEC-024, R-ELEC-025

**Requirement.** Enclosure builds a printable case around a board: a base with standoffs and a lid. It works for boards drawn in the project, modules from the library, reference boards and mounting plates. A linked board (#117) can use the same common form. A breadboard or stripboard is only a drawing and has no height: measure it and type it as a Reference board.

- The wall is 2 mm and the gap around a board 1 mm, unless changed. A mounting plate has no gap, so a printed plate may need some filing. A 100 × 70 mm board therefore gets a case of 106 × 76 mm, and the slider's 74 × 66 mm plate one of 78 × 70 mm.
- The inside height is the standoffs, the board, its tallest part and 2 mm of room.
- A standoff stands under every mounting hole, for a screw or a heat-set insert. A board without holes rests on corner supports. They carry it, and nothing holds it down.
- The lid snaps on or is screwed, with the clearance of the member's printer. The snap is a ridge around the lid, because the hooks of Snap fit would stand in the way of the board. Screws need posts, and the case is wider there.
- A 30 or 40 mm fan gets a grille and screw holes in the lid.
- A wall the printer cannot print is refused.

All values are filled in from the start, and the preview shows both bodies with the lid lifted. The case is one Enclosure step in History, with its lid as a step in the lid's own part, and follows the board when it changes.

**What is not checked.** The case fits the sizes HackCAD has for the board. It does not check the real board, the housing of a plug, or whether the board goes in past ports that reach into a wall. Parts whose height is not known are named. The dialog says all of this before OK.

**Rationale.** The plate's 78 × 70 mm result is in the source and only works without a gap (SRC-27#p21). The 1 mm gap for boards, 2 mm of room, 5 mm standoffs and fan hole spacing are assumed; the latter are the usual sizes of such fans.

**Verification.** Core tests check the sizes, the bodies and an edit of the board. A shell test encloses the mill's controller as in step 12 of the mill stand.

---

### R-ELEC-027 — Port openings, finger notch and vents

**Requires:** R-ELEC-026

**Requirement.** Wherever a port faces a wall and is within 3 mm of it, the case gets an opening of the port's shape, 1 mm larger on every side. A 9 × 3.2 mm USB-C port gets 11 × 5.2 mm. This works in the Enclosure dialog, and with Cutout, set to Ports, for a shell the member has modelled, such as the back of the handheld.

Every port is listed. One that does not reach the wall is shown with its distance and gets no opening. So is one whose height nobody knows: HackCAD does not guess. One that is not wanted can be turned off. Openings move with their ports.

A card socket can have a finger notch, a half-round dip 12 mm wide and 6 mm deep, so the card can be pressed. Parts that run warm, such as motor drivers, get vent slots in the lid above them.

**What is not checked.** The openings fit the sizes HackCAD has for the ports. The housing of a plug is larger than the port and is not known, and whether the board can be put in past a port that reaches into the wall is not checked. The dialogs say so.

**Rationale.** Openings that come from the ports cannot be in the wrong place, and the 1 mm is the tutorial's clearance (SRC-19#p18). A push-push card cannot be released without room for a finger (UF-64). The 3 mm reach and the notch and slot sizes are assumed.

**Verification.** Core tests measure openings, move a port and add a notch. A shell test cuts the handheld's ports as in step 15.

---

### R-ELEC-028 — Openings for buttons and sticks, with the stack-up section

**Requires:** R-ELEC-011

**Requirement.** Cutout, set to From board, cuts an opening for every button and stick in the shell that is picked. Each has the shape of its cap and is 0.4 mm wider, so a 9.0 mm cap gets a 9.4 mm opening. The four switches of a D-pad share one cross. The outer edges have a 0.6 mm chamfer. Everything is one step in History and follows the controls. On the handheld this makes 8 openings for 11 controls.

While the clearance is changed, a live section through one button shows the switch, the cap and the opening to scale, and how far the cap stands above the case. A cap that ends level with or below the surface is marked, and so are two openings with less than 0.8 mm between them. The stick is checked over its full tilt once the sizes of its cap, the height it turns at and its full tilt are typed; the data sheet of the stick in the library does not give them. The library has no caps, so HackCAD asks for the size of every cap, and cuts no opening until it has one.

**What is not checked.** Only the shell that was picked is measured. A cap that tilts on its switch, a neck that is too thin and a cap that falls through its opening because it has no flange are not found.

**Rationale.** How far a cap stands out depends on the switch, the cap and the shell together, and used to show only at assembly (UF-60). "Cap size + 0.4" is the tutorial's clearance. The 0.8 mm and 100 ms are assumed.

**Verification.** Core tests check opening sizes, cap height and stick tilt with round numbers. A shell test does step 14 of the handheld.

---

### R-ELEC-029 — Case outline ghost and Place from case

**Requires:** R-ELEC-008

**Requirement.** While parts are placed on a board, the outline of the case is shown around it as a violet dashed reference, so the member can judge where hands and edges will be. Before there is a case, an outline 10 mm outside the board stands in. It is only a guide and never becomes part of the board. What counts as the case is worked out: a case or opening that HackCAD made for this board, or a drawn part that covers a third of the board or more.

Place from case positions a part from the case. The member selects the display and clicks the screen window, and its picture is centred on it. A button is put concentric with its round opening. The relation is kept: when the window moves, the display moves too, and it cannot be dragged away until the member lets go of the case. A display is centred by its picture, which is often not the middle of the glass; any other part, and a display that was drawn, by its outline. When the opening is gone, the part stays where it was and HackCAD says so.

Each such relation has a driving side, shown on its chip. "Case → Part" means that the opening positions the part. "Part → Case" means that the part positions the opening. The side that existed first drives. A part that is placed on an opening therefore follows it, and an opening that Cutout made for a part follows the part. A click on the arrow reverses it, for an opening that was cut from a sketch of its own; otherwise HackCAD says what to change. A choice that would make both depend on each other is refused with both names.

**What is not checked.** The case counts where it was drawn. When an assembly puts it somewhere else, the openings are not where the board sees them. Openings in a sloped wall are not offered. Whether the part is the right height for the opening is not looked at here; Cutout shows that for controls.

**Rationale.** Controls had to be placed before the case could be seen, which was a high-severity problem (UF-55). Place from case is the shortest way to "the screen and buttons line up with the case" (SRC-28#p19). The stand-in outline uses the tutorial's 10 mm offset (SRC-19#p12), which makes 240 × 108 mm for this board; the tutorial's text says 240 × 105 mm, which does not add up.

**Verification.** Core tests move openings and parts in both directions and try a loop. A shell test places a display from a window.

---

### R-ELEC-030 — Handheld sample project

**Requires:** R-ELEC-013, R-ELEC-027, R-ELEC-028, R-ELEC-029

**Requirement.** The start screen's gallery has a finished Handheld project: a controller board that is pin-mapped and routed, a front and back shell, caps, a display and a battery pocket. A member opens it as a copy, changes it and gives it a name when saving it.

Its parameters are the face style (two variants, Switch-like and Deck-like), the screen size and the positions of the controls. The outlines of board and case both follow them, so making the face 10 mm wider makes both 10 mm wider. The sample as shipped has no design errors, nothing unrouted and no collisions. After a change that moves controls, some traces may need routing again, and the design check says so. The parts on the back of the board stay where they are, so a much smaller screen can make one touch the back shell; the interference check reports that.

The display is a drawn part with the published size of a 5 inch panel, without its driver board and cables. The battery is not wired, because the library has no charger for it. Nobody has printed or built the sample, and its description says so.

**Rationale.** Most members will not build a handheld from an empty project; the tutorial's review calls this sample the biggest single win (SRC-19#p27).

**Verification.** A core test rebuilds the sample with changed parameters in CI. A shell test opens it from the gallery.

---

### R-ELEC-031 — Wiring list with lengths

**Requires:** R-ELEC-001

**Requirement.** The wiring list shows every connection that is a loose wire between modules, motors and switches: from which pin to which pin, on which net, and how long. Picking two pins adds a row and the connection; deleting the row removes both.

The length follows the route: along the faces of the body that both pins share, or straight, with 20 mm extra at each end for the connection. If one end moves, the longest distance over the whole travel counts. A member can type a length instead. A joint that slides without a limit has no longest place: it is taken as it stands and named. A part that is not in the model gives no length. The parts list adds 10% spare and rounds up to the next 10 mm: 420 mm is listed as 470 mm to cut.

In the model the wires are thin lines in the colour of their net. They can be hidden, and they are not exported. The list itself is written as `wiring-list.csv` by the export by process.

**Rationale.** One list means the firmware and the hardware agree (SRC-23#p12). The 10% spare is the tutorial's (SRC-27#p20). The routing rule, the 20 mm and the rounding are assumed: the sources only ask for "a route and a length".

**Verification.** Core tests measure fixed and moving ends. A shell test wires the toaster as in step 20.

---

### R-ELEC-032 — Pin map, presets and the automatic ADC

**Requires:** R-ELEC-031

**Requirement.** The pin map lists the controller's pins, what each can do (digital, analog, I²C, PWM, input only) and what it is connected to. What a pin can do comes from the maker's papers of the board; what they do not say is left out. A pin that is taken or cannot do the job is refused with the reason, and the pins that fit are offered. A wire that a member draws from pin to pin may join a pin that is in use, for example a second LED on the same output.

Presets fill the map in one step:

- **2-axis stepper controller** connects an ESP32, two stepper drivers and two motors, with power and ground.
- **Emulator controls** connects a D-pad, ABXY, Start, Select and an analog stick to a Raspberry Pi.

Every pin can be changed afterwards. If a part that the preset needs is missing, it is named and nothing is changed.

A Raspberry Pi has no analog inputs. When an analog part such as a stick is connected to a controller without a free one, HackCAD adds a small ADC module, connects it over I²C, and says so in a note with Undo. The panel counts the connections still to route.

**Rationale.** Pin maps assume knowledge of GPIO, ADC and I²C that most members do not have (UF-18, SRC-19#p27).

**Verification.** Core tests apply both presets and check every pin's ability. A shell test does step 6 of the handheld.

---

### R-ELEC-033 — Paste a pin list and export an Arduino header

**Requires:** R-ELEC-032

**Requirement.** Connections can be pasted as text, one per line:

```text
# night light
U1 D9 -> R1 1
R1.2, D1 anode : LED_A
```

Each line names two pins and may end with a net name. Tabs, commas, "->", "→" and "to" all work between the pins, and capital letters do not matter. Before anything is added, HackCAD shows which lines work and why the others do not: "Line 3: no part called ESP23. Did you mean ESP32?" The good lines are then added together as one undo step. The text may come from anywhere, so it is limited to 64 KB, 1000 lines and 500 letters in a line.

The pin map can be saved as an Arduino header, `<project>_pins.h`, with one `#define` per pin in use. For the toaster that gives `LED_PIN 8`, `MOTOR_IN1 4` and `MOTOR_IN2 5`. Names come from the part and its signal and can be changed. Two equal names stop the export.

**Rationale.** On a bigger board clicking every pin takes too long (UF-76). The header means the code uses the same pin numbers as the model (SRC-24#p21). The text format is assumed; it accepts what people are likely to copy from a spreadsheet or a web page.

**Verification.** Core tests parse good and bad lines and compare the header with a stored file. A shell test pastes the night light's list.

---

### R-ELEC-034 — Machine config export

**Requires:** R-ELEC-032

**Requirement.** Export config writes a machine's own numbers as settings for its firmware. For each driven axis these are the steps per mm or per degree, the travel limits, and the pins for step, direction, enable and the limit switch. They come from the motors, belts and gears, the joints and the pin map.

The member chooses the firmware: FluidNC (`config.yaml`), Marlin (the matching lines for `Configuration.h`), or a custom script. A custom template is a text file with names in braces, such as `{x_steps_per_mm}`; an unknown name is refused with its line number.

For the camera slider at 1/16 microstepping the values are:

| Axis | Steps | Limits |
|---|---|---|
| Slide (20-tooth GT2 pulley) | 80 per mm | 0 to 500 mm |
| Pan (3 : 1 gears) | 26.667 per degree | −45° to 45° |

Numbers always use a decimal point. If an axis has no motor, limits or pins, the export names what is missing. The file is shown before it is saved.

**Rationale.** Copying these numbers by hand is where firmware and hardware drift apart (SRC-27#p24). Naming the firmware was missing in the first design (UF-20). The template syntax is assumed.

**Verification.** Core tests compare the slider's file with a stored one and parse it. A shell test changes the travel and exports again.

---

### R-ELEC-035 — E-stop safety rule and the electronics design check

**Requires:** R-ELEC-023, R-ELEC-031

**Requirement.** An emergency stop must cut motor power itself, or through a relay whose coil it interrupts. It must work even if the controller has crashed. Design check follows the wiring from each motor supply to each motor:

- **Passes** when every path goes through the E-stop, or through a relay that drops out when the E-stop is pressed.
- **Error** when the E-stop only tells a controller pin, when a controller pin drives the relay without passing the E-stop, or when one motor's supply goes around it. The motor is named.
- **Warning** when a contact of the E-stop is not connected.
- **Not checked** when the circuit has a motor and no E-stop, or does not say what supplies a motor.

Design check lists all findings of the electronics area in one panel, each with a level and one sentence. After any change the list is marked as out of date. Where the wiring does not say enough, the check takes the worse case. A wire to the ground does not count as a way to stop a motor.

The check helps a member to find mistakes. It does not certify a machine, and the panel says so. It names what it does not look at: short circuits, wrong voltages on a pin, what a wire, a contact or a relay can carry, whether the button stays pressed in, power that a controller gets over USB, and a motor that runs straight from a controller.

**Rationale.** A software-only emergency stop fails exactly when it is needed. This is a Must because a member can be hurt (UF-01, SRC-23#p12). The EU Machinery Directive 2006/42/EC asks in Annex I, 1.2.4.1, that the energy supply to the actuators is cut off once a machine has stopped, and in 1.2.4.3 that the emergency stop latches and is available and operational at all times, regardless of the operating mode, and that it backs up other safeguards and does not replace them ([text of the directive](https://eur-lex.europa.eu/legal-content/EN/TXT/HTML/?uri=CELEX:32006L0042), checked 2026-12-31). That it is wired to the motor power and not through a program is this project's own requirement: no source that was read says it in those words. ISO 13850, NFPA 79 and OSHA 1910.144 could not be read and are not used.

**Verification.** Core tests build the safe and unsafe circuits. A shell test does step 11 of the mill stand.

---

### R-ELEC-036 — Battery pocket and checklist

**Requires:** R-ELEC-035

**Requirement.** The library has a flat battery with the sizes of six packs that are sold, and any other size can be typed. Placed on a part, it brings its pocket along: ribs 4 mm high and two slots for a strap, with 1 mm of room on every side. Design check shows the distance to the board.

Every battery has a checklist with three points to confirm: the cell is protected, a fuse is fitted, and no sharp edges are near the pocket. Design check shows a warning until all three are ticked. Exchanging the battery, or giving it another size, clears the ticks. Screws and sharp edges within 5 mm of the battery are found and named, to help with the third point, but the member confirms it. An edge of 90° or blunter is not reported.

**Rationale.** LiPo cells swell with age, and a punctured or shorted cell can catch fire. The model cannot know whether a cell is protected, so it asks (UF-61). The clearance and rib height are the tutorial's; the 5 mm and the warning below 1 mm are assumed. No source was found for how much room a cell needs to swell, so the panel names that as not checked. The sizes of the six packs are those of their sellers (checked 2026-12-31); the size of a 4000 mAh pack could not be confirmed, so it is measured and typed.

**Verification.** Core tests measure the pocket and place a screw too close. A shell test ticks the list.

---

### R-ELEC-037 — Cables, cable path and cable chain

**Requires:** R-ELEC-031, R-ELEC-035

**Requirement.** The wires between two parts, such as the handheld's display cable, can be made one cable with a thickness and a smallest bend radius from its data sheet. While the radius is not known, Design check says so as a warning. A cable runs as a smooth curve between its connectors, and points can be added and moved by typing their numbers. Dragging them in the view is not built. Design check reports a bend that is too tight ("Display cable bends to 8 mm. It needs at least 12 mm.") and a cable that runs through a part. For a moving machine this is checked at both ends of the travel too, one joint at a time. A joint that slides without a limit is named, because its ends are not known. The way of the chain itself through the model is not checked.

When one end of a wire moves, HackCAD asks whether it hangs free or runs in a cable chain. A chain is sized from the travel and the cables in it: the bend radius is the smallest of 18, 28 and 38 mm that all cables allow, and the length is half the travel plus π times the radius plus 20 mm, in whole 10 mm links. The slider's 500 mm of travel with a cable that bends to 15 mm needs a chain with an 18 mm radius and 33 links (330 mm). The wires in the chain get its length in the wiring list.

**Rationale.** A cable that bends too tightly in a moving axis breaks after some time (SRC-27#p20). The length formula is that of a maker of chains whose fixed end is at the middle of the travel: half the travel, plus the curve, which is π times the radius plus two links ([Dynatect: how to size a carrier](https://dynatect.com/resources/how-to-size-your-carrier/) and [terminology](https://dynatect.com/resources/cable-carrier-terminology/), checked 2026-12-31). With links of 10 mm the two links are the 20 mm of the clause. The same maker asks for a chain radius larger than that of the stiffest cable in it. The three radii are assumed: no source confirms them, so the panel asks the member to compare the chain with the one that is bought.

The smallest bend is a property of each cable: its diameter times a factor from its data sheet, which is larger for a cable that moves ([igus](https://toolbox.igus.com/motion-plastics-blog/what-is-a-cable-bend-radius-and-why-is-it-important/), checked 2026-12-31). HackCAD therefore has no cables with a radius in its library, and asks for it. The 5 mm that a cable leaves its connector straight are assumed too.

**Verification.** Core tests check bends and chain sizes. A shell test does the cable question of step 19 of the slider.

---

### R-ELEC-038 — Display picture area and Measure my display

**Requires:** R-ELEC-023

**Requirement.** On many displays the picture is not in the middle of the glass. Every display in the library knows the size of its picture and how far its centre is from the display's centre. Cutout, set to Displays, cuts a window as large as the picture and centred on it, and the window follows the display.

For a display that is not listed, Measure my display asks for seven calliper readings, one at a time: the display's width, height and thickness, the picture's width and height, and the distance from the display's left and top edges to the picture. HackCAD works out the offset and saves the display in the member's own library and adds it to the project. For a 121 × 76 mm display with a 108 × 65 mm picture that starts 8.6 mm from the left and 4.1 mm from the top, the picture is 2.1 mm right of centre and 1.4 mm above it. Readings that cannot be true are refused, with the amount.

The built-in library has three displays whose drawings give the place of the picture (all checked 2027-01-01): the [Raspberry Pi Touch Display, 7 inch](https://datasheets.raspberrypi.com/display/7-inch-display-mechanical-drawing.pdf), the bare [5 inch panel with 800 × 480 points](https://files.waveshare.com/upload/4/4a/5inch_HDMI_LCD%265inch_HDMI_LCD_B_panel_dimension.pdf) and the bare [0.96 inch OLED glass](https://cdn-shop.adafruit.com/datasheets/UG-2864HSWEG01.pdf). Driver boards, breakout boards, brackets and cables are not part of them. Others are left out because no drawing was found that says where the picture is, such as the Raspberry Pi Touch Display 2, or because every maker builds them differently, such as the small OLED boards with four pins: those are measured.

**What is not checked.** Whether the glass rests on the shell, and whether cables and boards behind the display have room.

**Rationale.** A window placed by the centre of the glass misses the picture, which was rated a high-severity problem (UF-57).

**Verification.** Core tests compute offsets and the window. Shell tests measure a display from start to end and cut windows for a display with Cutout.

---

### R-ELEC-039 — Board from a photo

**Requires:** R-ELEC-025

**Requirement.** A board can be traced from a phone photo taken from straight above with a ruler beside it. The member draws a line on the ruler and types its length, which sets the scale. Then the outline, holes and ports are traced over the photo. Edges that are nearly level or upright are straightened.

At the end the member types the board's true length. Everything is scaled to it: a board traced as 98.6 mm and typed as 100 mm becomes exactly 100 mm, with holes and ports in proportion. If ruler and typed length differ by more than 3%, the photo was probably tilted; a warning says so, and the typed length is used.

The result is a normal reference board whose numbers can still be changed. The photo is not kept in the project unless the member wants it. A kept photo is a new, smaller picture: the place where it was taken, the date and the camera, which phones write into every photo, are left out, and so are the name and the path of the file. What can be seen on the photo stays on it.

Photos come from phones and from strangers, so a file that is broken, far too large or no photo at all is refused with a sentence, while the window stays usable. HEIC photos of phones are opened on a Mac, which reads them by itself; elsewhere the member saves them as JPEG.

**What is not done.** HackCAD does not find outlines or holes by itself. A board has four corners; other shapes are traced as the rectangle around them. A tilted photo is not straightened, only noticed. The heights of ports cannot be seen from above and are typed.

**Rationale.** Not everyone has callipers at hand, and a photo is good enough for a first case when one true length corrects it (UF-07). The 2° and 3% limits are assumed, and so are the limits for files.

**Verification.** Core tests scale a traced board. Shell tests trace pictures that they draw themselves, and open broken, cut off, wrongly named and far too large files. No board was traced from a real photo.

---

### R-ELEC-040 — Automatic placement

**Requires:** R-ELEC-017, R-ELEC-019

**Requirement.** Auto layout first places the parts, then routes the board (R-ELEC-041). It runs after a promotion, and later on request for the whole board or only for the selected parts.

Placement starts from where the parts are, so the board still looks like the breadboard. Connectors and switches go to the edges, the controller to the middle, and decoupling capacitors next to their pins. Parts are turned in quarter turns to avoid crossings. The method is the one chosen in the experiment of R-ELEC-019.

The member's decisions come first:

- a part that is locked or fully placed never moves;
- a part that is partly placed, for example aligned on a line, moves only along that line;
- with Selected parts, everything else counts as locked.

No parts overlap, and all stay 2 mm inside the edge. If that is impossible, nothing changes and the parts that do not fit are named. The same board gives the same result, and Try again uses another starting seed. Smaller board looks for a smaller outline, in steps of 1 mm, that still routes as many connections. Placement takes at most 2 s for 30 parts, can be stopped, and is one undo step together with the routing.

**Rationale.** Starting from the arrangement that was tested, and never touching what the member fixed, keeps the result recognisable (UF-106, SRC-28#p13). The distances, steps and time are assumed.

**Verification.** Core tests run ten seeds on the night light with locked and aligned parts. A shell test uses the buttons of the result card.

---

### R-ELEC-041 — Automatic single-sided routing with jumpers

**Requires:** R-ELEC-018, R-ELEC-040

**Requirement.** After placement, HackCAD routes the copper side on a fine grid at the bit's rules. Supply and ground come first, then the other nets from short to long. A net that blocks another is taken up and tried again, for at most 10 rounds. Locked traces stay.

The result never breaks the rules. A connection that does not fit stays open, and the result says what is in its way: "5V has to cross D2." For each open connection a jumper is worked out and offered; the board gets it only when the member accepts. On the night light at least 9 of 10 connections are routed this way.

With the priority Fewest jumpers the router looks for the fewest open connections. With Smallest board a smaller outline comes first. A board with 30 parts and 60 connections takes at most 5 s. Double-sided boards are routed net by net with Route assist.

**Rationale.** Small boards with through-hole parts suit a simple grid router in HackCAD's own core (SRC-15#p45). SRC-28#p13 adds jumpers without asking; the tutorial, which is newer and is the acceptance scenario, shows the open connection and lets the member decide (SRC-21#p10–p12), so that is what is built. Freerouting for double-sided boards is not planned in version 1. Rounds and times are assumed.

**Verification.** Core tests route the night light, a board that cannot be routed on one side, and a large generated board. The stage gate is a night light that was laid out automatically, milled on the space's CNC, and works when it is plugged in.

---

### R-ELEC-042 — Layout result card and connection counts

**Requires:** R-ELEC-041

**Requirement.** A card under the board reports the result of auto layout: "Routed 9 of 10 connections · 0 jumpers · board 70 × 50 mm", and whether the design check passed. Below it, each open connection says what is in its way: "5V has to cross D2." Pointing at that line highlights both.

From the card the member can:

- add the proposed jumper for one connection, or for all that are open; a ghost shows it first;
- Try again for another arrangement;
- look for a Smaller board.

Each of these can be undone in one step.

The number of connections is counted in one place. The card, the tree ("Connections 9 / 10"), the status bar and the design check therefore always agree. The tree lists trace segments only when the row is opened. The status block shows how many parts are still free once at least one is locked or constrained. Before that it reads 0 free, as in the tutorial.

**Rationale.** A bare failure does not help; the tutorial review praised the card because it names the stuck connection and the trace in its way. Two different counts looked like a contradiction (UF-114, SRC-21#p16).

**Verification.** Shell tests read the card, tree and status for a stored result with one open connection and use each button.

---

### R-ELEC-043 — Traces follow a part as it moves

**Requires:** R-ELEC-012, R-ELEC-041

**Requirement.** When a part is dragged on a routed board, its traces stretch along at once, and a faint ghost stays at its old place. As soon as the pointer rests for 100 ms, and again after the drop, the nets that touch the part are routed again. Other traces are pushed aside where needed, as in Route assist. Nets that have nothing to do with the part are not routed again.

Locked traces, which includes all hand-drawn ones, never change. If the move breaks one of them or brings it too close to something, that is listed as an error. A move is never blocked: if there is no clean path, the trace is drawn across the other one and shown as an overlap (R-ELEC-044).

The new routing appears within 200 ms on a board with 30 parts and 60 connections. The move with everything that follows is one undo step. Tidy routing routes every net again that has no locked traces.

**Rationale.** Seeing traces follow while dragging is what makes it possible to improve a layout without knowing how to route (SRC-21#p11). The 100 ms pause is from the source, the 200 ms is assumed.

**Verification.** Core tests compare the board before and after moves. A shell test drags S1 and times the pause.

---

### R-ELEC-044 — Overlap marks and the fix chip

**Requires:** R-ELEC-016, R-ELEC-018, R-ELEC-043

**Requirement.** Where copper of two different nets touches or comes closer than the clearance, the place is hatched in red at once, while the part is still being dragged. Traces of the same net may meet freely.

Beside the hatch stands a small chip with the first of three fixes; "more ▾" shows the other two:

1. Move the part back to where it was.
2. Route these two traces again.
3. Make a jumper.

The card under the board lists the same overlaps and fixes. A fix that would not help is shown greyed with the reason, such as "No room for a jumper". Moving the part back restores the board exactly as it was.

The move itself is never blocked. As long as an overlap remains, the board cannot be milled: Mill this board is disabled with "Clear 1 overlap first.", and an existing job for the board cannot be posted.

**Rationale.** In the first design the fixes were only in the card, far from the problem (SRC-21#p16). Blocking the milling and not the move lets a member pass through a bad position on the way to a good one, while a short circuit never reaches the machine.

**Verification.** Core tests cause overlaps and apply each fix. A shell test does step 9 of the night light tutorial.

---

### R-ELEC-045 — Show as breadboard

**Requires:** R-ELEC-007, R-ELEC-014

**Requirement.** Any board can be shown as a breadboard. HackCAD places the circuit's parts on a half breadboard (or a full one, or two to four full ones in one layout, if they do not fit) and adds wires until every connection is made. Chips and controller boards sit across the channel, and the main supply and ground use the top rails. All positions follow the normal rules for placing parts.

The breadboard is a layout of its own. It is kept with the project, can be changed like any breadboard, and does not follow later changes of the board it was made from; the app says so in the line under it. Making it changes neither the board nor the circuit. Parts that cannot go on a breadboard are listed under Not shown here, each with the reason: soldered onto a surface, wires in place of legs, legs off the grid of 2.54 mm such as plugs with a pitch of 2 mm, too wide to reach the holes beside them, or no room.

The breadboard is worked out beside the window, which stays usable. Stop or Esc ends it, and then nothing has changed. The same circuit gives the same breadboard on every computer. If the finished layout would join two nets or leave one open, HackCAD says so and keeps nothing, or counts what is open. If the project already has a breadboard, that one is opened; drawing it again needs a confirmation, replaces it in its place and is one step to undo.

**Rationale.** Members who cannot read a schematic always have a version they recognise (SRC-28#p12). A jumper on the board is only a connection here. The limit of four breadboards is assumed. The rails of many full breadboards are parted in the middle. On every rail of a full board that carries a net HackCAD adds a short wire from hole 25 to hole 26 of the rail, which does no harm on a board with rails that run through.

**Verification.** Core tests make breadboards for the night light, a larger circuit and circuits at random, and a walk of their own over holes, rails, legs and wires compares each with its netlist, also with parted rails. A shell test uses it from a project that started with a board.

---

### R-ELEC-046 — Schematic layout, tidying and symbol styles

**Requires:** R-ELEC-015

**Requirement.** The schematic gets a proper layout: supply at the top, ground at the bottom, the controller in the middle with its pins grouped by function, inputs on its left and outputs on its right. Lines that would be long or cross many others are replaced by matching net labels. In a small drawing a line of up to 30 steps stays, because it is easier to follow than two labels.

Symbols can be moved and turned, with the mouse or with the arrow keys and R, and their lines follow. From the first move on the positions of all symbols are kept in the project, and nothing that happens on a board or breadboard disturbs them. Until then the drawing is worked out from the circuit each time, so a new connection to the controller can arrange it anew. Controllers and other boxes can be moved but not turned. A symbol cannot be put on or close to another one. Tidy layout starts over, after a question.

Symbols are ANSI to start with, as used in the US. IEC symbols can be chosen for the project; R1 then changes from a zigzag to a box. Parts without a symbol of their own are a box with named pins in both styles.

A circuit of more than 500 parts is too large for a drawing that can be read at a glance. The parts after the 500th stand in rows, with net labels only, and no symbol of it can be moved. Tidy layout works beside the window and can be stopped.

Connections still cannot be changed here. Printing and exporting the schematic come after 1.0.

**Rationale.** This completes the first drawing of R-ELEC-015. The schematic is generated from nets, so moving a symbol is only a matter of looks (SRC-28#p15). When a line becomes a label is assumed, and so is the limit of 500 parts. The ANSI shapes follow IEEE Std 315-1975 by way of redrawings that name clause and page (checked 2026-12-30). IEC 60617 itself was not read: the IEC shapes follow the symbol library of KiCad 10.0.9, pictures on Wikimedia Commons and the numbers listed by the German Wikipedia (checked 2027-01-01). Not confirmed are the sign for pushing at a button, the number of the motor symbol and the second contact of the change-over switch in IEC, and in ANSI the motor, the supply bar and the flag of a net.

**Verification.** Core tests check the order of symbols, that positions persist, and with positions at random that no line touches one of another net. A shell test moves a symbol and changes the style.

---

### R-ELEC-047 — Printable build sheet

**Requires:** R-ELEC-006, R-ELEC-018

**Requirement.** Every milled board and proto board can be printed as a build sheet. It shows the board at true size twice: the top with its parts, and the underside mirrored left to right, as it looks while soldering. Names on the mirrored side stay readable.

Next to the views are the lists:

- **Assembly order**: jumpers first, then sockets, resistors, diodes and LEDs, switches, sensors, and then everything else from low to high. For the night light: J1, U1, R1, R2, D1, S1, LDR1.
- **Jumpers and wires** with length in inches and millimetres, and colour.
- **Strip cuts**, on stripboard.
- **Drill sizes**: for the night light 12 holes of 0.9 mm (parts and jumper) and 30 of 1.0 mm (headers).
- **Parts to buy**.

The sheet prints at 100% on Letter or A4 and can be saved as a PDF. A 50 mm bar lets the member check the printer. A board larger than the paper is spread over pages with overlap marks. If connections are still open, the sheet says how many. Empty lists are left out.

**Rationale.** A printed underside stops a member from soldering the wrong pad, and the jumper list shows beforehand whether the wire is in stock (SRC-21#p13, SRC-21#p16). "Low parts first" alone would put the tall sockets late, but the tutorial fits U1 second; the order by class gives the tutorial's result. Overlap and bar size are assumed.

**Verification.** Core tests compare the lists and measure the PDF. A shell test does step 11 of the tutorial, and one printout is measured by hand.

## Revision history

| Version | Date | Change |
|---|---|---|
| 0.21.4 | 2026-12-30 | as built (#116): two more design errors, traces stay when their part moves, a pin of no net is asked for; as built (#116): the common form is made of drawn and typed boards for now; as built (#119): joined holes are told apart by a band and larger holes, not by colour alone, within 16 ms on a full breadboard; words for free holes, strips and rails; as built (#119): two more reasons, off_grid for legs that miss the 2.54 mm grid and lead_span for leads that are too short or too long; a two-row part turns across the channel by itself; known limits; as built (#119): the boards are those of BusBoard with rails that run through; the member sets the net of a rail and can delete a proto board; holes are named by row and column; as built (#116): the copper of a one-layer board is on the bottom, controls are placed by their shaft, the library ships 13 electronic parts with their source; as built (#116): the bit is typed at the board and kept with it, a typed value that a new bit cannot make gives way to the smallest |
| 0.20.18 | 2026-12-22 | as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions |
| 0.20.16 | 2026-12-22 | as built (#115): the first part makes the netlist too when no layout comes first (R-ELEC-001 C1); Export circuit sits in the File menu and the search until the breadboard view is built, grey while there are no parts (SCR-ELEC-01 E15) |
| 0.3.0 | 2026-12-14 | The Genmitsu is out of scope until its controller exists (SRC-32) |
| 0.2.0 | 2026-12-14 | Page created |
| 0.20.18 | 2026-12-22 | as built (#320 audit): new definition criteria covered by clauses and test cases (F-APP-4 AC7 AC8, F-APP-5 AC8, F-LIB-1 AC8, F-XCH-4 AC3 AC6 AC7, F-ELEC-3 AC14 AC15, F-FEAT-12 AC6 AC7, F-DRW-1 AC7); A-API-1 lists the printer, library, cutting and circuit functions |
| 0.20.16 | 2026-12-22 | as built (#115): the first part makes the netlist too when no layout comes first (R-ELEC-001 C1); Export circuit sits in the File menu and the search until the breadboard view is built, grey while there are no parts (SCR-ELEC-01 E15) |
| 0.3.0 | 2026-12-14 | The Genmitsu is out of scope until its controller exists (SRC-32) |
| 0.2.0 | 2026-12-14 | Page created |

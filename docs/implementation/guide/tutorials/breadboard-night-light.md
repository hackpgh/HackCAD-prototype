---
title: "Breadboard Night Light to Milled Board (S9)"
---
# Tutorial: Breadboard Night Light to Milled Board (S9)

*Dec 11, 2026 · Brian Bogovich*

!!! info "Written during UX design"
    This tutorial was written during UX design, before the app existed. It describes the intended behaviour of HackCAD, and screens may differ from the finished app.

[Original tutorial (PDF)](https://github.com/hackpgh/HackCAD-prototype/blob/main/designdocs/HackCAD%20Tutorial%20Breadboard%20Night%20Light%20to%20Milled%20Board%20%28S9%29.pdf){ target=_blank }

## What you will build

You will build a night light in 12 steps: an LED that turns on when the room gets dark, and a button that toggles it. First you plan and test it on a half breadboard, where every connection is easy to see and change. Then you promote the same circuit to a single-sided board milled on the space's CNC.

The finished board has:

- an Arduino Nano in header sockets, powered over USB;
- a red LED (D1) with a 220 Ω resistor (R1) on pin D9;
- a push button (S1) on pin D2 to ground;
- a light sensor: a photoresistor (LDR1) and a 10 kΩ resistor (R2) on pin A0;
- one wire jumper (J1) where the 5 V line has to hop over another trace.

## You need

| Item | Detail |
|---|---|
| Software | HackCAD, Electronics project type, guided mode on |
| Bought parts | Arduino Nano, 5 mm red LED, 220 Ω and 10 kΩ resistors, 6 mm tactile switch, GL5528 photoresistor, 2 × 15 female headers, a pre-cut jumper wire |
| For testing | Half breadboard and jumper wires |
| Board stock | Single-sided copper clad, at least 70 × 50 mm |
| Machine | Genmitsu desktop CNC with a 30° V-bit, 0.9 mm and 1.0 mm drills, 1/16 in end mill |
| Time | About 40 minutes in HackCAD |

The circuit is deliberately small, so the steps can focus on the breadboard-to-board workflow rather than on electronics theory. Check part sizes against what you actually bought before you mill.

## Reading the screenshots

- Every screenshot is the complete HackCAD window at that step. Click one to see it full size.
- Guided mode is on, so the toolbar shows **picture cards**: each tool has a small picture and a line saying what it does. **Hide** (top right) shrinks it to plain buttons.
- **Orange numbered callouts** are your actions, in order; the ring marks where to click or type.
- **Blue** is HackCAD's highlighting: selections, previews (dashed) and connections not yet made (dashed lines, called airwires).
- **Green** holes take a part's legs; **red** marks something that would not work, such as a shorted part or overlapping traces.
- The switcher at the top-left of the viewport shows which view you are in: **Board**, **Breadboard** or **Schematic**. All three show the same circuit.

This tutorial starts from a new Electronics project called `night-light` (see step 1 of the handheld tutorial for creating a project).

## Part 1 · Plan and test on a breadboard

A breadboard lets you try the circuit before you cut any copper. HackCAD draws the same holes and strips you have on the bench, so what works on screen should work in your hands.

### Step 1 · Add a proto board

![Step 1: Add a proto board](img/breadboard-night-light/step-01.jpg)

1. Click **Board** in the Electronics toolbar.
2. Choose **Proto board**.
3. Choose **Half breadboard**.
4. Click **Add board**.

**Why:** A proto board is for planning and testing. You can promote it to a milled board or a perfboard later, and both share the same list of connections (the netlist).

**What happens:** The breadboard appears, and **Netlist** and **Breadboard layout** are added to the model tree.

### Step 2 · Place the Nano

![Step 2: Place the Nano](img/breadboard-night-light/step-02.jpg)

1. Drag **Arduino Nano** from the Parts shelf in the library.
2. Drop it across the centre channel. While you drag, the holes its legs would land in glow green; red would mean a clash.

**Why:** If the Nano straddles the channel, its two pin rows sit on different strips. If it doesn't, every pair of pins would be shorted together.

**What happens:** The panel on the right confirms all 30 legs land in free holes. The Nano is added to the tree with a **bought** tag.

### Step 3 · Add R1 and the LED

![Step 3: Add R1 and the LED](img/breadboard-night-light/step-03.jpg)

1. Try standing R1 upright with both leads in one column. The ghost turns red: both leads would be joined, so the resistor would do nothing.
2. Instead, lay R1 across columns 18–22, and type **220 Ω** in the panel.
3. Place the LED with its long leg (anode) in column 22 and its short leg in column 25.

**Why:** A resistor or LED only works if its two legs sit in different strips. HackCAD warns you before you drop a part, not after.

**What happens:** R1 and D1 appear in the tree. The panel shows R1's span and holes, and you can drag the second lead to any hole within reach.

### Step 4 · Add the button and light sensor

![Step 4: Add the button and light sensor](img/breadboard-night-light/step-04.jpg)

1. Place **S1** across columns 27–29.
2. Place **LDR1** across columns 19–21, then **R2** from column 19 to the − rail.
3. Hover any hole: every hole joined to it lights up, and a tooltip lists the parts it connects.

**Why:** LDR1 and R2 sharing column 19 makes that column the sensor's middle point, which is the value the Nano reads. Hovering shows that without needing to know how breadboards work inside.

**What happens:** The panel explains connected holes. The tooltip shows *Column 19, rows f–j: LDR1 leg, R2 leg*.

### Step 5 · Add the wires

![Step 5: Add the wires](img/breadboard-night-light/step-05.jpg)

1. Click **Wire** (or press **W**).
2. The next unmade connection lights up: its two strips turn blue, with a dashed line between them. Click any free hole in each strip.
3. Press **Tab** to skip to the next connection, or keep clicking until the status block at the lower right reads **0 unmade**.

**Why:** You never have to work out where the next wire goes. HackCAD lights up the two strips of the next unmade connection and ticks each one off in the Wires panel. Each wire's colour follows its net: red for 5V, black for ground.

**What happens:** The screenshot is taken after two wires, with **D2 to S1** next. When all nine are in, the tree shows **Wires × 9**, **Wires** is added to History and the panel confirms every connection in the netlist is made. You can now build the same thing on the bench and upload a sketch to test it.

### Step 6 · Check the schematic

![Step 6: Check the schematic](img/breadboard-night-light/step-06.jpg)

1. Click **Schematic** in the view switcher.
2. Select **R1**. It is highlighted here, on the breadboard and in the tree.

**Why:** Breadboard, board and schematic are three views of one netlist, so nothing is converted or copied. The schematic is the easiest view to check a circuit against a datasheet or show to someone else.

**What happens:** The schematic is drawn automatically with ANSI symbols. In V1 it is read-only; dragging symbols to tidy it, printing and exporting come later.

## Part 2 · Promote to a milled board

Once the breadboard version works on the bench, promote it to a board. You keep the same netlist and parts; HackCAD lays out copper and drill holes for the space's CNC.

### Step 7 · Promote the breadboard

![Step 7: Promote the breadboard](img/breadboard-night-light/step-07.jpg)

1. Click **Promote ▸ Milled board**.
2. Pick the stock blank you have (70 × 50 mm single-sided here).
3. Keep the priority at **Fewest jumpers**.
4. Click **Promote**.

!!! note "Changed since this tutorial was written"
    **Promote** is a small button in the strip above the breadboard. The dialog starts with **Fit to parts**; the
    blank of 70 × 50 mm is in the list. The layout is not made automatically yet: the board opens with its parts
    in the places of the breadboard and all ten connections open. Until then, draw the traces of steps 8 and 9
    yourself, or click **Assist** for each connection.

**Why:** HackCAD needs the blank size and the number of copper sides to know where traces can go. With **Fewest jumpers**, layout tries to cross as few traces as possible, so you solder as few wires as possible.

**What happens:** A **Milled board** entry is added to the tree with a **CNC** tag, and the Board view opens. The breadboard is kept, so you can switch back at any time.

### Step 8 · Read the auto layout result

![Step 8: Read the auto layout result](img/breadboard-night-light/step-08.jpg)

1. Read the result card under the board: 9 of 10 connections are routed.
2. Find the blue dashed 5V airwire. It has to cross the D2 trace.

**Why:** On one copper side, two connections that cross cannot both be traces. HackCAD tells you which one is stuck and why, rather than just failing.

**What happens:** Parts start where they sat on the breadboard, and the Nano's header sockets stay in the middle. The tree shows **Connections 9 / 10** under the milled board, the status block reads **0 free** because no part was locked, and the status bar shows **1 open connection**. If you don't like the result, use **Try again** or **Smaller board**.

### Step 9 · See a conflict live

![Step 9: See a conflict live](img/breadboard-night-light/step-09.jpg)

1. Drag **S1** up next to the sensor.
2. S1's GND trace now crosses the A0 link. The overlap is hatched red, and a fix chip appears right beside it.
3. Click **Move S1 back** on the chip (or press **Ctrl+Z**). **more ▾** on the same chip lists the other two fixes: re-route these two traces, or make a jumper.

**Why:** This step shows that traces follow parts live while you drag, and that clashes show up immediately, not just when you run a check.

**What happens:** A faint ghost marks S1's old spot. The same three fixes are also listed in the card under the board. After you move S1 back, the clash clears and the board returns to its state from step 8.

### Step 10 · Make a jumper

![Step 10: Make a jumper](img/breadboard-night-light/step-10.jpg)

1. Select the 5V airwire.
2. Click **Make jumper** (or press **J**).
3. Check the result card: design check passes.

**Why:** A jumper is a short wire soldered on the component side. It hops over the D2 trace, so the board stays single-sided. HackCAD adds two jumper pads (a drill hole with copper around it), placed 0.2 in apart here. The distance is the smallest multiple of 0.1 in that leaves room for the trace between the pads, so that a pre-cut wire fits.

**What happens:** **J1 jumper** appears in the tree as a part, with a dashed arc on the board. All 10 connections are made.

### Step 11 · Print the build sheet

![Step 11: Print the build sheet](img/breadboard-night-light/step-11.jpg)

1. Check the mirrored underside: this is what you see while soldering.
2. Follow the assembly order: J1, U1, R1, R2, D1, S1, LDR1. Low parts go in first.
3. Click **Print** at 1:1.

!!! note "Not built yet"
    HackCAD has no build sheet yet. The holes are listed in the milling job, and the bill of materials has the
    jumper with its length.

**Why:** When you turn a board over to solder, its pads are mirrored left to right. A printed underside view stops you soldering the wrong pad, and at 1:1 you can lay the board on the sheet to check.

**What happens:** The sheet also lists the drill sizes (10 × 0.9 mm for parts, 30 × 1.0 mm for headers) and the bought parts.

### Step 12 · Make the CAM job

![Step 12: Make the CAM job](img/breadboard-night-light/step-12.jpg)

1. Review the four operations: isolation routing, 0.9 mm drills, 1.0 mm drills and the board outline.
2. Click **Simulate**, then **Post G-code**.

**Why:** Isolation routing cuts away copper around each trace instead of etching it. Drilling comes before the outline, so the board stays held down until the last cut.

!!! note "Changed since this tutorial was written"
    HackCAD follows the machine: one file per side on a CNC that can change tools during a job, and one file
    per tool on one that cannot. The Genmitsu used here is not supported yet, because the space is still
    writing its controller. Any CNC can be added with the machine setup wizard.
    **Mill this board** makes five operations and not four: the button has holes of 1.2 mm. Choose the machine
    when HackCAD asks; it asks no more once one machine is marked for circuit boards in its setup.

**What happens:** HackCAD writes one G-code file per tool change for the space's CNC. Mill, drill and cut the board, solder in the order from step 11, and plug in the Nano — it runs the same sketch you tested on the breadboard.

## What this tutorial tests

S9 is the acceptance scenario for the two electronics iterations in the V1 plan. Iteration 14a must pass steps 1–7, where routing is done by hand with Route assist, and 14b must pass steps 8–12. The 14b gate is a night light milled on the space's CNC that works when it is plugged in.

| Steps | Feature | UF items | Iteration |
|---|---|---|---|
| 1 | Proto board types, one netlist shared by several layouts | UF-92 | 14a |
| 2–4 | Hole glow, lead stretching, shorted-part warning, hover connectivity | UF-93 | 14a |
| 5 | Wire tool, airwires, status block count | UF-94, UF-112, UF-113 | 14a (status block: 6) |
| 6 | Board · Breadboard · Schematic switcher, cross-highlight | UF-98, UF-96 | 14a / 14b |
| 7 | Promote dialog; trace width from the bit | UF-100, UF-101 | 14a |
| 8 | Auto layout with a result card; free parts only | UF-102, UF-106, UF-114 | 14b |
| 9 | Live re-routing and red conflict with three fixes | UF-103 | 14b |
| 10 | Make jumper and jumper pads | UF-104 | 14a (shown here after auto layout) |
| 11 | 1:1 build sheet with mirrored underside | UF-95 | 14b |
| 12 | PCB CAM: isolation, drills, outline | existing CAM | 14a |

Linking a KiCad file as a reference is tested by an extra step in the handheld tutorial (S6), not here.

## Usability review

These problems came up while working through the screens. None of them blocks the scenario.

| Step | Problem | Severity | Fix | Status |
|---|---|---|---|---|
| All | Guided mode is on, but the screenshots showed the compact toolbar. The UX rule (UF-109) says the toolbar shows its picture cards while guided mode is on. | Medium | All nine tutorials re-rendered with the picture toolbar. | Fixed |
| 5 | Placing nine wires one at a time is slow, and members have to look at the panel to find the next unmade connection. | Low | Wire tool lights the next unmade connection's two strips; Tab skips to the next (UF-113). | Fixed in step 5 |
| 8 | The result card counts connections (9 of 10), but the tree counted trace segments (Traces × 10), so the two numbers looked like they disagree. | Medium | The tree shows **Connections 9 / 10**; segments are listed only when expanded. | Fixed |
| 9 | The three fixes appeared only in the card, far from the red hatch. | Low | A fix chip beside the hatch: the first fix, with **more ▾** for the rest (UF-103). | Fixed in step 9 |
| 10 | Jumper length is chosen silently (0.2 in). A member without that length of wire does not find out until assembly. | Low | Length on the J1 panel and on the build sheet's jumper list. | Covered by UF-95 |

## Screens that worked well

- **Red ghost before dropping (step 3).** It catches the most common breadboard mistake before it happens.
- **Hover connectivity (step 4).** Members can see how a breadboard is wired inside without having to learn it first.
- **Result card that explains why (step 8).** It names the stuck connection and the trace in its way, instead of reporting a bare failure.
- **Jumper as a part (step 10).** J1 appears in the tree, the drill job and the build sheet without any extra work.
- **Mirrored underside (step 11).** It stops members soldering to the wrong pad when the board is turned over.

---
title: "Helpers: assembly and electronics"
---
# Helpers and checks: assembly and electronics

## Assembly and motion

| Helper | Where | What it does |
|---|---|---|
| Make it move | A part in Model | Opens the joint tools in Assembly for that part (UF-17) |
| Mount feature | Insert part with a mount | The mount appears in History, where you can edit or suppress it (UF-77) |
| Snap to rail end | Let a motor go near the end of a rail in Assembly, or **Set beside a rail end…** in its menu in the tree | Snaps to a rail end with a Belt side choice and a draggable offset (UF-14) |
| Drive this gear | Right-click a gear in Assembly, or the panel of its pair | Adds the motor, the bore for its shaft and long holes to set it (UF-15) |
| Linkage check and Suggest | Linkage sketch | Names the linkage type as you type; Suggest proposes lengths for a target swing angle (UF-73) |
| Mirror mechanism | Mirror, with a mechanism selected | Copies bodies, joints and drive together, with a shared input (UF-74) |
| Test full travel | **Motion** in Assembly | Runs each joint to both limits, then all together, and looks for collisions on the way (UF-19) |
| Plot scrubber | Under the curves of Motion | Moves the model to that moment; the arrow keys work too (UF-75) |
| Weight against spring range | Inserting a lift mechanism in Assembly, **Lift mechanism…** in its menu in the tree, or its warning above the joints | Shows the calculated weight of the moving part against the range of the springs, live in green, amber or red, lists what was counted and suggests a better mechanism. No colour while anything about the weight is unknown. What will stand on the panel is not counted, and the ranges of the built-in mechanisms are examples (UF-47) |
| Press buttons | **Motion** in Assembly | Presses each button cap and says whether it reaches its switch, falls short or binds. Not checked when nobody stated how far the switch goes (UF-65) |
| See-through parts | Model, Assembly, Motion | Parts in front of the selection turn faded with dashed edges so the selected part and its motion stay visible; clear the selection to restore shading |
| Hints | Idler slots and eccentric spacers | A tension note with the twang test; an animation of the spacer closing the gap (UF-21, UF-22) |
| Part constraints | Assembly, boards | Centre on, concentric, distance, align, equal spacing, symmetric, angle and lock for whole parts. Placed parts are solid, partly placed show arrows, free parts are dashed (UF-105) |
| Place from case | A part on the page of a board | Click an opening in the case to put the part under it; it then follows the opening. The chip shows Case → Part or Part → Case; click it to swap. The opening can follow the part when it was cut from a sketch of its own. Height is not checked here (UF-107) |
| Interface sketch | Joint | One shape for both sides of a join; added to one part, cut from the other with a Fit clearance (UF-90) |

## Electronics

| Helper | Where | What it does |
|---|---|---|
| Modules pushed apart | Mounting plate | Modules that are too close move to 2 mm apart, or the spacing you type, and the plate fits itself to them |
| Room and ports | Design check | Says how much room each module has in its case and whether every port has an opening in front of it. Click a line to see the place |
| Pin map presets | Pin map | 2-axis stepper controller, emulator controls: all pins connected in one step, or the missing parts named. Adds an ADC when an analog part finds no free analog pin (UF-18) |
| Pins that fit | Pin map | Lists only the free pins that can do what the part needs, and says what a pin is also used for, such as at the start of the board |
| Export as Arduino header | Pin map | Saves `<project>_pins.h` with one name and number for each pin in use |
| Wire lengths | Wiring | Measures each wire along the body or straight, at its longest when a part moves, and adds 10 % spare in the parts list. Type a length to replace it |
| E-stop rule | E-stop button, Design check | The E-stop must break motor power itself or through a relay; wiring it only to a pin of the controller is an error. The check helps to find mistakes and does not certify a machine; it names what it did not look at (UF-01) |
| Board from a photo | Reference board | Trace your board on a phone photo with a ruler in it, then type its true length. The photo stays out of the project unless you tick **Keep the photo in the project**; then it is kept without the place and the camera (UF-07) |
| Case outline | The page of a board | Shows the case around the board as a violet dashed line, or a line 10 mm outside the board while there is no case. The list beside Fit turns it off or shows a sketch of the case instead. It is never part of the board (UF-55, UF-108) |
| Route assist | Route | **Assist** routes one net at a time and pushes traces aside that are not locked; it names what is in the way when there is no room. **Tidy routing** makes the loose traces shorter. Complex boards point to KiCad (UF-56) |
| Measure my display | Library, shelf Boards; Cutout set to Displays | Asks for seven readings one by one, works out how far the picture is off the middle of the glass, and saves the display to My library. Cutout then makes the window around the picture (UF-57) |
| Cables | Wiring, Design check | **Make a cable** turns the wires between two parts into one cable. Type its thickness and smallest bend; Design check names bends that are too tight and parts in its way. For a moving part, choose Free cable or Cable chain (UF-58) |
| Stack-up section | Button clearances | A live section through one button while you set clearances (UF-60) |
| Battery checklist | LiPo battery, Design check | Three points to tick: protected cell, fuse fitted, no sharp edges near the pocket. Screws and sharp edges within 5 mm are named (UF-61) |
| Finger notch | Port cutouts | Adds a notch to press a push-push card (UF-64) |
| Paste pin list | Wiring list | Pastes connections, one per line such as `U1 D9 -> R1 1`. Shows which lines work and why others do not before anything is added; wires show in the model as thin lines (UF-76) |
| Firmware choice | Export config | FluidNC, Marlin or a custom script (UF-20) |
| Board you draw | Board | Size, one or two copper layers, parts from the library, traces, vias and holes on a page over the 3D view; a connector dropped by the edge turns outward |
| Bit rules | Rules of a board | The kind of bit and its depth give the smallest trace and gap; a smaller value is refused with the one that works |
| Design check | Board | Each fault in one sentence with the measured and the needed value; a click zooms to it. Open connections are counted apart |
| Link to KiCad | Board | A board from KiCad 9 or 10, or from a STEP file, follows its file each time it is saved. A banner says what changed; **Not taken from the file** says what is missing. **Make a copy** gives a board that can be changed here |
| Proto board | Board | Breadboard (full, half, mini), perfboard, stripboard or bus-pattern board. Parts snap to holes; a green ring with a tick or a red ring with a cross shows where the legs go, and one line says why a part cannot stay there; pointing at a hole marks every hole joined to it and names what is in them (UF-92, UF-93) |
| Power rails | Panel of a breadboard | Gives each rail a net of the circuit, such as 5V or GND |
| Wire (W) | Proto board | Click two holes. Flat jumper (snapped to 0.1 in) or flexible lead; colour follows the net (UF-94) |
| Next connection | Wire on a proto board | Lights the two strips to join next in blue, with a dashed line between them. Tab skips to the one after; the list Wires ticks what is made |
| Extra connection | Proto board | Marks a wire, bridge or strip that joins what the circuit keeps apart, and says what it joins |
| Solder bridge, strip cut | Perfboard, stripboard | Click between two pads to bridge them; click a hole to cut the strip. Edited from the underside view (UF-94) |
| Board · Breadboard · Schematic | Top-left of the viewport | Three views of the same circuit, each with its name and what it is for. Select a part or a net in one and it is marked in all of them and in the model tree. Dashed lines are connections still to be made; "⚠ Extra connection" is copper or wire that joins what the circuit keeps apart. Connections are changed on a board, not in the schematic (UF-96, UF-98, UF-99) |
| Show as breadboard, Draw again… | View Breadboard | Draws a breadboard from your circuit, with every part in its holes and every wire. It becomes a board of its own that you can change, and it does not follow later changes of the circuit board. **Not shown here** in the panel lists the parts that cannot go on a breadboard, with the reason. **Draw again…** starts over after a question |
| Move a symbol; R | Schematic | Drag a symbol to tidy the drawing; its lines follow. Arrow keys move the chosen symbol, R turns it. The circuit stays the same |
| Symbols: ANSI, IEC | Strip above the schematic | The style of the symbols, kept with the project: a resistor is a zigzag in ANSI and a box in IEC |
| Tidy layout | Strip above the schematic | Arranges all symbols anew after a question; Undo brings back where you had them |
| Split | Beside the view switcher | Two of the views side by side; Edit here moves the tools to the other board |
| Promote | Strip above a breadboard | Turns a tested breadboard into a milled board or perfboard with the parts in the same arrangement; trace width and gap come from your milling bit. The breadboard stays. All connections start open (UF-100, UF-101) |
| Auto layout | Board | Places free parts and routes single-sided traces, adding jumpers where traces must cross; moves only free parts (UF-102, UF-106) |
| Live traces | Moving a part | Traces stretch and re-route when you pause; locked traces stay. Overlapping traces of different nets turn red and hatched (UF-103) |
| Make jumper (J), jumper pad | Selected trace or open connection of a milled board | Bridges the place that copper cannot pass with a wire between two pads, as short as the rules allow, up to 2 in. Its panel has pad, drill and **Use 0 Ω resistor**; **Make trace** turns it back. By hand: light a net and right-click an empty place (UF-104) |
| Build sheet | Proto and milled boards | 1:1 printout: top, mirrored underside, jumper and strip-cut lists, assembly order (UF-95) |

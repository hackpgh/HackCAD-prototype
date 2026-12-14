# Glossary (agent form)

One line per term: `Term — definition`. Use these words in items, code names and the interface.

## Product

Project — one `.hackcad` file: everything made for one thing, with its parameters, parts, assemblies, drawings, jobs and boards.
Document — the same thing seen from the code (M-DOC-1); stores intent, never shapes.
Project type — Woodworking, 3D print, Electronics or Machining; sets start point, units, tools, shelves and exports; can be changed later.
Type profile — the data file that defines a project type; a space can override it.
Tool set — an extra group of tools turned on for a project (Motion, Electronics, CNC toolpaths, Casting, 3D print) without changing its type.
Workspace — a tab over the same project: Model, Assembly, Drawing, CAM, and Print when something will be printed.
Guided mode — step cards and plain-language help, on by default for new users.
Show all tools — reveals the tools the project type hides.
Space — a makerspace, here HackPGH; also the owner of shared profiles and the space library.
Admin — the person who looks after the space's PCs, machines and library.
Scenario — one of nine real member projects, S1 to S9, each with a tutorial; not to be confused with stage S1 to S16.
Stage — one step of the build plan, S0 to S16; a milestone.
Hardware floor — the slowest supported computer: 8 GB of memory, integrated graphics with Direct3D 12, Metal or Vulkan.

## Modelling

Sketch — flat lines, arcs and circles on a plane or face, held by constraints and dimensions.
Constraint — a rule between sketch items, such as parallel or equal; listed in plain words.
Dimension — a constraint with a value; driving (sets the size) or reference (only measures, shown in brackets).
Degrees of freedom — the ways geometry can still move; shown as arrows on free geometry.
Fully defined — nothing in the sketch can move unless a number changes; drawn black, free geometry is blue, conflicts are red.
Conflict card — the panel that explains two rules that disagree and offers fixes.
Region — a closed area of a sketch that can be extruded; shaded.
Corner group — corners that share one radius, chamfer or sharp setting; lettered A, B, C.
Parameter — a named value, such as `wall = 2 mm`, usable in any number field as `=wall`.
Scope — where a parameter is known: project, part, printer, material or template; the last three are read-only.
Parameter set — parameters copied between projects together.
Variant — one row of a table of parameter values: one size of the same design.
Feature — one step in the history that makes or changes shape, such as extrude, fillet or dado. In the definition, also a product feature (F-).
History — the list of features in order, shown as a bar of pictures; can be rolled back, reordered and edited.
Rollback bar — the marker in the history up to which features are active.
Suppress — switch a feature off without deleting it.
Only when — a yes/no parameter that decides whether a feature runs.
Push-pull — drag a face or region to extrude it or cut with it.
Ghost — a see-through preview of a result that is not committed yet.
Body — one solid piece. A part can have several.
Part — something that gets made or bought; a list of features with one or more bodies and one process.
Process — how a part is made: print, cut, laser, CNC, cast, bought, or ref; shown as a chip.
Reference body — a ghost used for fitting; left out of the BOM and exports (process `ref`).
Fit — the gap between two parts that go together: clearance, running or press.
Interface sketch — a sketch owned by a joint; one part adds its shape, the other cuts it.
Persistent name — a lasting name for a face or edge, from the path that made it, such as `extrude-7/line-3/side`.
Naming corpus — saved models used to test that names survive edits.

## Library and assembly

Template — a reusable parametric part with exposed and locked parameters.
Shelf — a category in the library, chosen by the project type.
Connector — a named frame on a library part, used for snapping and joint suggestions.
Footprint — what a part cuts into its host: holes, pockets, bosses. On a circuit board: the pads of a part.
Insert modes — Reference (ghost), Part (real body), Footprint (real body that cuts its host).
Instance — one placed copy of a part, library item, board or sub-assembly.
Joint — how two instances are held and may move: fastened, revolute, slider, cylindrical, planar, ball.
Link — ties two joints by a ratio: gear, belt, lead screw, rack.
Motion study — runs a mechanism through a range, plots joint values and checks for collisions.
Interference — two bodies taking up the same space.
BOM — bill of materials; grouped by process: print, cut, buy.

## Shop output

Stock — material as bought, with a nominal size (2×4) and an actual size (1.5 × 3.5 in).
Cut list — parts to cut with stock, size and grain; computed from the model, never stored.
Kerf — the width of material a saw or laser removes.
Board foot — a volume of lumber, 144 cubic inches.
Plate — one arranged print bed.
Filament slot — a position in a multicolour printer that a colour is assigned to.
Job — a plan for cutting a part on one machine: stock and setups.
Setup — one way the stock is held, with its side, zero and operations.
Zero — the point on the stock the machine measures from.
Registration pins — pins that put the stock back in the same place after it is flipped.
Operation — one tool doing one thing: pocket, profile, drill, countersink, engrave, V-carve, facing, relief, isolation.
Post — write G-code for a machine; blocked while the simulation shows an error.
Dry run — a run with Z raised, so the machine cuts air.
Bitsetter — a switch on the machine that measures the tool after a change, so the controller can correct Z (SRC-31).
Relief — a carved surface made from a depth map.
Height field — a grid of heights; used for depth maps and simulated stock.
Isolation milling — cutting around copper traces with a fine bit to make a circuit board.
Pattern — the model pressed into sand to cast a part; larger than the part by the shrink.

## Electronics

Netlist — which pins are connected; one per project, shared by every view.
Net — pins joined together, such as GND.
Proto board — breadboard, perfboard, stripboard or bus-pattern board.
Airwire — a thin line for a connection that still has to be made.
Extra connection — copper or a wire that joins pins the netlist keeps apart.
Promote — turn a tested breadboard into a milled board or perfboard.
Route assist — routes one net at a time, pushing others aside.
Auto layout — places the free parts and routes the traces, with jumpers where they must cross.
Jumper — a wire on a milled board where traces must cross.
Build sheet — a 1:1 print for soldering: top, mirrored underside, jumpers, order.
Linked board — a KiCad board shown read-only and reloaded when its file changes.

## Architecture

Core — the C++ library `hackcad_core`: all rules, no user interface, no Qt.
Shell — a user interface over the core; today the Qt desktop app.
C interface — the `hc_` functions between shells and core: commands in, events and meshes out.
Command — one change to the document, stored in the log.
Command log / journal — the commands in order; serves undo, and replay after a crash.
Evaluator — rebuilds shapes from features, reusing cached results.
Kernel — Open CASCADE (OCCT), the geometry library behind the kernel adapter.
Baseline — an accepted picture of the app after a tutorial step, compared with later runs; never a tutorial image.

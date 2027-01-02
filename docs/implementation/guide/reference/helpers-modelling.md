---
title: "Helpers: modelling and shop"
---
# Helpers and checks: modelling and shop

These helpers came from walking the tutorials as a new member. Each one saves a step, explains a term or catches a mistake. The UF number links each one to its requirement in the design doc.

## Modelling

| Helper | Where | What it does |
|---|---|---|
| Sketch on a plane through this | Offered when you pick a face that is too small or faces away | Starts a sketch on a plane through the face instead (UF-05) |
| Centre-line slot dimensions | Dimension tool | A dimension to a slot measures to its centre line unless you pick an edge (UF-23) |
| Select the matching one too? | Push-pull hint | When identical regions exist, offers to push-pull them together (UF-30) |
| Bottom (flipped on X) | View cube, bottom view | Labels the flip, shows a front/back marker and ghosts the top features (UF-25) |
| Project from part | Sketch ▸ Project | Lists the part's named features (slots, end holes) to pick from (UF-42) |
| Make this an idler end | Right-click a motor end | Swaps the motor holes for a tension slot; also a library variant (UF-13) |
| Edge profile | Model toolbar | Sketch any profile once, pick edges, and HackCAD sweeps it as a cut or a join (UF-67) |
| Condition | Every feature panel | Turns the feature on only when a parameter is true, such as magnets = yes; greyed features show their condition on hover (UF-68) |
| Two-part enclosure | Model toolbar | Runs shell, split and lip in order, with wall, split height and lip fit in one panel (UF-59) |
| Section suggestion | Drawing | Suggests a section view when a part has hidden depths (UF-36) |
| Ellipse | Sketch toolbar | Click the centre, then drag the long axis and the short axis; dimension each axis, and name them with = like any value |
| Smooth blend corners | Fillet panel, Corners | Where three rounds of different radii meet, fills the corner with one patch tangent to all three instead of a pinch |
| Layers | Shell panel | Makes an outer skin and an inner liner with a gap between them, joined by ribs; cuts can go Through all layers |
| Follow face | Sweep panel | Keeps the swept profile on a curved surface, so a bead or groove can run round a rounded corner |
| Spring | Model toolbar (print features) | A print-in-place zigzag flexure between two parts, with travel and clearance from the printer profile |
| Finish sketch | Right end of the sketch toolbar | Green-bordered because it ends the sketch; Enter does the same |
| = A tags | Sketches | Hovering an = A tag, or its R value, highlights the group's dimension and every tag that copies it |

## Woodworking

| Helper | Where | What it does |
|---|---|---|
| Use this stock | Every stock card; or double-click | Sets the card as the selected part's stock (UF-28) |
| Metal stock | Library rail: a shape, a size and an alloy; double-click or drag the size | Starts Metal bar with the bar in the view; type its length and press Enter. Of a plate you type the width too |
| Tolerance | Machining toolbar; click a face, a dimension or a row of the list | Type ±, plus and minus or limits; on a hole or shaft pick a fit by what it does, such as Sliding H7/g6. The smallest and largest size are shown |
| Mark as machined | Machining toolbar; click the faces that a machine will cut to size | Choose a finish, from smooth as ground to visible tool marks. The faces turn pale green and get their finish symbol on drawings |
| Tolerance on a sheet | Drawing toolbar; click a face where a view shows it as a line or a circle | Say what must be right (flat, round, square, parallel, in its place, turning true), type a value, and click the faces to measure from; they get the letters A, B, C |
| Standard holes | Hole tool (H); Hole wizard in a Machining project | Pick Metric, UNC or UNF and a size: tap drill, clearance, counterbore and countersink are filled in. Type over any size; Back to standard returns it. It warns when a drill would come out the other side |
| Grain arrow | Stock panel | Shows live on the part; options are named by edge, such as along the 20 in side (UF-29) |
| Cabinet panel list | After Cabinet | Lists every panel made, with Edit joint and Edit panel; hover highlights it (UF-02) |
| Drawer thumbnails | Drawers dialog | Pictures each choice; hover shows the opening and gaps in section (UF-03) |
| Keep square above | Turning profile | Keeps the blank square above a station and does the intersect for you (UF-48) |
| Mirrored ghost | Turning profile | Shows the other half while you sketch the half-profile (UF-50) |
| Lengthened parts | After Joinery | Highlights parts that grew and shows +1 in tenon on their cut-list rows (UF-49) |
| End-grain preview | Panel from boards | Shows the board ends and why alternating rings stay flatter (UF-51) |
| Inlay fit presets | Inlay | Tight (glue-in), Standard or Loose; hover the minimum radius to see the bit (UF-52) |
| Waste by grade | Lumber order | Sets waste from the grade: FAS or #1 common (UF-53) |
| Saw profile defaults | Sheet layout | Kerf and grain come from the space's saw profile (UF-08) |
| Fence scale | Engrave ▸ Source Scale ▸ Preset Fence scale | Rules front to back at both fence ends, zero at the bit (UF-31) |
| Router bases | Router bases shelf; Pattern in the Hole tool | Router bases and insert plates by model, plus Measure from my plate (UF-24) |

## Casting and machining

| Helper | Where | What it does |
|---|---|---|
| State switch | Cast parts | Finished · Pattern · As-cast, each in its own colour; edit the finished part, not the pattern (UF-38) |
| Draft check | Pattern | Hover a colour for what it means; a short animation shows the pattern lifting out of sand (UF-39) |
| Shrink | Pattern | From a material list with its source, or the space's measured value (UF-40) |
| Core check | Pattern | States the trade-off; holes under Ø20 default to drill-later (UF-41) |
| Mirrored cast part warning | Mirror on a cast part | Warns that the copy needs its own pattern (UF-44) |
| Casting title block | Drawing templates | Cast and machined general tolerances pre-filled (UF-46) |

## CAM and machines

| Helper | Where | What it does |
|---|---|---|
| Zero and stock margin | Job setup | One line on hover or focus says what each is; zero shows as a marker on the stock that you can drag to another corner, edge or the centre (UF-26) |
| Blank and travel | Job setup | Says the size of the blank beside the travel of the machine, and refuses a blank that does not fit |
| Flip check | Two-sided setups | Shows the blank turning, checks that the pin holes line up, and says which edge goes where in the panel and on the setup sheet (UF-27) |
| Copper layers | CAM tab ▸ Import copper layers | Reads copper, holes and outline of a circuit board from SVG or DXF, says how large the board is, shows one side as seen from above and names what it cannot read or cannot know before anything is made, asks which edge counts when holes are drawn as rings with a wide line, and whether closed lines are traces or edges when a copper file has nothing else, then plans isolation, holes and outline in a safe order |
| Mill this board | Panel of a board | Makes the whole milling job of the board with one click. After a change of the board it says that the job is older, stops its G-code and offers Update job, which keeps your bits and speeds. What the update had to change, such as the places of the pins, is listed in the job: when pins moved, do not use holes that were drilled for them before. Lists what the job does not make |
| Narrow gaps | Isolation of a board; the board itself | Lists and marks every gap between traces that the bit cannot enter, and names a finer bit or a smaller depth that fits. Such a gap would be a short circuit, so there is no G-code until it is solved |
| Tool library | Settings ▸ Tool library; Choose another in Plan a cut | The bits of the space with shop name and drawer, your own, and a starter set to pick from. A starter bit counts as yours after you save it; look in the drawer first |
| Recommended bit | CAM tab ▸ Plan a cut | Names one bit for the cut and says why. For a pocket or a contour the depth and the narrowest place come from the model; for other cuts you type them |
| Cuts from the model | CAM tab ▸ the job | Finds the pockets, openings, holes and the outline that can be cut from this side, in a safe order. Each cut gets its path once it has a bit |
| Places the bit misses | The view and Plan a cut | A cross marks a corner or slot that is too narrow, with its width. Use a smaller bit picks one that fits |
| Tabs | Plan a cut, for a contour | Four small bridges hold the part in the blank until you cut them by hand. You are warned when there are none |
| Feed presets | The same panel | Gentle, Normal or Fast, with the numbers shown (UF-32). They come from the makers of the bits and nobody has cut with them here yet: start with Gentle on a piece of scrap |
| Bit substitution | Missing bit | Says what each other bit changes on the part and marks the safe choice; Renumber tools closes gaps in the tool numbers (UF-33, UF-37) |
| Clamp check | Setup on an as-cast part | Checks clamp contact area and warns about thin or rough faces (UF-43) |
| Operation help | Operation names | A one-line explanation each; hole types pick their own operations (UF-45) |
| Dry run | Post G-code | On by default for your first job on each machine (UF-34) |
| Probe fallback | Height map | Uses a manual Z-touch routine when the machine has no probe (UF-63) |
| HackPGH machines | Machines shelf | Each mill and laser as a reference body with its travel envelope and layer setup (UF-04, UF-09) |

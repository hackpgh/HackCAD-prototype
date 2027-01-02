# HackCAD Specification — item map (generated)

id | kind | status | version r# | page | title
---|---|---|---|---|---
A-API-1 | architecture | active | pending r25 | ARCH.1 | C interface
A-ASM-1 | architecture | active | pending r4 | ARCH.1 | Assembly and joint solver
A-BLD-1 | architecture | active | 0.12.7 r2 | ARCH.1 | Build, CI and packaging
A-CAM-1 | architecture | active | pending r6 | ARCH.1 | Toolpath engine
A-CAM-2 | architecture | active | 0.2.0 r0 | ARCH.1 | Stock simulation
A-CAM-3 | architecture | active | 0.3.0 r1 | ARCH.1 | G-code post
A-DOC-1 | architecture | active | 0.21.4 r7 | ARCH.1 | Document store and command log
A-DRW-1 | architecture | active | 0.21.4 r1 | ARCH.1 | Drawing engine
A-ELEC-1 | architecture | active | 0.21.4 r1 | ARCH.1 | Netlist and board model
A-ELEC-2 | architecture | active | 0.2.0 r0 | ARCH.1 | Automatic layout and routing
A-EVAL-1 | architecture | active | 0.21.3 r7 | ARCH.1 | Feature evaluator and cache
A-FILE-1 | architecture | active | 0.10.15 r2 | ARCH.1 | Project file format
A-HELP-1 | architecture | active | pending r1 | ARCH.1 | Hints, error coach and tutorial engine
A-KERN-1 | architecture | active | pending r5 | ARCH.1 | Kernel adapter
A-LIB-1 | architecture | active | 0.21.4 r7 | ARCH.1 | Component library
A-MOT-1 | architecture | active | 0.2.0 r0 | ARCH.1 | Motion links and studies
A-NAME-1 | architecture | active | 0.10.15 r1 | ARCH.1 | Persistent naming
A-PRM-1 | architecture | active | 0.21.4 r2 | ARCH.1 | Parameter engine
A-PROF-1 | architecture | active | 0.21.4 r5 | ARCH.1 | Type, printer and machine profiles
A-PRT-1 | architecture | active | 0.2.0 r0 | ARCH.1 | Print preparation
A-REND-1 | architecture | active | 0.21.4 r7 | ARCH.1 | Viewport renderer
A-RPT-1 | architecture | active | 0.2.0 r0 | ARCH.1 | Problem report sink
A-SOLV-1 | architecture | active | pending r8 | ARCH.1 | Sketch solver
A-TEST-1 | architecture | active | 0.21.4 r7 | ARCH.1 | Acceptance test harness
A-UI-1 | architecture | active | 0.21.4 r15 | ARCH.1 | Qt desktop shell
A-WOOD-1 | architecture | active | 0.21.4 r4 | ARCH.1 | Woodworking
A-XCH-1 | architecture | active | pending r5 | ARCH.1 | Importers and exporters
ADR-1 | decisions | active | 0.2.0 r0 | ARCH.3 | Qt is the desktop shell
ADR-2 | decisions | active | 0.2.0 r0 | ARCH.3 | A C++20 core behind a C interface
ADR-3 | decisions | active | 0.2.0 r0 | ARCH.3 | Open CASCADE behind a kernel adapter
ADR-4 | decisions | active | 0.2.0 r0 | ARCH.3 | One WebGPU renderer through Dawn
ADR-5 | decisions | active | 0.2.0 r0 | ARCH.3 | MIT licence, LGPL linked dynamically, no GPL
ADR-6 | decisions | active | 0.2.0 r0 | ARCH.3 | Stateless evaluation with a command log
ADR-7 | decisions | active | 0.2.0 r0 | ARCH.3 | App-to-app screenshot baselines
M-ASM-1 | model | active | 0.21.4 r2 | ARCH.2 | Component instance
M-ASM-2 | model | active | 0.21.4 r1 | ARCH.2 | Joint
M-BODY-1 | model | active | 0.21.2 r2 | ARCH.2 | Body
M-CAM-1 | model | active | 0.21.4 r2 | ARCH.2 | Machine profile
M-CAM-2 | model | active | pending r3 | ARCH.2 | Job, setup and operation
M-CAM-3 | model | active | 0.21.4 r1 | ARCH.2 | Cutting tool
M-DOC-1 | model | active | pending r10 | ARCH.2 | Document
M-DRW-1 | model | active | 0.21.4 r3 | ARCH.2 | Drawing sheet
M-ELEC-1 | model | active | pending r2 | ARCH.2 | Electronic part and net
M-ELEC-2 | model | active | pending r4 | ARCH.2 | Board and breadboard layout
M-FEAT-1 | model | active | 0.21.4 r4 | ARCH.2 | Feature
M-LIB-1 | model | active | 0.21.4 r7 | ARCH.2 | Library component
M-LIB-2 | model | active | 0.21.1 r0 | ARCH.2 | Space library records
M-MOT-1 | model | active | pending r2 | ARCH.2 | Motion link and study
M-PART-1 | model | active | 0.21.2 r1 | ARCH.2 | Part
M-PRM-1 | model | active | 0.9.1 r1 | ARCH.2 | Parameter
M-PRM-2 | model | active | 0.21.1 r1 | ARCH.2 | Parameter set and variant
M-PRT-1 | model | active | 0.21.1 r1 | ARCH.2 | Printer profile and plate
M-SKT-1 | model | active | 0.21.4 r7 | ARCH.2 | Sketch
M-STOCK-1 | model | active | 0.21.4 r3 | ARCH.2 | Stock material
R-APP-001 | requirements | active | 0.3.4 r1 | REQ.APP | Every change is a versioned command
R-APP-002 | requirements | active | 0.4.5 r2 | REQ.APP | Undo and redo without a limit
R-APP-003 | requirements | active | 0.5.0 r2 | REQ.APP | C interface, version 0
R-APP-004 | requirements | active | 0.20.11 r2 | REQ.APP | The .hackcad file
R-APP-005 | requirements | active | 0.4.2 r1 | REQ.APP | Saving is stable, complete and safe
R-APP-006 | requirements | active | 0.4.5 r2 | REQ.APP | Old and newer files open
R-APP-007 | requirements | active | 0.21.4 r6 | REQ.APP | Autosave
R-APP-008 | requirements | active | 0.4.2 r1 | REQ.APP | Crash recovery by replay
R-APP-009 | requirements | active | 0.4.4 r1 | REQ.APP | Project units and how values are shown
R-APP-010 | requirements | active | 0.2.0 r0 | REQ.APP | Type a length in any unit
R-APP-011 | requirements | active | 0.15.2 r2 | REQ.APP | Save, close and the status bar
R-APP-012 | requirements | active | 0.2.0 r0 | REQ.APP | Build a problem report
R-APP-013 | requirements | active | 0.8.6 r1 | REQ.APP | Send the report to GitHub
R-APP-014 | requirements | active | 0.2.0 r0 | REQ.APP | Tester token and the report form
R-APP-015 | requirements | active | 0.21.1 r1 | REQ.APP | Recent projects and starter templates
R-APP-016 | requirements | active | 0.20.18 r2 | REQ.APP | Hint bar and first actions
R-APP-017 | requirements | active | 0.20.13 r1 | REQ.APP | Error coach
R-APP-018 | requirements | active | 0.2.0 r0 | REQ.APP | Installers for each system
R-APP-019 | requirements | active | 0.2.0 r0 | REQ.APP | Library and update packages are verified
R-APP-020 | requirements | active | 0.21.0 r1 | REQ.APP | Works offline and sends nothing unasked
R-APP-021 | requirements | active | pending r1 | REQ.APP | Tutorial engine
R-APP-022 | requirements | active | pending r1 | REQ.APP | A 10-minute tutorial for each project type
R-APP-023 | requirements | active | pending r1 | REQ.APP | Hints for eccentric spacers and belt tension
R-APP-024 | requirements | active | 0.21.0 r1 | REQ.APP | Speed on the hardware floor
R-APP-025 | requirements | active | 0.21.0 r1 | REQ.APP | Everything from the keyboard, announced to screen readers
R-APP-026 | requirements | active | pending r4 | REQ.APP | Scale, themes, contrast and motion
R-APP-027 | requirements | active | 0.21.0 r1 | REQ.APP | All wording can be translated
R-APP-028 | requirements | active | 0.19.2 r2 | REQ.APP | Rename a part, a sketch or a step in place
R-APP-029 | requirements | active | 0.19.2 r1 | REQ.APP | A Name field in Properties
R-APP-030 | requirements | active | 0.21.0 r0 | REQ.APP | Open the last autosave of a damaged file
R-APP-901 | requirements | active | 0.3.1 r1 | REQ.APP | One build description with pinned libraries
R-APP-902 | requirements | active | 0.2.0 r0 | REQ.APP | Core tests run with GoogleTest
R-APP-903 | requirements | active | 0.3.1 r1 | REQ.APP | Libraries are evaluated, recorded and licence-checked
R-APP-904 | requirements | active | 0.3.2 r1 | REQ.APP | Every push builds and tests on three systems
R-APP-905 | requirements | active | 0.2.0 r0 | REQ.APP | Memory checks, coverage and comment reports
R-APP-906 | requirements | active | 0.6.1 r2 | REQ.APP | Tutorial steps run as scripts in the real window
R-APP-907 | requirements | active | 0.6.1 r2 | REQ.APP | Window pictures are compared with accepted baselines
R-APP-908 | requirements | active | 0.10.15 r1 | REQ.APP | The core also builds for iPadOS and WebAssembly
R-APP-909 | requirements | active | 0.17.1 r1 | REQ.APP | Speed is measured on every change
R-APP-910 | requirements | active | 0.20.18 r1 | REQ.APP | Early releases are unsigned builds with an install note
R-APP-911 | requirements | active | 0.21.0 r2 | REQ.APP | Fast start on the slowest supported computer
R-APP-912 | requirements | active | 0.21.0 r1 | REQ.APP | Smooth view with large models
R-APP-913 | requirements | active | 0.2.0 r0 | REQ.APP | All nine tutorials pass from start to end
R-APP-914 | requirements | active | 0.2.0 r0 | REQ.APP | Finished tutorial projects ship in the gallery
R-APP-915 | requirements | active | 0.4.1 r1 | REQ.APP | Screens match their mockups
R-APP-916 | requirements | active | 0.6.0 r1 | REQ.APP | Test programs read the model with one read-only query
R-ASM-001 | requirements | active | 0.21.4 r1 | REQ.ASM | Instances of one source
R-ASM-002 | requirements | active | 0.2.0 r0 | REQ.ASM | Sub-assemblies
R-ASM-003 | requirements | active | 0.2.0 r0 | REQ.ASM | Large assemblies stay quick
R-ASM-004 | requirements | active | 0.21.4 r1 | REQ.ASM | Joint types and solving
R-ASM-005 | requirements | active | 0.2.0 r0 | REQ.ASM | Joint limits and dragging
R-ASM-006 | requirements | active | 0.21.4 r2 | REQ.ASM | Joint suggestions, automatic fixed joints and Make it move
R-ASM-007 | requirements | active | 0.2.0 r0 | REQ.ASM | An inserted mount is its own step
R-ASM-008 | requirements | active | pending r2 | REQ.ASM | Exploded view and build order
R-ASM-009 | requirements | active | pending r1 | REQ.ASM | Interference and tightest gap
R-ASM-010 | requirements | active | pending r4 | REQ.ASM | Bill of materials by process
R-ASM-011 | requirements | active | pending r1 | REQ.ASM | Positioning constraints for parts
R-ASM-012 | requirements | active | pending r1 | REQ.ASM | Placed, partly placed and free
R-CAM-001 | requirements | active | 0.21.4 r3 | REQ.CAM | Job, setup and operation records
R-CAM-002 | requirements | active | 0.21.4 r2 | REQ.CAM | The blank and the machine's travel
R-CAM-003 | requirements | active | pending r2 | REQ.CAM | Work zero, marker and explanations
R-CAM-004 | requirements | active | pending r4 | REQ.CAM | Machine profiles that ship with HackCAD
R-CAM-005 | requirements | active | 0.21.4 r1 | REQ.CAM | Tool library and the space's bits
R-CAM-006 | requirements | active | 0.21.4 r1 | REQ.CAM | Recommended bit with a reason
R-CAM-007 | requirements | active | 0.21.4 r3 | REQ.CAM | Feeds and speeds presets within the machine's limits
R-CAM-008 | requirements | active | 0.21.4 r1 | REQ.CAM | Missing bit, its consequence and renumbering
R-CAM-009 | requirements | active | pending r1 | REQ.CAM | Operations made from the model's features
R-CAM-010 | requirements | active | pending r1 | REQ.CAM | Pocket toolpaths
R-CAM-011 | requirements | active | pending r1 | REQ.CAM | Outline cuts with holding tabs
R-CAM-012 | requirements | active | 0.2.0 r0 | REQ.CAM | Toolpaths keep up with the model
R-CAM-013 | requirements | active | pending r1 | REQ.CAM | Hole operations from the hole's type
R-CAM-014 | requirements | active | pending r1 | REQ.CAM | Countersink, engrave and V-carve
R-CAM-015 | requirements | active | pending r1 | REQ.CAM | Facing
R-CAM-016 | requirements | active | pending r1 | REQ.CAM | Operation names explain themselves
R-CAM-017 | requirements | active | pending r1 | REQ.CAM | Flipped setup on registration pins
R-CAM-018 | requirements | active | pending r1 | REQ.CAM | Flip animation and flip wording
R-CAM-019 | requirements | active | pending r1 | REQ.CAM | Export a side with layers by depth
R-CAM-020 | requirements | active | pending r3 | REQ.CAM | Simulation finds what could go wrong
R-CAM-021 | requirements | active | pending r1 | REQ.CAM | Simulation playback and run time
R-CAM-022 | requirements | active | pending r3 | REQ.CAM | Workholding and grip check
R-CAM-023 | requirements | active | pending r3 | REQ.CAM | Nothing unsafe can be posted
R-CAM-024 | requirements | active | pending r2 | REQ.CAM | Motion rules in every G-code file
R-CAM-025 | requirements | active | pending r4 | REQ.CAM | Dialect templates and the file's summary
R-CAM-026 | requirements | active | pending r2 | REQ.CAM | Bit changes follow the machine's profile
R-CAM-027 | requirements | active | pending r2 | REQ.CAM | Dry run on by default for a first job
R-CAM-028 | requirements | active | pending r2 | REQ.CAM | One-page setup sheet
R-CAM-029 | requirements | active | pending r2 | REQ.CAM | Guided setup of an unknown machine
R-CAM-030 | requirements | active | pending r5 | REQ.CAM | Air-cut test and corrections
R-CAM-031 | requirements | active | pending r2 | REQ.CAM | Grayscale image to relief body
R-CAM-032 | requirements | active | pending r2 | REQ.CAM | Depth map from a model or mesh
R-CAM-033 | requirements | active | 0.2.0 r0 | REQ.CAM | Relief roughing and finishing
R-CAM-034 | requirements | active | 0.2.0 r0 | REQ.CAM | Lost detail and relief calculation time
R-CAM-035 | requirements | active | pending r5 | REQ.CAM | Isolation cuts around copper
R-CAM-036 | requirements | active | pending r6 | REQ.CAM | Board sequence: drilling, flip and outline
R-CAM-037 | requirements | active | pending r6 | REQ.CAM | Height map for shallow cuts
R-CAM-038 | requirements | active | pending r3 | REQ.CAM | Mill this board
R-CAM-039 | requirements | active | 0.2.0 r0 | REQ.CAM | Touching nets block posting
R-CAM-040 | requirements | active | pending r5 | REQ.CAM | One place from which a depth counts
R-DRW-001 | requirements | active | 0.21.0 r3 | REQ.DRW | Sheets, projection and scale
R-DRW-002 | requirements | active | 0.2.0 r0 | REQ.DRW | Projected views with hidden lines
R-DRW-003 | requirements | active | 0.21.0 r2 | REQ.DRW | Title block and sheets that follow the model
R-DRW-004 | requirements | active | 0.21.0 r1 | REQ.DRW | Dimensions by clicking edges
R-DRW-005 | requirements | active | 0.2.0 r0 | REQ.DRW | Import model dimensions
R-DRW-006 | requirements | active | 0.21.0 r1 | REQ.DRW | Section and detail views on sheets
R-DRW-007 | requirements | active | 0.21.0 r1 | REQ.DRW | Suggest a section for hidden depths
R-DRW-008 | requirements | active | 0.21.4 r3 | REQ.DRW | Hole table
R-DRW-009 | requirements | active | 0.21.0 r2 | REQ.DRW | Hole and thread callouts
R-DRW-010 | requirements | active | 0.21.4 r1 | REQ.DRW | General tolerance block and finish symbols
R-DRW-011 | requirements | active | 0.21.4 r1 | REQ.DRW | Datums and basic geometric tolerances
R-DRW-012 | requirements | active | 0.21.0 r0 | REQ.DRW | Add a view to a sheet
R-DRW-013 | requirements | active | 0.21.0 r0 | REQ.DRW | Notes on a sheet
R-DRW-014 | requirements | active | 0.21.0 r0 | REQ.DRW | Pictures of the sheets in the sheet list
R-ELEC-001 | requirements | active | 0.20.18 r2 | REQ.ELEC | Project netlist
R-ELEC-002 | requirements | active | 0.20.18 r1 | REQ.ELEC | Circuit export for HackBench
R-ELEC-003 | requirements | active | pending r2 | REQ.ELEC | Proto board types and their joined holes
R-ELEC-004 | requirements | active | pending r2 | REQ.ELEC | Placing parts on the holes
R-ELEC-005 | requirements | active | pending r3 | REQ.ELEC | Joined holes shown on hover
R-ELEC-006 | requirements | active | pending r1 | REQ.ELEC | Wires, solder bridges and strip cuts
R-ELEC-007 | requirements | active | 0.2.0 r0 | REQ.ELEC | Open connections and the next wire
R-ELEC-008 | requirements | active | 0.21.4 r1 | REQ.ELEC | Board outline, layers and parts
R-ELEC-009 | requirements | active | 0.21.4 r1 | REQ.ELEC | Trace rules from the milling bit
R-ELEC-010 | requirements | active | 0.21.4 r1 | REQ.ELEC | Hand-drawn traces and the board design check
R-ELEC-011 | requirements | active | pending r2 | REQ.ELEC | Board to 3D
R-ELEC-012 | requirements | active | pending r2 | REQ.ELEC | Route assist
R-ELEC-013 | requirements | active | pending r2 | REQ.ELEC | Controller template and the KiCad suggestion
R-ELEC-014 | requirements | active | pending r1 | REQ.ELEC | Three views of one netlist
R-ELEC-015 | requirements | active | pending r1 | REQ.ELEC | First schematic from the netlist
R-ELEC-016 | requirements | active | pending r4 | REQ.ELEC | Mill this board
R-ELEC-017 | requirements | active | pending r1 | REQ.ELEC | Promote a breadboard
R-ELEC-018 | requirements | active | pending r1 | REQ.ELEC | Jumpers
R-ELEC-019 | requirements | active | 0.2.0 r0 | REQ.ELEC | Auto-placement spike: evidence before auto layout
R-ELEC-020 | requirements | active | pending r3 | REQ.ELEC | Link a KiCad board
R-ELEC-021 | requirements | active | pending r1 | REQ.ELEC | Reload a linked board when its file changes
R-ELEC-022 | requirements | active | pending r1 | REQ.ELEC | Make a copy of a linked board
R-ELEC-023 | requirements | active | pending r1 | REQ.ELEC | Electronics modules and their standoffs
R-ELEC-024 | requirements | active | pending r2 | REQ.ELEC | Mounting plate for several modules
R-ELEC-025 | requirements | active | pending r2 | REQ.ELEC | Reference board typed from measurements
R-ELEC-026 | requirements | active | pending r1 | REQ.ELEC | Enclosure from a board
R-ELEC-027 | requirements | active | pending r1 | REQ.ELEC | Port openings, finger notch and vents
R-ELEC-028 | requirements | active | pending r1 | REQ.ELEC | Openings for buttons and sticks, with the stack-up section
R-ELEC-029 | requirements | active | pending r2 | REQ.ELEC | Case outline ghost and Place from case
R-ELEC-030 | requirements | active | pending r1 | REQ.ELEC | Handheld sample project
R-ELEC-031 | requirements | active | pending r1 | REQ.ELEC | Wiring list with lengths
R-ELEC-032 | requirements | active | pending r1 | REQ.ELEC | Pin map, presets and the automatic ADC
R-ELEC-033 | requirements | active | pending r1 | REQ.ELEC | Paste a pin list and export an Arduino header
R-ELEC-034 | requirements | active | 0.2.0 r0 | REQ.ELEC | Machine config export
R-ELEC-035 | requirements | active | pending r1 | REQ.ELEC | E-stop safety rule and the electronics design check
R-ELEC-036 | requirements | active | pending r2 | REQ.ELEC | Battery pocket and checklist
R-ELEC-037 | requirements | active | pending r1 | REQ.ELEC | Cables, cable path and cable chain
R-ELEC-038 | requirements | active | pending r1 | REQ.ELEC | Display picture area and Measure my display
R-ELEC-039 | requirements | active | pending r2 | REQ.ELEC | Board from a photo
R-ELEC-040 | requirements | active | 0.2.0 r0 | REQ.ELEC | Automatic placement
R-ELEC-041 | requirements | active | 0.3.0 r1 | REQ.ELEC | Automatic single-sided routing with jumpers
R-ELEC-042 | requirements | active | 0.2.0 r0 | REQ.ELEC | Layout result card and connection counts
R-ELEC-043 | requirements | active | 0.2.0 r0 | REQ.ELEC | Traces follow a part as it moves
R-ELEC-044 | requirements | active | 0.2.0 r0 | REQ.ELEC | Overlap marks and the fix chip
R-ELEC-045 | requirements | active | pending r1 | REQ.ELEC | Show as breadboard
R-ELEC-046 | requirements | active | pending r2 | REQ.ELEC | Schematic layout, tidying and symbol styles
R-ELEC-047 | requirements | active | pending r1 | REQ.ELEC | Printable build sheet
R-FAB-001 | requirements | active | 0.21.3 r2 | REQ.FAB | A process on every body
R-FAB-002 | requirements | active | 0.21.4 r4 | REQ.FAB | Reference bodies stay out of everything that is made
R-FAB-003 | requirements | active | pending r4 | REQ.FAB | Export by process
R-FAB-004 | requirements | active | 0.2.0 r0 | REQ.FAB | Filter the model tree by process
R-FEAT-001 | requirements | active | 0.3.3 r1 | REQ.FEAT | Extrude a profile and make its mesh
R-FEAT-002 | requirements | active | 0.19.8 r3 | REQ.FEAT | Extrude regions with direction, start, taper and operation
R-FEAT-003 | requirements | active | 0.10.35 r1 | REQ.FEAT | Push or pull a face and record it as a step
R-FEAT-004 | requirements | active | 0.10.35 r1 | REQ.FEAT | Offer to take the matching regions too
R-FEAT-005 | requirements | active | 0.14.10 r2 | REQ.FEAT | Revolve a profile
R-FEAT-006 | requirements | active | 0.12.4 r1 | REQ.FEAT | Sweep a profile along a path, also on a curved face
R-FEAT-007 | requirements | active | 0.12.4 r1 | REQ.FEAT | Blend two or more profiles with a loft
R-FEAT-008 | requirements | active | 0.2.0 r0 | REQ.FEAT | Compute previews fast against cached results
R-FEAT-009 | requirements | active | 0.2.0 r0 | REQ.FEAT | Show a ghost while dragging or typing
R-FEAT-010 | requirements | active | 0.14.4 r1 | REQ.FEAT | Fillet edges in groups
R-FEAT-011 | requirements | active | 0.14.4 r1 | REQ.FEAT | Chamfer by distance, two distances or angle
R-FEAT-012 | requirements | active | 0.14.4 r1 | REQ.FEAT | Blend corners smoothly
R-FEAT-013 | requirements | active | 0.19.11 r1 | REQ.FEAT | Hollow a body
R-FEAT-014 | requirements | active | 0.19.11 r1 | REQ.FEAT | Make a shell with two layers
R-FEAT-015 | requirements | active | 0.2.0 r0 | REQ.FEAT | Add draft to faces
R-FEAT-016 | requirements | active | 0.21.4 r2 | REQ.FEAT | Make holes by screw or insert
R-FEAT-017 | requirements | active | 0.14.3 r1 | REQ.FEAT | Show or model threads
R-FEAT-018 | requirements | active | 0.14.5 r1 | REQ.FEAT | Repeat steps or bodies in a line, a circle or along a path
R-FEAT-019 | requirements | active | 0.20.10 r3 | REQ.FEAT | Mirror a step or body and keep it linked
R-FEAT-020 | requirements | active | 0.14.5 r1 | REQ.FEAT | Make an idler end from a mirrored motor mount
R-FEAT-021 | requirements | active | 0.2.0 r0 | REQ.FEAT | Split a body with pins, dovetails or screw bosses
R-FEAT-022 | requirements | active | 0.2.0 r0 | REQ.FEAT | Make a two-part enclosure in one go
R-FEAT-023 | requirements | active | 0.19.13 r1 | REQ.FEAT | Size a hole from the part and a named fit
R-FEAT-024 | requirements | active | 0.19.13 r1 | REQ.FEAT | Cut a socket shaped like the part it holds
R-FEAT-025 | requirements | active | 0.19.13 r1 | REQ.FEAT | Show the gap and test a fit before the long print
R-FEAT-026 | requirements | active | 0.19.15 r1 | REQ.FEAT | Run a profile around picked edges
R-FEAT-027 | requirements | active | pending r4 | REQ.FEAT | Put a drawing on a face at an exact size
R-FEAT-028 | requirements | active | 0.21.4 r1 | REQ.FEAT | Raise or engrave text and artwork
R-FEAT-029 | requirements | active | 0.21.4 r1 | REQ.FEAT | Engrave scales and the router-table fence scale
R-FEAT-030 | requirements | active | 0.21.0 r3 | REQ.FEAT | Join two bodies with snap fits
R-FEAT-031 | requirements | active | 0.20.18 r2 | REQ.FEAT | Join two bodies with a living hinge
R-FEAT-032 | requirements | active | 0.20.18 r2 | REQ.FEAT | Print a zigzag spring in place
R-FEAT-033 | requirements | active | 0.2.0 r0 | REQ.FEAT | Close an opening with a light diffuser
R-FEAT-034 | requirements | active | 0.21.0 r1 | REQ.FEAT | Add a lip and groove to halves that are already split
R-FEAT-035 | requirements | active | 0.14.5 r1 | REQ.FEAT | Combine bodies in a part
R-HIST-001 | requirements | active | 0.10.11 r1 | REQ.HIST | Rebuild from the first changed step, reusing cached results
R-HIST-002 | requirements | active | 0.10.15 r2 | REQ.HIST | Rebuild in the background and drop outdated jobs
R-HIST-003 | requirements | active | 0.10.11 r1 | REQ.HIST | Contain failures and keep the last good model
R-HIST-004 | requirements | active | 0.17.2 r2 | REQ.HIST | Name faces and edges by how they were made
R-HIST-005 | requirements | active | 0.19.8 r2 | REQ.HIST | Find each reference again after a rebuild, or say that it is a guess
R-HIST-006 | requirements | active | 0.19.8 r3 | REQ.HIST | Repair a lost or likely reference
R-HIST-007 | requirements | active | 0.10.14 r1 | REQ.HIST | Test naming on a corpus of real models
R-HIST-008 | requirements | active | pending r1 | REQ.HIST | Show the history and roll it back
R-HIST-009 | requirements | active | 0.2.0 r0 | REQ.HIST | Reorder and suppress steps
R-HIST-010 | requirements | active | 0.21.4 r1 | REQ.HIST | Explain a failed step and offer fixes that work
R-HIST-011 | requirements | active | 0.21.4 r4 | REQ.HIST | Draw a picture of every step
R-HIST-012 | requirements | active | 0.10.38 r1 | REQ.HIST | Enlarge a step and compare it side by side
R-HIST-013 | requirements | active | pending r1 | REQ.HIST | Say which step is being edited and offer the way back
R-HIST-014 | requirements | active | 0.17.2 r2 | REQ.HIST | List the steps built on an open sketch
R-HIST-015 | requirements | active | 0.2.0 r0 | REQ.HIST | List the steps that made a face
R-HIST-016 | requirements | active | 0.19.10 r2 | REQ.HIST | Show the finished part while its sketch is edited
R-HIST-017 | requirements | active | 0.19.10 r1 | REQ.HIST | Rebuild on release when a part is heavy
R-LIB-001 | requirements | active | 0.20.18 r2 | REQ.LIB | Store library parts as data only
R-LIB-002 | requirements | active | 0.21.0 r3 | REQ.LIB | Find parts in the Library rail
R-LIB-003 | requirements | active | 0.20.11 r1 | REQ.LIB | Ship a starter set for 3D printing
R-LIB-004 | requirements | active | 0.21.2 r1 | REQ.LIB | Insert a part as Reference, Part or Footprint
R-LIB-005 | requirements | active | 0.2.0 r0 | REQ.LIB | Snap a dragged part into place and propose how it joins
R-LIB-006 | requirements | active | 0.21.1 r1 | REQ.LIB | Cut a part's footprint into its host
R-LIB-007 | requirements | active | 0.21.0 r1 | REQ.LIB | Keep built-in, space and own libraries side by side
R-LIB-008 | requirements | active | 0.21.0 r2 | REQ.LIB | Approve parts for the space library
R-LIB-009 | requirements | active | 0.2.0 r0 | REQ.LIB | Publish a part with open and locked settings
R-LIB-010 | requirements | active | 0.2.0 r0 | REQ.LIB | Show the owner, take suggestions, and ship the Gridfinity sizes
R-LIB-011 | requirements | active | 0.21.1 r2 | REQ.LIB | Publish a project as a sample and start from it
R-LIB-012 | requirements | active | 0.21.0 r1 | REQ.LIB | Insert the space's machines with their travel
R-LIB-013 | requirements | active | 0.2.0 r0 | REQ.LIB | Show the cut while dragging and the mode in the tree
R-LIB-014 | requirements | active | 0.21.0 r1 | REQ.LIB | Fill the Motion and Profiles shelves
R-LIB-015 | requirements | active | pending r2 | REQ.LIB | Repeat an inserted part together with its holes
R-LIB-016 | requirements | active | 0.21.4 r1 | REQ.LIB | Router bases by model, or measured by the member
R-LIB-017 | requirements | active | pending r1 | REQ.LIB | Electronics modules with real holes and ports
R-LIB-018 | requirements | active | pending r1 | REQ.LIB | The shape of a library part, seen from a side
R-LIB-019 | requirements | active | 0.21.1 r1 | REQ.LIB | Bring a library part's shape into the open sketch
R-MACH-001 | requirements | active | 0.21.4 r1 | REQ.MACH | Metal stock library
R-MACH-002 | requirements | active | 0.21.4 r2 | REQ.MACH | Tolerances on dimensions
R-MACH-003 | requirements | active | 0.21.4 r1 | REQ.MACH | ISO 286 fits
R-MACH-004 | requirements | active | 0.21.4 r1 | REQ.MACH | Threads and tap drills
R-MACH-005 | requirements | active | 0.21.4 r1 | REQ.MACH | Clearance holes, counterbores and countersinks
R-MACH-006 | requirements | active | 0.2.0 r0 | REQ.MACH | Mark faces as machined
R-MACH-007 | requirements | active | 0.2.0 r0 | REQ.MACH | Pattern linked to the finished part, in three states
R-MACH-008 | requirements | active | 0.2.0 r0 | REQ.MACH | Shrink from a sourced list
R-MACH-009 | requirements | active | 0.2.0 r0 | REQ.MACH | Mirror warning and casting title block
R-MACH-010 | requirements | active | 0.2.0 r0 | REQ.MACH | Draft check and draft
R-MACH-011 | requirements | active | 0.2.0 r0 | REQ.MACH | Machining allowance and core check
R-MOT-001 | requirements | active | pending r1 | REQ.MOT | Links between joints
R-MOT-002 | requirements | active | pending r1 | REQ.MOT | Drive a joint with a motor
R-MOT-003 | requirements | active | pending r1 | REQ.MOT | Gear pair from a ratio and a tooth size
R-MOT-004 | requirements | active | 0.2.0 r0 | REQ.MOT | Gear geometry, joints made with it, and mesh check
R-MOT-005 | requirements | active | 0.2.0 r0 | REQ.MOT | Drive this gear
R-MOT-006 | requirements | active | pending r1 | REQ.MOT | Belt drive with real lengths
R-MOT-007 | requirements | active | pending r1 | REQ.MOT | Snap a motor to a rail end
R-MOT-008 | requirements | active | pending r1 | REQ.MOT | Motion study with plot and scrubber
R-MOT-009 | requirements | active | pending r1 | REQ.MOT | Collisions and tight clearances during motion
R-MOT-010 | requirements | active | pending r1 | REQ.MOT | Test full travel and Press buttons
R-MOT-011 | requirements | active | 0.2.0 r0 | REQ.MOT | Linkage sketch with a live check
R-MOT-012 | requirements | active | 0.2.0 r0 | REQ.MOT | Suggest lengths and Make links
R-MOT-013 | requirements | active | 0.2.0 r0 | REQ.MOT | Mirror a mechanism
R-MOT-014 | requirements | active | 0.2.0 r0 | REQ.MOT | Cam, bevel and worm generators
R-MOT-015 | requirements | active | pending r1 | REQ.MOT | Moving weight against the spring range
R-PRM-001 | requirements | active | 0.10.35 r2 | REQ.PRM | Names, values and formulas
R-PRM-002 | requirements | active | 0.2.0 r0 | REQ.PRM | Units mix freely
R-PRM-003 | requirements | active | 0.8.6 r3 | REQ.PRM | Values follow each other, and loops are refused
R-PRM-004 | requirements | active | 0.2.0 r0 | REQ.PRM | Rename and delete without breaking uses
R-PRM-005 | requirements | active | 0.10.10 r1 | REQ.PRM | The Parameters panel
R-PRM-006 | requirements | active | 0.10.10 r1 | REQ.PRM | Type a name in any number field
R-PRM-007 | requirements | active | 0.2.0 r0 | REQ.PRM | Make a parameter from sizes that exist already
R-PRM-008 | requirements | active | 0.2.0 r0 | REQ.PRM | A named value shows its name, its number and its uses
R-PRM-009 | requirements | active | 0.9.1 r1 | REQ.PRM | Project and part scopes
R-PRM-010 | requirements | active | 0.21.3 r3 | REQ.PRM | Printer, material and library values
R-PRM-011 | requirements | active | 0.9.1 r1 | REQ.PRM | Copy a set of parameters between projects
R-PRM-012 | requirements | active | 0.19.14 r1 | REQ.PRM | A condition switches a feature on and off
R-PRM-013 | requirements | active | 0.19.14 r1 | REQ.PRM | The Condition row and the greyed step
R-PRM-014 | requirements | active | 0.2.0 r0 | REQ.PRM | A table of variants
R-PRM-015 | requirements | active | 0.21.0 r1 | REQ.PRM | See a variant, or all of them
R-PRM-016 | requirements | active | 0.2.0 r0 | REQ.PRM | Export every variant with names built from its values
R-PRT-001 | requirements | active | 0.20.1 r1 | REQ.PRT | Printer profiles and the two that ship
R-PRT-002 | requirements | active | 0.20.1 r1 | REQ.PRT | Printer clearances by name
R-PRT-003 | requirements | active | 0.21.2 r2 | REQ.PRT | Bed check
R-PRT-004 | requirements | active | 0.21.0 r1 | REQ.PRT | Filament slot per body and face
R-PRT-005 | requirements | active | pending r1 | REQ.PRT | Filament list with grams
R-PRT-006 | requirements | active | 0.2.0 r0 | REQ.PRT | Orientation candidates side by side
R-PRT-007 | requirements | active | 0.2.0 r0 | REQ.PRT | Support check
R-PRT-008 | requirements | active | pending r1 | REQ.PRT | Plate packing by quantity
R-PRT-009 | requirements | active | 0.2.0 r0 | REQ.PRT | The Print tab
R-SKT-001 | requirements | active | 0.2.0 r0 | REQ.SKT | Sketch entities and geometric rules are solved
R-SKT-002 | requirements | active | 0.8.0 r1 | REQ.SKT | The solver reports what is still free
R-SKT-003 | requirements | active | 0.2.0 r0 | REQ.SKT | Dragging moves geometry only where its rules allow
R-SKT-004 | requirements | active | 0.17.1 r4 | REQ.SKT | A 200-entity sketch solves within one frame
R-SKT-005 | requirements | active | 0.8.11 r1 | REQ.SKT | A sketch attaches to a plane or to any flat face
R-SKT-006 | requirements | active | pending r4 | REQ.SKT | A sketch follows its face and survives losing it
R-SKT-007 | requirements | active | 0.2.0 r0 | REQ.SKT | Unsuitable faces lead to an offer, not a refusal
R-SKT-008 | requirements | active | 0.8.12 r1 | REQ.SKT | Draw lines, arcs, circles and rectangles
R-SKT-009 | requirements | active | 0.8.12 r1 | REQ.SKT | Draw slots, polygons and ellipses
R-SKT-010 | requirements | active | pending r2 | REQ.SKT | Obvious rules are added while drawing
R-SKT-011 | requirements | active | 0.8.12 r1 | REQ.SKT | Closed outlines become regions
R-SKT-012 | requirements | active | 0.10.1 r2 | REQ.SKT | Splines and rounded sketch corners
R-SKT-013 | requirements | active | 0.9.3 r1 | REQ.SKT | Offset, trim and extend
R-SKT-014 | requirements | active | 0.21.4 r3 | REQ.SKT | Mirrored and patterned shapes follow the original
R-SKT-015 | requirements | active | 0.2.0 r0 | REQ.SKT | Enter and leave sketch mode
R-SKT-016 | requirements | active | 0.10.4 r1 | REQ.SKT | The sketch shows free, defined and in conflict
R-SKT-017 | requirements | active | 0.2.0 r0 | REQ.SKT | Every rule is listed in plain words
R-SKT-018 | requirements | active | 0.2.0 r0 | REQ.SKT | Rule marks beside the geometry can be filtered and hidden
R-SKT-019 | requirements | active | 0.2.0 r0 | REQ.SKT | Only the rules that fit the selection are offered
R-SKT-020 | requirements | active | 0.2.0 r0 | REQ.SKT | Arrows show how free geometry can move
R-SKT-021 | requirements | active | 0.2.0 r0 | REQ.SKT | The status bar names what is missing
R-SKT-022 | requirements | active | 0.2.0 r0 | REQ.SKT | Lock position in one step
R-SKT-023 | requirements | active | 0.14.7 r7 | REQ.SKT | A clash is explained before anything changes
R-SKT-024 | requirements | active | 0.12.6 r5 | REQ.SKT | Three ways out of a clash
R-SKT-025 | requirements | active | 0.10.15 r2 | REQ.SKT | Rules that are already implied are dropped
R-SKT-026 | requirements | active | pending r3 | REQ.SKT | Project edges and faces into a sketch, linked
R-SKT-027 | requirements | active | 0.10.9 r1 | REQ.SKT | Projected geometry outlives its source
R-SKT-028 | requirements | active | 0.10.15 r1 | REQ.SKT | One Dimension tool picks the kind from the clicks
R-SKT-029 | requirements | active | 0.2.0 r0 | REQ.SKT | All four angles are shown before one is placed
R-SKT-030 | requirements | active | 0.2.0 r0 | REQ.SKT | Distances to a slot go to its centre line
R-SKT-031 | requirements | active | 0.10.27 r3 | REQ.SKT | Driving and reference dimensions
R-SKT-032 | requirements | active | 0.10.34 r1 | REQ.SKT | Dimensions are laid out like a technical drawing
R-SKT-033 | requirements | active | 0.10.34 r1 | REQ.SKT | Guided and Standard dimension labels
R-SKT-034 | requirements | active | pending r2 | REQ.SKT | Corner groups: one value for many corners
R-SKT-035 | requirements | active | 0.10.36 r1 | REQ.SKT | The Corners panel and the corner badges
R-SKT-036 | requirements | active | 0.10.36 r1 | REQ.SKT | A corner that is too large names the largest that fits
R-SKT-037 | requirements | active | 0.17.2 r2 | REQ.SKT | Pick a part's named features to project
R-SKT-038 | requirements | active | 0.20.12 r3 | REQ.SKT | The Sketches panel lists every sketch
R-SKT-039 | requirements | active | 0.20.12 r1 | REQ.SKT | Use a sketch again as an independent copy
R-SKT-040 | requirements | active | 0.21.0 r1 | REQ.SKT | Add to this sketch, or show as reference: always asked
R-SKT-041 | requirements | active | pending r3 | REQ.SKT | Reference overlays line up but never join in
R-SKT-042 | requirements | active | 0.21.4 r1 | REQ.SKT | Text in a sketch becomes outlines
R-SKT-043 | requirements | active | pending r1 | REQ.SKT | Linked sketches follow their source
R-SKT-044 | requirements | active | pending r2 | REQ.SKT | Links cannot loop, and shared sketches are not deleted by accident
R-SKT-045 | requirements | active | pending r1 | REQ.SKT | One interface sketch shapes both sides of a join
R-SKT-046 | requirements | active | 0.12.7 r2 | REQ.SKT | Marks and size labels give way where the sketch is too small to read
R-SKT-047 | requirements | active | 0.18.0 r8 | REQ.SKT | A selected sketch is drawn in place in the 3D view
R-SKT-048 | requirements | active | 0.12.1 r1 | REQ.SKT | Bodies can be hidden while a sketch is open
R-SKT-049 | requirements | active | 0.14.7 r1 | REQ.SKT | The Dimension tool never places a size twice
R-SKT-050 | requirements | active | 0.13.0 r0 | REQ.SKT | A hovered rule stands out from the rest of the sketch
R-SKT-051 | requirements | active | 0.13.0 r0 | REQ.SKT | Sketch on an origin plane without selecting one first
R-SKT-052 | requirements | active | 0.21.0 r2 | REQ.SKT | A polygon keeps its number of sides and width
R-SKT-053 | requirements | active | 0.18.0 r0 | REQ.SKT | The value fields show that they take typing
R-SKT-054 | requirements | active | 0.20.2 r1 | REQ.SKT | Axes stay visible while a sketch is open
R-SKT-055 | requirements | active | 0.20.3 r1 | REQ.SKT | Rulers along the edges of the sketch view
R-SKT-056 | requirements | active | 0.20.4 r1 | REQ.SKT | A sketch has an origin that the member can set
R-SKT-057 | requirements | active | 0.21.0 r0 | REQ.SKT | Only the sketch can be picked while it is open
R-SKT-058 | requirements | active | 0.21.1 r1 | REQ.SKT | A polygon can be turned after it is drawn
R-TYPE-001 | requirements | active | 0.21.4 r6 | REQ.TYPE | The four built-in project types
R-TYPE-002 | requirements | active | 0.8.6 r3 | REQ.TYPE | Space profiles override built-in ones
R-TYPE-003 | requirements | active | 0.2.0 r0 | REQ.TYPE | Create a project on the start screen
R-TYPE-004 | requirements | active | 0.10.11 r2 | REQ.TYPE | Main window with fixed regions
R-TYPE-005 | requirements | active | 0.2.0 r0 | REQ.TYPE | Workspace tabs keep everything
R-TYPE-006 | requirements | active | pending r3 | REQ.TYPE | Toolbar: tool sets and selection
R-TYPE-007 | requirements | active | 0.21.2 r1 | REQ.TYPE | Change the type, add tool sets, show all tools
R-TYPE-008 | requirements | active | 0.7.1 r1 | REQ.TYPE | Command search
R-TYPE-009 | requirements | active | 0.2.0 r0 | REQ.TYPE | Guided mode belongs to the member
R-TYPE-010 | requirements | active | 0.2.0 r0 | REQ.TYPE | When the Print tab appears
R-TYPE-011 | requirements | active | 0.12.0 r2 | REQ.TYPE | Show or hide toolbar pictures
R-TYPE-012 | requirements | active | 0.11.1 r1 | REQ.TYPE | One picture per tool
R-TYPE-013 | requirements | active | pending r2 | REQ.TYPE | Step cards
R-TYPE-014 | requirements | active | pending r1 | REQ.TYPE | Hints fade with success
R-TYPE-015 | requirements | active | 0.17.2 r3 | REQ.TYPE | Shrink groups of the Show all tools bar
R-TYPE-016 | requirements | active | 0.8.3 r1 | REQ.TYPE | Readable toolbar text
R-TYPE-017 | requirements | active | 0.21.4 r9 | REQ.TYPE | Common tools in every project type
R-VIEW-001 | requirements | active | 0.4.3 r1 | REQ.VIEW | Draw the model in the window
R-VIEW-002 | requirements | active | 0.21.4 r11 | REQ.VIEW | Move the camera
R-VIEW-003 | requirements | active | pending r4 | REQ.VIEW | Highlight and select
R-VIEW-004 | requirements | active | 0.10.12 r1 | REQ.VIEW | Labelled bottom view
R-VIEW-005 | requirements | active | 0.21.1 r2 | REQ.VIEW | Status block
R-VIEW-006 | requirements | active | 0.21.1 r2 | REQ.VIEW | Section view in the viewport
R-VIEW-007 | requirements | active | 0.21.4 r4 | REQ.VIEW | Display modes
R-VIEW-008 | requirements | active | 0.21.4 r1 | REQ.VIEW | See-through parts in front of the selection
R-VIEW-009 | requirements | active | 0.2.0 r0 | REQ.VIEW | Appearance materials
R-VIEW-010 | requirements | active | 0.2.0 r0 | REQ.VIEW | Show print colours or materials
R-VIEW-011 | requirements | active | 0.14.2 r1 | REQ.VIEW | Exact measurements between picked geometry
R-VIEW-012 | requirements | active | 0.14.2 r1 | REQ.VIEW | Measure tool
R-VIEW-013 | requirements | active | 0.9.0 r2 | REQ.VIEW | Pan and Orbit buttons
R-VIEW-014 | requirements | active | 0.9.0 r2 | REQ.VIEW | Axis widget and free rotation
R-VIEW-015 | requirements | active | 0.10.1 r3 | REQ.VIEW | Icon buttons under the corner widget
R-VIEW-016 | requirements | active | 0.14.6 r1 | REQ.VIEW | A grid on the ground plane shows the size of things
R-VIEW-017 | requirements | active | 0.19.0 r0 | REQ.VIEW | Bring a chosen step into view
R-VIEW-018 | requirements | active | 0.19.0 r0 | REQ.VIEW | Bring into view on demand, and turn the automatic move off
R-WOOD-001 | requirements | active | 0.21.4 r3 | REQ.WOOD | Lumber and sheet stock with true sizes
R-WOOD-002 | requirements | active | 0.21.3 r2 | REQ.WOOD | Use a stock in a project
R-WOOD-003 | requirements | active | 0.21.3 r3 | REQ.WOOD | Cut a part from stock
R-WOOD-004 | requirements | active | 0.21.2 r1 | REQ.WOOD | Grain direction and the space's saw
R-WOOD-005 | requirements | active | 0.21.3 r2 | REQ.WOOD | Dado, rabbet and box joints
R-WOOD-006 | requirements | active | 0.21.4 r2 | REQ.WOOD | Mortise and tenon, dowels and pocket holes
R-WOOD-007 | requirements | active | 0.21.4 r3 | REQ.WOOD | Point out parts that a joint made longer
R-WOOD-008 | requirements | active | 0.21.3 r2 | REQ.WOOD | Cabinet from its outside size
R-WOOD-009 | requirements | active | 0.21.3 r2 | REQ.WOOD | Drawers for an opening
R-WOOD-010 | requirements | active | 0.21.2 r1 | REQ.WOOD | Panel from boards
R-WOOD-011 | requirements | active | 0.21.3 r2 | REQ.WOOD | Test fit
R-WOOD-012 | requirements | active | 0.21.3 r2 | REQ.WOOD | Build order in an exploded view
R-WOOD-013 | requirements | active | 0.21.4 r1 | REQ.WOOD | Turning profile and revolved leg
R-WOOD-014 | requirements | active | 0.21.4 r1 | REQ.WOOD | Full-size turning template
R-WOOD-015 | requirements | active | 0.21.4 r1 | REQ.WOOD | Inlay pocket and insert
R-WOOD-016 | requirements | active | pending r3 | REQ.WOOD | Cut list
R-WOOD-017 | requirements | active | pending r2 | REQ.WOOD | Board feet and lumber order
R-WOOD-018 | requirements | active | pending r2 | REQ.WOOD | Sheet layout
R-WOOD-019 | requirements | active | pending r2 | REQ.WOOD | Printed plan set
R-XCH-001 | requirements | active | 0.20.5 r1 | REQ.XCH | Write STL files
R-XCH-002 | requirements | active | 0.20.5 r1 | REQ.XCH | Check that meshes are closed
R-XCH-003 | requirements | active | 0.21.1 r2 | REQ.XCH | Export sheet: choose, name and save
R-XCH-004 | requirements | active | 0.21.1 r2 | REQ.XCH | Write 3MF with colours and slots
R-XCH-005 | requirements | active | 0.21.0 r1 | REQ.XCH | 3MF plates and opening the slicer
R-XCH-006 | requirements | active | pending r3 | REQ.XCH | Bring in STEP files
R-XCH-007 | requirements | active | 0.2.0 r0 | REQ.XCH | Send out STEP files
R-XCH-008 | requirements | active | 0.21.2 r2 | REQ.XCH | Meshes as references
R-XCH-009 | requirements | active | 0.21.1 r2 | REQ.XCH | Drawing sheets to PDF
R-XCH-010 | requirements | active | 0.20.18 r2 | REQ.XCH | Write DXF files
R-XCH-011 | requirements | active | 0.20.18 r2 | REQ.XCH | Write SVG files
R-XCH-012 | requirements | active | 0.20.18 r2 | REQ.XCH | Check outlines and allow for the cut
R-XCH-013 | requirements | active | 0.21.0 r4 | REQ.XCH | HackPGH laser profile

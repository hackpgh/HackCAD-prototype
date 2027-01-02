---
title: CAD concepts
---

# CAD concepts the code implements

Paragraphs marked **Background** are general explanation; the rest comes from the Design Document and
the Feasibility Review.

## B-rep solids

**Background.** A boundary representation (B-rep) describes a solid by its skin: faces (flat or curved
surfaces), the edges where faces meet, and the vertices where edges meet. Because the surfaces are exact
mathematical shapes, not triangles, operations such as union, subtraction (booleans), fillets (rounded
edges) and shelling (hollowing) can be exact.

In HackCAD, Open CASCADE provides the B-rep kernel (Feasibility review, p1). Shells never touch B-rep
geometry; the core does (Design document, p42). A stored B-rep is only a disposable cache: the document
keeps *intent*, and shapes are rebuilt by the engine (Design document, p46).

## Parametric history

A HackCAD document stores a **feature graph plus parameters** as the source of truth (Design document, p46).
A *feature* (extrude, fillet, hole, pattern and so on) has an id, a type, inputs that refer to earlier
results, parameters and a suppressed flag. A *parameter* has a name, an expression, a unit and a scope, and
is evaluated in dependency order; cycles are rejected.

Each feature is a pure function: `evaluate(inputs, params) -> {shape, naming}`. The evaluator walks the
graph from the first changed feature and reuses cached results by input hash, which also makes every
feature unit-testable in isolation (Design document, p44). Every user action is a serialisable command, and
undo, redo, autosave and crash replay all reuse that command log (p45). The user-facing result is an
editable history timeline in which any feature can be edited, reordered or suppressed (Design document,
p17 and p35).

## Sketches, constraints and degrees of freedom

A **sketch** is 2D geometry (lines, arcs, circles) drawn on a plane or a face; features such as extrude
turn it into 3D. A **constraint** states a relation between sketch elements: two lines are parallel, a
circle has a diameter, a point lies on a line. A **solver** moves the geometry until all constraints hold.
HackCAD uses PlaneGCS, the solver from FreeCAD's sketcher (Feasibility review, p3).

**Background.** The *degrees of freedom* (DOF) of a sketch is the number of independent ways its geometry
can still move. A fully constrained sketch has zero. HackCAD shows remaining freedom as arrows and the
status bar names what is missing in words (SK-6, Design document, p15); a partly free sketch can still
drive features, and the History bar marks it. Contradictory constraints produce a conflict card rather
than silent failure (Implementation plan, p2 and p10).

PlaneGCS also places parts on boards and plates, treating each part as a rigid body (Design document, p46).

## Features and live preview

Features build the 3D model from sketches: extrude, revolve, sweep, loft, fillet, chamfer, shell, holes,
patterns and others (Implementation plan, iterations 3-4). While the user drags a value, the UI sends
preview jobs that evaluate only the edited feature against cached parents and return a coarse mesh; a newer
job cancels an older one and the commit triggers a full-quality rebuild (Design document, p45).

## Persistent (topological) naming

When a model is rebuilt after an upstream edit, faces and edges are recreated. A later feature that said
"fillet this edge" must find the same edge again. The kernel's own face and edge identities do not
survive a rebuild reliably, which is why this is a famous hard problem in CAD. The Design Document names
persistent naming as the biggest technical risk (p60).

HackCAD names faces and edges by their generator path: feature id, sketch entity id and role, for example
`extrude-7/line-3/side`. References store these names. After a rebuild a resolver matches them, and falls
back to geometric similarity, flagging any guess for the user (Design document, p45). A sketch attached to a
face stores a persistent face reference; if the face disappears the sketch is flagged, not deleted.

The test defence is a golden corpus of 200+ models: edit an upstream dimension, rebuild, and check that
downstream references still resolve (Design document, p58). The plan builds it from the tutorial models
starting at iteration 3 (Implementation plan, p7).

## Tessellation

**Background.** Graphics cards draw triangles, not exact surfaces. Tessellation converts B-rep faces into
triangle meshes (and edges into polylines). The kernel adapter includes a "tessellate" operation
(Feasibility review, p3); the core passes the resulting meshes to the renderer (Design document, p42).
Live preview uses a coarse mesh, and the commit uses full quality. Meshes are also what STL and 3MF
exports for 3D printing contain; the design requires STL to be watertight and manifold (Design document,
p58).

## Assemblies and joints

An assembly places instances of parts. An instance holds only a transform and a source reference, keeping
large assemblies light. Joints (fastened, revolute, slider and others) and links such as gear, belt, lead
screw and rack are solved by a small rigid-body constraint solver in the engine (Design document, p45, and
requirement AS-2, p17). A joint can own an interface sketch, and imported KiCad boards keep persistent ids
for holes and connectors so joints survive a board revision (p45).

**Background.** A joint removes some of the six degrees of freedom (three moves, three rotations) between
two bodies: a fastened joint removes all of them, a revolute joint leaves one rotation.

## CAM basics

CAM (computer-aided manufacturing) turns a model into instructions for a machine. HackCAD generates CNC
toolpaths itself, with its own simulation, because hard-to-use CNC software is one of members' most
common complaints (Design document, p53).

- **Setup.** Machine profile, stock, origin and zero point. A flipped part gets a second setup, with
  registration pins on the flip axis.
- **Operations.** Pocket (recesses), profile or contour (cut parts out, with holding tabs), drill,
  engrave, facing and others. Intent already on the model, such as pockets and holes, becomes operations
  automatically; operations are features evaluated like any other.
- **2.5D.** The tool moves in X and Y at a series of fixed depths, so each pass is a flat 2D path. HackCAD
  computes the 2D offsets [itself](../architecture/toolpaths.md#the-offset). **Background.** Fully 3D "relief" carving instead
  follows a depth map. HackCAD makes the [body of a relief](../architecture/reliefs.md), but cannot mill it yet. Planned are two
  stages, roughing with a flat end mill and then finishing with a ball nose (Design document, p55).
- **Simulation.** Toolpath lines and a stock-removal simulation play back, with warnings for gouges,
  uncut material, rapid moves through stock, a tool that is too short and travel limits.
- **Post-processing.** The toolpaths are written as G-code (RS-274) by a post-processor per controller,
  one file per setup, with tool-change pauses where needed. **Background.** G-code is the text language
  of CNC controllers, with lines such as "move to X, Y at this feed rate". All three CNC machines at the
  space accept generic G-code, so one post template covers them (Design document, p55).
- **Safety.** Posting is blocked while the simulation shows errors, every file starts with a commented
  summary, and a dry-run option offsets Z to cut air (Design document, p56).

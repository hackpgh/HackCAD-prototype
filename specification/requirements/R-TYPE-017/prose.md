**Requirement.** Eleven modelling tools are common to every project type: Sketch, Extrude, Revolve, Sweep, Loft, Fillet and chamfer, Hole, Pattern, Mirror, Combine and Measure. Mirror shares its tool with Pattern and Combine (SCR-MODEL-11 I1), so it stands beside them. They are one shared list in the data, and the Model toolbar of every type shows them first, then the type's own tools. Where the toolbar is too narrow, the type's own tools go into "More ▾" before any of them.

**Rationale.** The developer found Extrude, Sketch, Fillet and Pattern ("repeat") only behind Show all tools in a Woodworking project (SRC-38). Each profile listed its own idea of the basic tools: Revolve, Sweep and Loft were in no woodworking list, and the woodworking tools came first, so in a narrow window the basic tools were the ones moved into More. One shared list puts them in every type in the same place.

**Notes for the builder.** The list lives in the data beside the profiles (for example a `common` key of `tool_sets.json`, or its own file); the profiles drop those IDs. `ToolRegister::tools()` puts the common list before the type's own tools; `groups()` puts it first in All crafts. Tools no issue has built yet (Fillet and chamfer #40, Hole #42, Pattern #43, Combine, Measure #144) stay on the toolbar, greyed, saying they come in a later version (R-TYPE-006). Text belongs to Woodworking, for CNC toolpaths, as well as to 3D print, and is not common to every type; Shell stays with 3D print only (SRC-39). The Text tool is built by #80 (R-SKT-042); until then it shows greyed on the toolbar of both types, saying it comes in a later version (R-TYPE-006), like the other tools not built. Chamfer stays with Machining beside the common Fillet and chamfer.

**Verification.** A new project of each type, with nothing selected, shows the common tools first and then its own; a narrow window moves its own tools into More first.

- TC-1 (GoogleTest): The common list and the profiles.
- TC-2 (Qt Test): Common tools first in every type.
- TC-3 (Qt Test): A narrow window keeps the common tools.

A finished sketch that is selected counts as a sketch, not as a body (C7): the tools that turn a sketch into a part stay on offer, while those that work on bodies, such as Pattern, Mirror and Combine, are left out until a body is selected (#249).

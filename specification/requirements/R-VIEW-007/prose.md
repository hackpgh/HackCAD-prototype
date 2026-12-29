**Requirement.** The model can be shown shaded, shaded with edges (the default, assumed), as a wireframe or as an x-ray. X-ray draws all faces at 30 % opacity (assumed) with every edge visible; wireframe draws only edges. In both, hidden items can be picked, and clicking again at the same place moves on to the next item behind. The current mode is always named. Each workspace keeps its own mode while the project is open. Modes never change the model, the selection or an export.

A face with a colour of its own has the colour of its body in x-ray. A section cuts in every mode. The bottom view leaves out its ghost edges in x-ray and wireframe, which show every edge anyway. In x-ray and wireframe the vertices and edges close to the pointer come first, hidden ones too, then the faces from the front to the back. A tool that asks for a face or an edge takes the first one under the pointer in x-ray and wireframe too; only selecting goes on to what is behind.

**Rationale.** Assemblies hide their most important parts; the modes are a Must (VW-3).

**Verification.** Image checks and picking tests.

**Requirement.** The model can be shown shaded, shaded with edges (the default, assumed), as a wireframe or as an x-ray. X-ray draws all faces at 30 % opacity (assumed) with every edge visible; wireframe draws only edges. In both, hidden items can be picked, and clicking again at the same place moves on to the next item behind. The current mode is always named. Each workspace keeps its own mode while the project is open. Modes never change the model, the selection or an export.

**Rationale.** Assemblies hide their most important parts; the modes are a Must (VW-3).

**Verification.** Image checks and picking tests.

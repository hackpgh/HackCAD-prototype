**Problem.** Members leave FreeCAD because of its mode changes: the window rearranges itself and tools vanish without explanation. Tutorial reviews found the same risk when the tools changed from modelling to electronics with no visible sign.

**Change.** A project has one window and a few workspaces: Model, Assembly, Drawing and CAM. Print joins them in 3D print projects, or in any project once a body is to be printed. Moving between workspaces never loses the selection, undo history or unsaved work. Tool sets such as Motion and Electronics add groups of tools. It is always visible which group is showing, and changing it does not change the workspace. Only tools that apply to the current selection are offered, and anything else can be found by typing its name.

**Done when.** Four workspaces appear in a machining project and Print joins once a body is to be printed; selection and undo survive a change of workspace; a face offers sketch, push-pull, fillet and hole; and typing "gear" finds the gear pair tool in any project.

**Shrinking groups (SRC-34).** When every tool shows, grouped by craft, the bar overflows on a laptop. A member can shrink the groups they are not using down to their names and keep the one they care about in full; the choice follows the member.

Works out how to cut a part. A job names a machine, its stock and one or more setups; a setup has a side, a zero and an ordered list of operations. Machining intent already on the model (a pocket, a hole, engraved text) becomes operations by itself (SRC-15#p53-54).

Toolpaths for pockets, profiles and V-carving come from Clipper2 polygon offsets. Relief and 3D finishing use a drop-cutter over a height field, planned on OpenCAMLib after it has been evaluated (SRC-15#p43). Circuit boards go through the same engine: copper, drill and outline layers become isolation, drill and outline operations (SRC-15#p7).

For every operation the component recommends a tool from the space's library with a one-line reason, and fills in feeds and speeds for the tool, material and machine. Every toolpath is a list of moves in the setup's coordinates; nothing about a particular controller is known here. The 0.01 mm gouge limit is assumed; the time budgets come from SRC-15#p56.

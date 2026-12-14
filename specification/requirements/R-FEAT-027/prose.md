**Requirement.** An SVG or DXF file dropped on a face is placed in its middle at the size stored in the file; typing a width scales it evenly. It can then be dragged and turned. Curves stay exact. The report after the drop says how many outlines are closed and how many open, and Show leads to the ends of an open one. Gaps of up to 0.01 mm can be closed with one click. Open outlines are not raised or sunk. The drawing is stored in the project. A file without outlines, or one that is too large (over 50 MB or 100,000 curves; assumed), is refused with the reason. Scripts and links inside an SVG are ignored. An SVG without units is read at 96 units per inch, as the format defines.

**Rationale.** Members bring artwork from Illustrator and Inkscape, and it usually arrives at the wrong size (SRC-26#p15). Shared files must not be able to run anything (SRC-15#p58).

**Verification.** Known drawings with checked sizes.

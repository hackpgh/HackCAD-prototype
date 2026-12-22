**Requirement.** A library part is a normal parametric part in a file, with five additions: which settings a user may change, a table of named sizes (M3 × 8), named connectors for snapping, the footprint it cuts into its neighbour, and information such as shelf, tags, owner, licence and the source of its dimensions. The file contains data only. Nothing in it is ever run, links are not followed, and anything HackCAD does not know makes it refuse the file with the reason. Files over 20 MB, 2,000 steps or 10,000 sizes are refused too (assumed limits). A part without a source says "Source not stated". A project keeps a copy of each library part it uses, with its version, so it opens without the library. In CI every size of every built-in part is built, and a part without a source fails the build.

**Rationale.** One mechanism for built-in parts, gears and members' own parts keeps the library simple (SRC-15#p48, SRC-15#p50). Files from a shared folder must be safe to open (SRC-15#p58).

**Verification.** The shipped parts and faulty files.

**A bad file costs only itself.** A refused file is named with its reason and the rest of the library loads as usual (C8); the member never loses the shelf because of one file.

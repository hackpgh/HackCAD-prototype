**Problem.** Members want a file they own: no subscription, no account, and no risk that a project made today cannot be opened next year. They also work in different units, often within one project.

**Change.** A project is one local `.hackcad` file. It holds the member's intent (parameters, parts, features, sketches, assemblies and drawings) and a copy of every library part used, so it opens on any computer, with or without a network. Shapes are rebuilt from that intent. Each project is set to millimetres or inches, but any field accepts any unit (`25mm`, `1-3/8`, `1 3/8in`, `0.75"`), and changing the project's units never changes a size. Older files are upgraded on opening. Data that an older app does not recognise is kept when it saves. Files are also tidy enough for version control: changing one feature changes one entry.

The app opens with the ten most recent projects (number assumed) and a few starter templates (box, enclosure, bracket), so nobody has to hunt for a file or face an empty screen.

**Done when.** A project reopens with the same history and the same volumes (within 0.001 %, assumed); a 25 mm value typed in an inch project is exactly 25 mm; every earlier file format still opens; a project with library parts opens with no network; and the recent list shows the last ten projects and marks missing files.

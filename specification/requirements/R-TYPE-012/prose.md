**Requirement.** Each tool has one entry with its picture, name and a description of three to five words ("Round an edge"). The toolbar, hover cards, command search and menus all use that entry. For tools that make or change solids, the picture is produced by the app's own off-screen renderer from a small sample model: before and after, with the changed part in orange. All other tools, such as constraints or the Wire tool, use simple SVG drawings kept in the repository. The build fails if a tool lacks a picture or a description of the right length. Pictures stay sharp from 100 to 200 % and readable in each theme.

The design document takes pictures from the reference guide's renderer (UF-110). That renderer is not in the repository, so the app's renderer was chosen instead; no tutorial image is used.

**Rationale.** A picture learned in one place then helps everywhere, and generated pictures cannot go out of date.

**Verification.** A build check and Qt Test.

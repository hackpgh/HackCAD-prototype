**Requirement.** Project ▸ From part lists the named features of a part, so that the right slot or hole can be chosen by name. For a library part the names come from the library, such as "Outer V-slot, left" or "Mounting holes". For a part made in the project, they are its holes, slots and patterns and anything the member has named.

Hovering a name lights up the feature on the part, even behind other parts. Ticking it copies its edges into the sketch, linked as with Project; unticking takes them out again. A search field appears for more than 10 features (an assumed limit). A part without named features says so and suggests clicking its edges. A feature that is switched off, stands after the rollback bar, or is built from the sketch itself is not listed.

**Rationale.** UF-42 came from SRC-22 step 4, where the rail's V-slots and the nut's holes sit deep inside an assembly and are hard to click.

**Verification.** A rail, a beam and a nut are picked by name, and the projected positions are compared with the parts.

- TC-1 (Qt Test): Rail, beam and nut.
- TC-2 (GoogleTest): A part made here.
- TC-3 (GoogleTest): Untick.
- TC-4 (Qt Test): Hover, search and nothing to show.

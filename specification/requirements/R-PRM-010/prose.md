**Requirement.** Some values come from outside the project. printer.slip, printer.press, printer.run, printer.clear and printer.nozzle come from the chosen printer's profile. stock.thickness comes from the stock of the part that uses it: 0.71 in for 3/4 in plywood. They can be used in any formula and are shown with a lock. Here they cannot be changed; a link leads to the profile or the stock where they can.

When another printer or stock is chosen, or the profile changes, everything that uses the value follows. If there is no printer or no stock, the formula says so and keeps its last value.

The settings of a library part, such as rail.length, are the other way round: they can be used under the part's name and can be set from a project formula.

The project keeps a copy of the values of its printer and stock, so that it opens with the same sizes on a computer that does not have that profile. Choosing another printer or stock can be undone.

Stocks come from the stock library (R-WOOD-001) and are chosen as R-WOOD-002 says; the values of the project's stock stand below the heading Material, those of a part's own stock below that part, and the link of C7 opens the panel of the stock, or the milled size when that is what counts. The link to a printer profile is disabled and says that it comes later, as a profile has no place of its own in the window yet.

**Rationale.** A fit belongs to the printer, not to the project. With a read-only value, moving to another printer needs no edit, and nobody tunes a shared profile by accident from within a project.

**Verification.** A formula with printer.slip and one with stock.thickness are read while the printer and the stock are changed.

- TC-1 (GoogleTest): Slip from the printer.
- TC-2 (GoogleTest): Plywood.
- TC-3 (GoogleTest): Set a rail's length.
- TC-4 (GoogleTest): No printer, no stock.
- TC-5 (Qt Test): The locked rows.
- TC-6 (GoogleTest): The values are kept in the project.
- TC-7 (GoogleTest): Names of parts with settings.
- TC-8 (Qt Test): The way to a stock.

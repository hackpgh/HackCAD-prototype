**Requirement.** Using a stock adds it to the project's own list, with a copy of its sizes, so the project opens on any computer. One stock can be the project's stock. Its thickness is then available everywhere as `stock.thickness` (and `stock.width`, `stock.name`): the milled thickness if one was given, else the actual one. Inside a part, the names mean that part's stock. Rough boards take a milled thickness, such as 3/4 for walnut 4/4, or a square, such as `leg_sq` for maple 12/4; more than the rough thickness is refused. If a thickness changes, parts and joints follow. "Use this stock", or a double-click on the card, sets the stock of the selected parts or of the next ones drawn. In an empty model it also places a sheet to cut from; that sheet is not a part.

The stock chosen for the parts drawn next stays until another is chosen; choosing the project's stock clears it, so the last choice always counts. The sizes can also be corrected for one project alone. A stock has one milled size in a project: the same board milled to two thicknesses needs a second entry in the library.

**Rationale.** Dadoes fit the first time only when they use the real thickness (SRC-23#p5).

**Verification.** GoogleTest for values, Qt Test for the cards.

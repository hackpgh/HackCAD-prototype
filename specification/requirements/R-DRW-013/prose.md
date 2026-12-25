**Requirement.** "Note" puts text on the sheet: click the paper and type, or click an edge first to have an arrow point at it. A note can have several lines. It is as large as the text of the dimensions, whatever the scale. The arrow stays on its edge when the part changes; if the edge is gone, the note turns amber like a dimension that lost its edge. Notes are printed and exported, except amber ones, which are counted in the export dialog. Double-click changes a note, a drag moves it.

**Rationale.** "Break sharp edges" or "Glue this side" is on nearly every shop drawing, and no dimension says it (SRC-45). The limit of 1,000 characters is assumed.

**Verification.** GoogleTest for storage and the PDF; Qt Test for typing and dragging.

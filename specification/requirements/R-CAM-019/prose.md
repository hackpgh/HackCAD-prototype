**Requirement.** Members who use other CAM software can take each side as a drawing whose layers say how deep to cut.

- The importer and exporter must write one DXF or SVG file per setup, with the outlines as that side is seen from above and the setup's zero as the origin.
- The importer and exporter must put outlines of different operations or depths on different layers named operation-depth-unit, such as POCKET-9.525MM, and through cuts on OUTLINE-THROUGH.
- The importer and exporter must write finished outlines, not toolpaths, and the pin holes on a layer of their own named PINS.
- The importer and exporter must refuse to write an outline that is open by more than 0.001 mm, and must name the operation.

**Rationale.** Per-side export with depth layers is a Must (MX-3, SRC-15#p20). The closing tolerance is the export pipeline's (SRC-15#p52).

**Verification.** GoogleTest reads the files back with a separate reader. Both files of the router table, opened in another program, line up on the pin holes.

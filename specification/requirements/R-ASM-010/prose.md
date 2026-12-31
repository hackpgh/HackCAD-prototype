**Requirement.** The list is worked out from the model whenever it is opened. It says what to print, cut, mill, cast and buy, and how many.

- The assembly solver must group parts under Print, Cut, Laser, CNC, Cast and Buy by their process, adding equal parts together across sub-assemblies.
- The assembly solver must leave out reference bodies and parts inserted in Reference mode, and must name the drawn parts that are not placed while others are, and the parts that have no shape, instead of leaving them out silently.
- The assembly solver must list cut length for stock parts, and the length to buy of an open belt with its spare.
- The drawing engine must print the list with the cut list on one Letter or A4 page for up to 35 rows at 9 pt or more, and must repeat the group's heading on further pages.
- The importer and exporter must write the same rows as CSV with a header row, and must write text that begins with =, +, - or @ so that a spreadsheet does not run it as a formula.
- The app window must filter the tree of the Assembly tab by one or more processes, show how many parts are shown out of how many, and leave the view and the selection unchanged.
- The assembly solver must count the placings of a part in one way for every list that gives a quantity, so that the parts list, the cut list, the lumber order, the sheet layout, the plan set, the print quantities and the export by process agree: each placing counts, mirrored and patterned copies and those in sub-assemblies included, and a copy inside a part counts times the placings of its part. While nothing is placed, each part counts once.

**Rationale.** The sources group by how parts are obtained (SRC-27#p24), and one list serves the whole project (SRC-19#p26). The number of rows is assumed. A body always has a process (R-FAB-001), so there is no group for parts without one. Cables and cable chains stand under Buy with the length to buy (R-ELEC-037). The tree of the Model tab has its own filter for one process (R-FAB-004). One count for all lists was added in #418: before, only this list followed the placings, and a member who placed a leg four times bought wood for one.

**Verification.** GoogleTest compares rows; a PDF test counts pages; Qt Test covers the filter. The camera slider's list shows the 600 mm rail under Cut, on one page.

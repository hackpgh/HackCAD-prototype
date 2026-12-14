**Requirement.** The list is worked out from the model whenever it is opened. It says what to print, cut, mill, cast and buy, and how many.

- The assembly solver must group parts under Print, Cut, Laser, CNC, Cast and Buy by their process, adding equal parts together across sub-assemblies.
- The assembly solver must leave out reference bodies and parts inserted in Reference mode, and must list parts without a process first as "Not decided".
- The assembly solver must list cut length for stock parts, and the lengths of belts and cables with their spare.
- The drawing engine must print the list with the cut list on one Letter or A4 page for up to 35 rows at 9 pt or more, and must repeat the group's heading on further pages.
- The importer and exporter must write the same rows as CSV with a header row, and must write text that begins with =, +, - or @ so that a spreadsheet does not run it as a formula.
- The app window must filter the model tree by one or more processes, show how many parts are shown out of how many, and leave the view and the selection unchanged.

**Rationale.** The sources group by how parts are obtained (SRC-27#p24), and one list serves the whole project (SRC-19#p26). The number of rows is assumed.

**Verification.** GoogleTest compares rows; a PDF test counts pages; Qt Test covers the filter. The camera slider's list shows the 600 mm rail under Cut, on one page.

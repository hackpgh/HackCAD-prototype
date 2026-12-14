**Requirement.** The app is drawn in one style, Fusion, on Windows, macOS and Linux. Every screen is built to its mockup in the design, and each part of it carries the name of the clause that describes it, so a test can find it and a reviewer can compare it. Parts that later issues will build are listed, not failed.

**Rationale.** Screens are built one issue at a time, each by a fresh reader of the documents. A drawing leaves less to interpret than words do, and stable names tie each control to its clause. The picture is for a person to put beside the mockup; pixel comparison is only between the app's own pictures (ADR-7). 

The list of built clauses is the data file `tests/shell/screens/built.json`. A build does not need the documents, so what the check reads of the design is copied into the code by `tools/screen_clauses.py`, and compared with the design on computers that have both. GitHub's do not, so there only the copy counts.

A clause also quotes examples, such as "3D print ▾"; the list names those as exceptions, so that leaving something out is a decision someone wrote down. An element that the mockup leaves out on purpose has to be looked for in its own state; otherwise the check would either fail for no reason or pass without looking.

Place, order, grouping and the kind of control are not checked by a program: a person compares the picture with the mockup.

**Verification.** The check passes on the screens built so far, and fails when wording changes or an element goes missing.

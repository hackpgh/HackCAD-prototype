**Requirement.** The app is drawn in one style, Fusion, on Windows, macOS and Linux. Every screen is built to its mockup in the design, and each part of it carries the name of the clause that describes it, so a test can find it and a reviewer can compare it. Parts that later issues will build are listed, not failed.

**Rationale.** Screens are built one issue at a time, each by a fresh reader of the documents. A drawing leaves less to interpret than words do, and stable names tie each control to its clause. The picture is for a person to put beside the mockup; pixel comparison is only between the app's own pictures (ADR-7). Keeping the list of built clauses in a test data file is assumed.

**Verification.** The check passes on the screens built so far, and fails when wording changes or an element goes missing.

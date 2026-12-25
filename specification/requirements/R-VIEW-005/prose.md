**Requirement.** A small pill in the lower-right corner of the view counts what is special about it, such as "2 REF · 2 free". Zero counts are left out, and with nothing to report there is no pill. A click or B opens it. It then lists each reference with its source and whether it is linked, with buttons to show or hide it, copy it into the open sketch or remove it; then the free parts; and whether parts in front are see-through. Hiding is not removing: a hidden reference still counts. The block closes when the pointer leaves it or another tool starts. When a project is opened, it starts in the state the member last chose. Other parts of the app can add their own line, such as unmade connections on a board.

**As built (#63).** Only references are reported, and only those of the open sketch. Free parts and see-through come with assemblies (C4 is partly met until then); any part of the app can already add its count and its list (C7). A reference whose source is gone reads "Source lost". Moving the pointer away closes the block after a moment, and neither that nor another tool changes what the member last chose. With only counts and no list, the pill is shown but there is nothing to open.

**Rationale.** Overlays had no home, and members lost track of them (UF-112).

**Verification.** Qt Test with test entries.

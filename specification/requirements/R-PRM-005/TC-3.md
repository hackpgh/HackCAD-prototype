---
id: TC-3
title: An error, and the search
verifies: [C7, C8]
---

Framework: Qt Test.

**Given** a table with thirty parameters.

**When** one formula is set to "wall +"; then "rail" is typed in the search field.

**Then** that row is red with "I don't understand this after 'wall +'"; then only names with "rail" in them are shown.

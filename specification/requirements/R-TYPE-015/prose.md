**Requirement.** While "Show all tools" shows every tool grouped by craft, each group's title is a header that shrinks the group to its name and its number of tools, or opens it again. Option (Alt) + click keeps only that group open. Where room is short, the names of shrunk groups are shortened first, so that the open group gets it. Shrunk groups take no tools onto the bar or into "More ▾", which only collects open tools that did not fit, so a member keeps the group they work with in full. An active tool of a shrunk group still shows after its header. The shrunk groups belong to the member and hold in every project.

With tool sets on and "Show all tools" off, the switcher already shows one set at a time (R-TYPE-006), so nothing shrinks there.

**Rationale.** With several crafts showing, the bar overflows on a laptop and the wanted tools land in "More ▾" (SRC-34). The choice is the member's, as "Show all tools" is.

**As built.** "Show all tools" shows eight groups, whichever tool sets are on. Their headers alone take about 840 px of a window of 1280 px, so shrinking three groups is not enough to show all of Electronics there, as TC-1 first asked: 3D print comes before it. Option + click on Electronics shows it in full, also with the letters of a Mac, because the names "Woodworking" and "CNC toolpaths" get shorter.

Opening a craft group while "All crafts" is open first showed only its header: the eleven common tools of All crafts come first and took the row, so every tool of the group went into "More ▾" (#255). A group opened by its header now shrinks the open groups before it, the nearest first, until its tools are on the bar (C8). The change of C8 was recorded in CR-2 for #255 and released in specification 0.14.11, the release of #250; the code is of #255.

**Verification.** Qt Test with the shipped tools in a narrow window, in every width with usual and large text.

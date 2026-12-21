// A parameter named like a member of its class, as PrinterProfiles::Printer::gap had it (#308): MSVC refuses this
// under /W4 (C4458), clang says it under -Wshadow. test_shadowed_members.py reads this file; it is not built.
struct Printer {
    int name = 0;
    int gap(int name) const { return name; }
};

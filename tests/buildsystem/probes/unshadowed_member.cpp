// The same with the parameter renamed: nothing to say. test_shadowed_members.py reads this file; it is not built.
struct Printer {
    int name = 0;
    int gap(int gapName) const { return gapName + name; }
};

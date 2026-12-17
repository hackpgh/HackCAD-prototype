// A designated initializer that leaves out a field with no default: newer clang refuses it in -Wextra (#179).
struct Pair {
    int first;
    int second;
};
Pair one() { return Pair{.first = 1}; }

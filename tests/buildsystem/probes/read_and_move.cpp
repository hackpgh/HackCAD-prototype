// A read and a move of the same object in one call (1799f243): for Windows clang evaluates the arguments from right
// to left, and the read finds the rule empty there. The compiler says nothing; the test `lint` must refuse it (#185).
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

struct Rule {
    std::vector<std::string> names;
    std::size_t count() const { return names.size(); }
};

void keep(std::size_t count, Rule rule);

void probe(Rule rule) { keep(rule.count(), std::move(rule)); }

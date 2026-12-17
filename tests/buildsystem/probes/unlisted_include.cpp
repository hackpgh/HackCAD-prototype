// std::size_t from <vector>, which brings in <cstddef> on every system so far; nothing promises it. It compiles,
// and the test `lint` must refuse it (#185).
#include <vector>

std::size_t count(const std::vector<int> &numbers) { return numbers.size(); }

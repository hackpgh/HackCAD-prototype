// std::sort without <algorithm>: libc++ finds it through <vector> unless it is told not to (#179).
#include <vector>
int least(std::vector<int> numbers) {
    std::sort(numbers.begin(), numbers.end());
    return numbers.front();
}

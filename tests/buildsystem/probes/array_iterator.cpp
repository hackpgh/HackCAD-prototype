// An iterator of std::array taken for a pointer: Microsoft's library refuses it, libc++ only when told to (#179).
#include <array>
const char *first(const std::array<char, 4> &letters) {
    const char *at = letters.begin();
    return at;
}

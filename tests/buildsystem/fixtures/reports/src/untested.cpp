// No test calls this and Doxygen finds no comment: an ordinary one like this does not count.
namespace core {

class Plain {};

int untested(int number) {
    int sum = 0;
    while (number > 0) {
        sum += number;
        --number;
    }
    return sum;
}

} // namespace core

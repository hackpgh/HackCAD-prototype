// A name that windows.h defines as a macro (#28 on Windows, #179).
#ifdef _WIN32
#include <windows.h>
#endif
double halfway(double a, double b) {
    const double near = (a + b) / 2;
    return near;
}

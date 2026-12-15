// The list of scripted tutorials, which CMakeLists.txt names step by step.
#include "tutorials.h"

QList<Tutorial> tutorials() {
    return {cameraSlider(), bitBins(), flyingToaster(), sample()};
}

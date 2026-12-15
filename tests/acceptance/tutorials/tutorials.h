/**
 * @file
 * The scripted tutorials (R-APP-906 C6). A script uses only the Driver: what a member can click and type, and hc_query.
 */
#pragma once

#include "../harness/steps.h"

/** S2, the camera slider: step 1 only, until the sketch tools of its step 2 exist. */
Tutorial cameraSlider();
/** S7, the bit bins: step 1 only, until the sketch tools of its step 2 exist. */
Tutorial bitBins();
/** S8, the flying toaster: step 1 only, until the sketch tools of its step 2 exist. */
Tutorial flyingToaster();
/** Two steps that the harness's own tests run, the second on its own (R-APP-906 TC-4). */
Tutorial sample();

/** Every tutorial that has a ctest case per step. */
QList<Tutorial> tutorials();

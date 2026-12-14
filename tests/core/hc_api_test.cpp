// The C interface as a shell sees it.
#include "hackcad/hc_api.h"

#include <gtest/gtest.h>

TEST(hc_api, gives_the_app_name) { EXPECT_STREQ(hc_app_name(), "HackCAD"); }

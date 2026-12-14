// The app's name, as the core knows it (R-APP-902 TC-1).
#include "core/title.h"

#include <gtest/gtest.h>

TEST(title, names_the_app) { EXPECT_EQ(core::title(), "HackCAD"); }

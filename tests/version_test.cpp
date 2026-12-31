#include "wqc/orderbook/version.hpp"

#include <gtest/gtest.h>

TEST(Version, IsNotEmpty) { EXPECT_FALSE(wqc::orderbook::version().empty()); }

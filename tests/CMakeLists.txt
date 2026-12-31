# Installed by vcpkg, from the list in vcpkg.json.
find_package(GTest CONFIG REQUIRED)
include(GoogleTest)

add_executable(wqc_orderbook_tests
  version_test.cpp
)
target_link_libraries(wqc_orderbook_tests PRIVATE
  wqc::orderbook wqc_orderbook_options GTest::gtest_main)
gtest_discover_tests(wqc_orderbook_tests)

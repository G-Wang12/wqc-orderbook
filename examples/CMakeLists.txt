add_executable(wqc_orderbook_example_basic
  basic.cpp
)
target_link_libraries(wqc_orderbook_example_basic PRIVATE
  wqc::orderbook wqc_orderbook_options)

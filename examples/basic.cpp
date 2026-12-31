// The smallest program that uses the library.
#include <iostream>
#include <wqc/orderbook/version.hpp>

int main() { std::cout << "wqc-orderbook " << wqc::orderbook::version() << '\n'; }

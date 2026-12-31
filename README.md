# wqc-orderbook

A C++23 order book library.

**Status:** early setup. There is no order book yet, only a placeholder that
proves the build works.

## Scope

The library will match buy and sell orders and report the resulting trades and
what is left on the book. Accounts, cash, position limits, networking and
storage belong in the projects that use it.

See the [draft specification](docs/spec.md) for the planned features and versions.

## Using it in your project

Your project needs CMake 3.28+ and a C++23 compiler. In your `CMakeLists.txt`:

```cmake
include(FetchContent)
FetchContent_Declare(wqc_orderbook
  GIT_REPOSITORY https://github.com/G-Wang12/wqc-orderbook.git
  GIT_TAG main # Use a version tag instead once there is one.
)
FetchContent_MakeAvailable(wqc_orderbook)

target_link_libraries(your_target PRIVATE wqc::orderbook)
```

Then in your code:

```cpp
#include <wqc/orderbook/version.hpp>
```

To try local changes without pushing them, point your project at your own copy:

```sh
cmake --preset debug -DFETCHCONTENT_SOURCE_DIR_WQC_ORDERBOOK="$HOME/path/to/wqc-orderbook"
```

CMake remembers this. To go back, run it again with nothing after the `=`.

## Working on the library

One-time setup on macOS:

```sh
xcode-select --install   # Apple's compiler; skip if already installed
brew install cmake ninja clang-format llvm
git clone https://github.com/microsoft/vcpkg.git ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh -disableMetrics
```

**Required:** tell CMake where vcpkg is. Run the line for your shell once
(`echo $SHELL` shows which one you use), then open a new terminal:

```sh
echo 'export VCPKG_ROOT="$HOME/vcpkg"' >> ~/.zshrc         # zsh, the macOS default
echo 'export VCPKG_ROOT="$HOME/vcpkg"' >> ~/.bash_profile  # bash
```

Then, from the repo root:

```sh
cmake --preset debug           # prepare (once, or after adding a dependency)
cmake --build --preset debug   # build (after changing code)
ctest --preset debug           # run the tests
./build/debug/examples/wqc_orderbook_example_basic
```

Other presets: `release` (full speed), `asan` (memory errors and undefined
behavior) and `tsan` (data races between threads).

## Layout

```
include/wqc/orderbook/  Public headers: what users of the library see
src/                    Implementation
tests/                  Tests
examples/               Small programs that use the library
cmake/                  Compiler settings for this repo's code
```

New `.cpp` files must be listed in the nearest `CMakeLists.txt`.

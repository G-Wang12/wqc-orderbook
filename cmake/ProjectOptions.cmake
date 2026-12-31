# Compiler settings for this repo's own code. Names start with wqc_orderbook so
# they can't clash with those of a project that includes this library.

option(WQC_ORDERBOOK_WARNINGS_AS_ERRORS "Fail the build on compiler warnings" OFF)
set(WQC_ORDERBOOK_SANITIZERS "" CACHE STRING
  "Comma-separated sanitizers, e.g. address,undefined")

# An INTERFACE library has no code. It only carries settings to its users.
add_library(wqc_orderbook_options INTERFACE)

target_compile_options(wqc_orderbook_options INTERFACE
  -Wall
  -Wextra
  -Wpedantic
  -Wshadow
  -Wconversion
  -Wsign-conversion
  $<$<BOOL:${WQC_ORDERBOOK_WARNINGS_AS_ERRORS}>:-Werror>
)

if(WQC_ORDERBOOK_SANITIZERS)
  target_compile_options(wqc_orderbook_options INTERFACE
    -fsanitize=${WQC_ORDERBOOK_SANITIZERS}
    -fno-sanitize-recover=all # Stop at the first problem, so tests fail.
    -fno-omit-frame-pointer   # Readable stack traces.
  )
  target_link_options(wqc_orderbook_options INTERFACE
    -fsanitize=${WQC_ORDERBOOK_SANITIZERS})
endif()

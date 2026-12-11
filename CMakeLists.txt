cmake_minimum_required(VERSION 3.20)
project(OrderBook)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(OrderBook 
    main.cpp 
    source/OrderBook.cpp
    tests/OrderBookTests.cpp
)

target_include_directories(OrderBook PRIVATE include tests)

target_compile_options(OrderBook PRIVATE -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined )
target_link_options(OrderBook PRIVATE -fsanitize=address,undefined)

add_custom_target(format
  COMMAND sh -c "git ls-files -z --cached --others --exclude-standard '*.c' '*.cc' '*.cpp' '*.cxx' '*.h' '*.hh' '*.hpp' '*.hxx' | xargs -0 -r clang-format -i"
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  VERBATIM
  COMMENT "Formatting C++ files"
)

add_custom_target(format-check
  COMMAND sh -c "git ls-files -z --cached --others --exclude-standard '*.c' '*.cc' '*.cpp' '*.cxx' '*.h' '*.hh' '*.hpp' '*.hxx' | xargs -0 -r clang-format --dry-run --Werror"
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  VERBATIM
  COMMENT "Checking C++ formatting"
)
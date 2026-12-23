cmake_minimum_required(VERSION 3.20)
project(OrderBook)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(net_epoll STATIC
    source/net/TCPServer.cpp
)

target_include_directories(net_epoll PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_definitions(net_epoll PRIVATE _GNU_SOURCE)
target_compile_options(net_epoll PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Debug>:-g>
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)

file(GLOB_RECURSE ORDERBOOK_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp"
)
list(FILTER ORDERBOOK_SOURCES EXCLUDE REGEX "/source/net/")

add_executable(OrderBook
    main.cpp
    ${ORDERBOOK_SOURCES}
)

add_executable(tcp_test
    source/net/network_main.cpp
)

target_link_libraries(tcp_test PRIVATE net_epoll Threads::Threads)
target_compile_options(tcp_test PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Debug>:-g>
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)
target_link_options(tcp_test PRIVATE
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)

target_sources(OrderBook PRIVATE
    $<$<CONFIG:Debug>:tests/OrderBookTests.cpp>
)

target_include_directories(OrderBook PRIVATE
    include
    utils
    $<$<CONFIG:Debug>:${CMAKE_CURRENT_SOURCE_DIR}/tests>
)

target_compile_options(OrderBook PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Debug>:-g>
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)
target_link_options(OrderBook PRIVATE
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)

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

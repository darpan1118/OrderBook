cmake_minimum_required(VERSION 3.20)
project(OrderBook)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(OrderBook 
    main.cpp 
    source/OrderBook.cpp
)

target_include_directories(OrderBook PRIVATE include)

target_compile_options(OrderBook PRIVATE -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined )
target_link_options(OrderBook PRIVATE -fsanitize=address,undefined)
cmake_minimum_required(VERSION 3.20)
project(order_book LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(order_book
    src/main.cpp
    src/Order.cpp
    src/PriceLevel.cpp
    src/OrderBook.cpp
)

target_include_directories(order_book PRIVATE include)

cmake_minimum_required(VERSION 3.21)
project(TestFindPackage LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Widgets consumer: the only supported way to consume SARibbon 3.0.
find_package(SARibbon 3.0 REQUIRED COMPONENTS Widgets)

add_executable(test_find_package
    main.cpp
)
target_link_libraries(test_find_package PRIVATE SARibbon::Widgets)

# Core-only consumer TU (plan-03 S6-3): proves core is independently consumable
find_package(SARibbon 3.0 REQUIRED COMPONENTS Core)
add_executable(test_find_package_core
    core_only.cpp
)
target_link_libraries(test_find_package_core PRIVATE SARibbon::Core)

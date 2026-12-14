cmake_minimum_required(VERSION 3.21)
project(TestFindPackage LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Legacy package name first, asking for a 2.x version: this is exactly how an
# un-migrated 2.x project consumes the library. The compatibility shell must
# accept it (AnyNewerVersion) and must expose include/SARibbonBar so that flat
# includes keep working. Remove after one release cycle together with the shell.
find_package(SARibbonBar 2.9 REQUIRED)
add_executable(test_legacy_package legacy_flat.cpp)
target_link_libraries(test_legacy_package PRIVATE SARibbonBar::SARibbonBar)

# 3.0 native package + namespaced include
find_package(SARibbon 3.0 REQUIRED COMPONENTS Widgets)

add_executable(test_find_package
    main.cpp
    main_new_include.cpp
)
target_link_libraries(test_find_package PRIVATE SARibbon::Widgets)

# Core-only consumer TU (plan-03 S6-3): proves core is independently consumable
find_package(SARibbon 3.0 REQUIRED COMPONENTS Core)
add_executable(test_find_package_core
    core_only.cpp
)
target_link_libraries(test_find_package_core PRIVATE SARibbon::Core)

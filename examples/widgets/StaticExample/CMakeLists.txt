cmake_minimum_required(VERSION 3.15)

project(StaticExample LANGUAGES CXX)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# frameless能提供windows的窗口特效，如边缘吸附，且对高分屏多屏幕的支持更好,默认开启
option(SARIBBON_USE_FRAMELESS_LIB "Using the QWindowKit library as a frameless solution" OFF)
# 作为主工程子目录构建时，顶层CMake已根据Qt版本决定是否真正启用frameless
if(DEFINED _SARIBBON_USE_FRAMELESS_LIB)
    set(SARIBBON_USE_FRAMELESS_LIB ${_SARIBBON_USE_FRAMELESS_LIB})
endif()

# QtCreator supports the following variables for Android, which are identical to qmake Android variables.
# Check https://doc.qt.io/qt/deployment-android.html for more information.
# They need to be set before the find_package( ...) calls below.

#if(ANDROID)
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
#    if (ANDROID_ABI STREQUAL "armeabi-v7a")
#        set(ANDROID_EXTRA_LIBS
#            ${CMAKE_CURRENT_SOURCE_DIR}/path/to/libcrypto.so
#            ${CMAKE_CURRENT_SOURCE_DIR}/path/to/libssl.so)
#    endif()
#endif()

find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets Svg REQUIRED)


# 注意后面所有SARIBBON_USE_FRAMELESS_LIB的判断，都是和framelss有关
# 3.0 起单文件产物恒为 C++17（core 的 std::optional 成员），与 frameless 无关；
# frameless 之外仍然保留这个分支只为维持旧配置变量语义
if(SARIBBON_USE_FRAMELESS_LIB OR 1)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    if(MSVC)
        # CMAKE_CXX_STANDARD对有些版本的msvc无效
        set(CMAKE_CXX_FLAGS"${CMAKE_CXX_FLAGS} /std:c++17")
    endif()
    message(STATUS "StaticExample uses C++17 (SARibbon 3.0 single-file amalgamation)")
else()
    set(CMAKE_CXX_STANDARD 14)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    if(MSVC)
        # CMAKE_CXX_STANDARD对有些版本的msvc无效
        set(CMAKE_CXX_FLAGS"${CMAKE_CXX_FLAGS} /std:c++14")
    endif()
    message(STATUS "The current qt version cannot use the frameless library, enable C++11")
endif()
#################################################
# SARibbon相关的文件只要3个
#################################################
# 这里展示如何简单的使用SARibbon在CMake文件里
# Here is an example of how to simply use SARibbon in a CMake file
SET(SARIBBON_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../../src)
# plan-03 S2: single-file product is now the module amalgamation; it is NOT
# committed (generate from the repository root with `bash tools/Amalgamate.sh`
# or `pwsh -File tools/Amalgamate.ps1`). Guard the build.
if(NOT (EXISTS "${SARIBBON_DIR}/SARibbonWidgets.h" AND EXISTS "${SARIBBON_DIR}/SARibbonWidgets.cpp"))
    message(WARNING "SARibbonWidgets.h/.cpp not generated, skip StaticExample; run 'bash tools/Amalgamate.sh' (or 'pwsh -File tools/Amalgamate.ps1') first")
    return()
endif()
set(SARIBBON_SIMPLE
    ${SARIBBON_DIR}/SARibbonWidgets.h
    ${SARIBBON_DIR}/SARibbonWidgets.cpp
)

set(PROJECT_SOURCES
        main.cpp
        MainWindow.cpp
        MainWindow.h
        icon.qrc
        ${SARIBBON_SIMPLE}
)


if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(StaticExample
        ${PROJECT_SOURCES}
    )
else()
    if(ANDROID)
        add_library(StaticExample SHARED
            ${PROJECT_SOURCES}
        )
    else()
        add_executable(StaticExample WIN32
            ${PROJECT_SOURCES}
        )
    endif()
endif()
if(WIN32)
    set_target_properties(StaticExample PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
target_link_libraries(StaticExample PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Qt${QT_VERSION_MAJOR}::Svg)
target_include_directories(StaticExample PUBLIC
    $<INSTALL_INTERFACE:include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<BUILD_INTERFACE:${SARIBBON_DIR}>
)


if(SARIBBON_USE_FRAMELESS_LIB)
    # QWindowKit可能已由顶层CMake以子目录方式构建（此时没有QWindowKit_FOUND）
    if(NOT TARGET QWindowKit::Widgets)
        find_package(QWindowKit QUIET)
    endif()
    if(TARGET QWindowKit::Widgets)
        target_link_libraries(StaticExample PRIVATE QWindowKit::Widgets)
        target_compile_definitions(StaticExample PRIVATE SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=1)
    else()
        message(WARNING "can not find package QWindowKit,You need to specify the cmake installation path of QWindowKit to the QWindowKit_DIR variable")
        target_compile_definitions(StaticExample PRIVATE SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=0)
    endif()
else()
    #不使用frameless必须设置SARIBBON_USE_3RDPARTY_FRAMELESSHELPER宏为0
    target_compile_definitions(StaticExample PRIVATE SARIBBON_USE_3RDPARTY_FRAMELESSHELPER=0)
endif()

set_target_properties(StaticExample PROPERTIES
    AUTOMOC ON
    AUTORCC ON
    AUTOUIC ON
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

include(GNUInstallDirs)
# QWindowKit 的运行时库复制到示例输出目录：QWK 来自已安装包时 DLL 留在安装目录，
# Windows 没有 RPATH，不复制就无法在构建树里直接运行
if(COMMAND saribbon_deploy_qwindowkit_runtime)
    saribbon_deploy_qwindowkit_runtime(StaticExample)
endif()

install(TARGETS StaticExample
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(StaticExample)
endif()

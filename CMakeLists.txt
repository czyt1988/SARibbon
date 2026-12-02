
# Cmake的命令不区分大小写，例如message，set等命令；但Cmake的变量区分大小写
# 为统一风格，本项目的Cmake命令全部采用小写，变量全部采用大写加下划线组合。

cmake_minimum_required(VERSION 3.15)

set(SARIBBON_VERSION_MAJOR 2)
set(SARIBBON_VERSION_MINOR 10)
set(SARIBBON_VERSION_PATCH 0)

set(SARIBBON_VERSION "${SARIBBON_VERSION_MAJOR}.${SARIBBON_VERSION_MINOR}.${SARIBBON_VERSION_PATCH}")
message(STATUS "SARibbon v${SARIBBON_VERSION}")
project(SARibbon VERSION ${SARIBBON_VERSION} LANGUAGES CXX)

option(SARIBBON_BUILD_STATIC_LIBS "build the SARibbonBar in static lib mode" OFF)
option(SARIBBON_BUILD_EXAMPLES "build the examples" ON)
option(BUILD_TESTS "Build unit tests" OFF)
# frameless能提供windows的窗口特效，如边缘吸附，且对高分屏多屏幕的支持更好,默认开启
option(SARIBBON_USE_FRAMELESS_LIB "Using the QWindowKit library as a frameless solution" OFF)
# frameless能提供windows的窗口特效，如边缘吸附，且对高分屏多屏幕的支持更好,默认开启
option(SARIBBON_ENABLE_SNAPLAYOUT "Whether to enable the Snap Layout effect in Windows 11, this option only takes effect when SARIBBON_USE_FRAMELESS_LIB=ON" OFF)
# QWindowKit源码缺失时是否自动执行git submodule update --init --recursive
option(SARIBBON_QWK_AUTO_INIT_SUBMODULE "Initialize the QWindowKit submodule automatically when its source is missing" ON)
# 在当前目录安装，此操作会让库安装在当前目录下，新建类似bin_qt5.14.2_msvc_x64这样的文件夹，否则就安装到默认位置，windows的默认位置一般位于C:\Program Files
if(WIN32)
    option(SARIBBON_INSTALL_IN_CURRENT_DIR "Whether to install in the current directory" ON)
else()
    option(SARIBBON_INSTALL_IN_CURRENT_DIR "Whether to install in the current directory" OFF)
endif()

# vcpkg detection
# When using vcpkg toolchain, CMAKE_TOOLCHAIN_FILE points to vcpkg.cmake
# and VCPKG_TOOLCHAIN is defined by the toolchain file.
if(VCPKG_TOOLCHAIN)
    message(STATUS "vcpkg toolchain detected")
    message(STATUS "  VCPKG_TARGET_TRIPLET: ${VCPKG_TARGET_TRIPLET}")
    if(VCPKG_INSTALLED_DIR)
        message(STATUS "  VCPKG_INSTALLED_DIR: ${VCPKG_INSTALLED_DIR}")
    endif()
    # When vcpkg manifest feature "frameless" is active, auto-enable the option
    if("frameless" IN_LIST VCPKG_MANIFEST_FEATURES)
        set(SARIBBON_USE_FRAMELESS_LIB ON CACHE BOOL "Auto-enabled by vcpkg frameless feature" FORCE)
        message(STATUS "  vcpkg feature 'frameless' is active, SARIBBON_USE_FRAMELESS_LIB=ON")
    endif()
endif()

# load Qt library, minimum version required is 5.12
# cn:Qt库加载,最低版本要求为5.12
# macOS 26 SDK 移除了 AGL.framework（运行时仍保留），而 Qt 6.8 及更早版本的
# FindWrapOpenGL.cmake 会在 Apple 平台上链接 AGL，导致 ld 报 "framework 'AGL' not found"。
# Qt 的 find_library(WrapOpenGL_AGL NAMES AGL) 在系统里找不到 SDK 内的 framework，
# 这里按 Qt 的查找逻辑预置该缓存变量指向 SDK 内已有的 OpenGL.framework（已链接，重复无害）；
# Qt 6.9 起不再链接 AGL，此段对更新版本是空操作。
if(APPLE)
    set(_SARIBBON_MACOS_SDK_PATH "${CMAKE_OSX_SYSROOT}")
    if(NOT IS_ABSOLUTE "${_SARIBBON_MACOS_SDK_PATH}")
        execute_process(
            COMMAND xcrun --show-sdk-path
            OUTPUT_VARIABLE _SARIBBON_MACOS_SDK_PATH
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET
        )
    endif()
    if(_SARIBBON_MACOS_SDK_PATH
       AND NOT EXISTS "${_SARIBBON_MACOS_SDK_PATH}/System/Library/Frameworks/AGL.framework"
       AND NOT DEFINED CACHE{WrapOpenGL_AGL})
        set(WrapOpenGL_AGL "${_SARIBBON_MACOS_SDK_PATH}/System/Library/Frameworks/OpenGL.framework"
            CACHE FILEPATH "AGL.framework is absent from the macOS SDK; use OpenGL.framework for Qt's WrapOpenGL")
        message(STATUS "AGL.framework not found in macOS SDK, WrapOpenGL will link OpenGL.framework instead")
    endif()
    unset(_SARIBBON_MACOS_SDK_PATH)
endif()

set(SARIBBON_MIN_QT_VERSION 5.12)
find_package(QT NAMES Qt6 Qt5 COMPONENTS Core Widgets Svg REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} ${SARIBBON_MIN_QT_VERSION} COMPONENTS
    Core
    Gui
    Widgets
    Svg
    REQUIRED
)
message(STATUS "current Qt version is Qt${QT_VERSION_MAJOR}.${QT_VERSION_MINOR}.${QT_VERSION_PATCH}")

# 根据qt版本确认能否使用frameless库，目前frameless库支持qt5.14,qt5.15,qt6.1+,除了上诉版本，都使用不了
# 上述版本的qt如果设置SARIBBON_USE_FRAMELESS_LIB=ON也会改为OFF
set(_SARIBBON_USE_FRAMELESS_LIB ${SARIBBON_USE_FRAMELESS_LIB})
if(SARIBBON_USE_FRAMELESS_LIB)
    if(${QT_VERSION_MAJOR} EQUAL 5)
        # qt版本为5，判断是否小版本小于14，小于14无法使用
        if(${QT_VERSION_MINOR} LESS 14)
            #5.14和5.15可以使用frameless
            set(_SARIBBON_USE_FRAMELESS_LIB OFF)
            message(WARNING "QT_VERSION = Qt${QT_VERSION} QT version minor is ${QT_VERSION_MINOR},less 14,will set SARIBBON_USE_FRAMELESS_LIB OFF")
        endif()
    elseif(${QT_VERSION_MAJOR} EQUAL 6)
        # qt版本为6，判断是否小版本大于6.1
        if(${QT_VERSION_MINOR} LESS_EQUAL 1)
            #6.0及bug多多无法使用frameless
            set(_SARIBBON_USE_FRAMELESS_LIB OFF)
            message(WARNING "QT_VERSION = Qt${QT_VERSION} QT version minor is ${QT_VERSION_MINOR},less 1,will set SARIBBON_USE_FRAMELESS_LIB OFF")
        endif()
    endif()
endif()

# 如果是使用frameless库，需要c++17，否则c++14
# Qt6 需要 C++17，Qt5 使用 C++14
if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    if(MSVC)
        # 不要显式添加 /std:c++17，让 CMake 自动处理
        # Qt6 的 CMake 工具链会自动添加正确的标准选项
    endif()
    message(STATUS "Qt6 detected, using C++17")
elseif(_SARIBBON_USE_FRAMELESS_LIB)
    set(CMAKE_CXX_STANDARD 17)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    if(MSVC)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /std:c++17")
    endif()
    message(STATUS "The current QT version can use the frameless library and enable C++17")
else()
    set(CMAKE_CXX_STANDARD 14)
    set(CMAKE_CXX_STANDARD_REQUIRED ON)
    if(MSVC)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /std:c++14")
    endif()
    message(STATUS "The current qt version cannot use the frameless library, enable C++14")
endif()

set(CMAKE_DEBUG_POSTFIX "d" CACHE STRING "add a postfix, usually d on windows")
set(CMAKE_RELEASE_POSTFIX "" CACHE STRING "add a postfix, usually empty on windows")
set(CMAKE_RELWITHDEBINFO_POSTFIX "" CACHE STRING "add a postfix, usually empty on windows")
set(CMAKE_MINSIZEREL_POSTFIX "" CACHE STRING "add a postfix, usually empty on windows")
# Set the build postfix extension according to what configuration is being built.

if(CMAKE_BUILD_TYPE MATCHES "Release")
    set(CMAKE_BUILD_POSTFIX "${CMAKE_RELEASE_POSTFIX}")
elseif (CMAKE_BUILD_TYPE MATCHES "MinSizeRel")
    set(CMAKE_BUILD_POSTFIX "${CMAKE_MINSIZEREL_POSTFIX}")
elseif(CMAKE_BUILD_TYPE MATCHES "RelWithDebInfo")
    set(CMAKE_BUILD_POSTFIX "${CMAKE_RELWITHDEBINFO_POSTFIX}")
elseif(CMAKE_BUILD_TYPE MATCHES "Debug")
    set(CMAKE_BUILD_POSTFIX "${CMAKE_DEBUG_POSTFIX}")
else()
    set(CMAKE_BUILD_POSTFIX "")
endif()

if(MSVC)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /wd4819")
    # 源码统一按 UTF-8 解析：测试/示例中存在中文窄字符串字面量，缺省按系统代码页
    # 解析会在非中文代码页的 CI（windows-latest）上产生 C2001/C1057 编译错误
    add_compile_options(/utf-8)
    # Qt 6.5.3 的 qvarlengtharray.h 使用了 stdext::unchecked_array_iterator，
    # 新版 MSVC STL 在 C++17 模式下不再声明 stdext 命名空间（_HAS_AUTO_PTR_ETC=0）
    add_compile_definitions(_HAS_AUTO_PTR_ETC=1)
endif()


# 平台判断
if("${CMAKE_SIZEOF_VOID_P}" STREQUAL "4")
    set(SARIBBON_PLATFORM "x86")
else()
    set(SARIBBON_PLATFORM "x64")
endif()

# The bin file directory is one level above the current directory
# cn:bin文件目录在当前目录的上上一级
# 安装目录默认名字为bin_qt5.14.2_msvc_x64
set(SARIBBON_LOCAL_INSTALL_BIN_NAME bin_qt${QT_VERSION}_${CMAKE_CXX_COMPILER_ID}_${SARIBBON_PLATFORM})
set(SARIBBON_LOCAL_INSTALL_BIN_DIR ${CMAKE_CURRENT_LIST_DIR}/${SARIBBON_LOCAL_INSTALL_BIN_NAME})

# windows系统下，默认直接安装到当前文件夹下
if(SARIBBON_INSTALL_IN_CURRENT_DIR)
    set(CMAKE_INSTALL_PREFIX "${SARIBBON_LOCAL_INSTALL_BIN_DIR}")
    message(STATUS "SARIBBON_INSTALL_IN_CURRENT_DIR=ON,will install in:${CMAKE_INSTALL_PREFIX}")
endif()


# QWindowKit的依赖
# QWindowKit的查找顺序：
# 1. 用户通过-DQWindowKit_DIR指定的路径（或vcpkg提供的包）
# 2. 仓库内源码 (src/SARibbonBar/3rdparty/qwindowkit)，直接作为子目录构建
# 3. 项目本地安装目录 (bin_qtX.X.X_compiler_platform/lib/cmake/QWindowKit)
# 4. 系统默认安装路径
# 对于开发者，可以在配置时指定路径：
# cmake -DQWindowKit_DIR={path-to-qwindowkit/lib/cmake/QWindowKit}
if(_SARIBBON_USE_FRAMELESS_LIB)
    set(_SARIBBON_QWK_SUBMODULE_DIR "${CMAKE_CURRENT_LIST_DIR}/src/SARibbonBar/3rdparty/qwindowkit")
    set(SARIBBON_QWK_SOURCE_DIR "${_SARIBBON_QWK_SUBMODULE_DIR}"
        CACHE PATH "QWindowKit source tree used when no installed package is found")

    # 1. 用户显式指定的包，或vcpkg提供的包，优先级最高
    if(QWindowKit_DIR)
        message(STATUS "Using user-specified QWindowKit_DIR: ${QWindowKit_DIR}")
        find_package(QWindowKit REQUIRED PATHS "${QWindowKit_DIR}" NO_DEFAULT_PATH)
    elseif(VCPKG_TOOLCHAIN)
        find_package(QWindowKit QUIET)
    endif()

    # 2. 没有安装包时，直接用仓库内源码构建，无需单独编译安装QWindowKit
    if(NOT TARGET QWindowKit::Widgets)
        # 默认子模块路径下还需要qmsetup/syscmdline两层嵌套子模块，缺任何一个都视为未就绪
        set(_SARIBBON_QWK_SUBMODULE_READY TRUE)
        if(NOT EXISTS "${_SARIBBON_QWK_SUBMODULE_DIR}/CMakeLists.txt"
           OR NOT EXISTS "${_SARIBBON_QWK_SUBMODULE_DIR}/qmsetup/CMakeLists.txt"
           OR NOT EXISTS "${_SARIBBON_QWK_SUBMODULE_DIR}/qmsetup/src/syscmdline/CMakeLists.txt")
            set(_SARIBBON_QWK_SUBMODULE_READY FALSE)
        endif()

        # 子模块未初始化时自动执行git submodule update（下载ZIP的用户没有.git，只能手工提供源码）
        if(SARIBBON_QWK_AUTO_INIT_SUBMODULE
           AND "${SARIBBON_QWK_SOURCE_DIR}" STREQUAL "${_SARIBBON_QWK_SUBMODULE_DIR}"
           AND NOT _SARIBBON_QWK_SUBMODULE_READY)
            find_package(Git QUIET)
            if(Git_FOUND AND EXISTS "${CMAKE_CURRENT_LIST_DIR}/.git")
                message(STATUS "QWindowKit source not found, running: git submodule update --init --recursive")
                execute_process(
                    COMMAND "${GIT_EXECUTABLE}" submodule update --init --recursive
                    WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
                    RESULT_VARIABLE _SARIBBON_QWK_SUBMODULE_RESULT
                    OUTPUT_VARIABLE _SARIBBON_QWK_SUBMODULE_OUTPUT
                    ERROR_VARIABLE _SARIBBON_QWK_SUBMODULE_ERROR
                )
                if(NOT _SARIBBON_QWK_SUBMODULE_RESULT EQUAL 0)
                    message(WARNING "git submodule update failed (${_SARIBBON_QWK_SUBMODULE_RESULT}):\n${_SARIBBON_QWK_SUBMODULE_ERROR}")
                endif()
            else()
                message(STATUS "Git or .git not found, skip automatic QWindowKit submodule initialization")
            endif()
        endif()

        if(EXISTS "${SARIBBON_QWK_SOURCE_DIR}/CMakeLists.txt")
            if(CMAKE_VERSION VERSION_LESS 3.19)
                message(WARNING "Building QWindowKit from source requires CMake >= 3.19 (current ${CMAKE_VERSION})")
            else()
                # 独立作用域只为QWindowKit设置输出目录，避免影响后续的src/example/tests子目录
                function(_saribbon_build_qwindowkit_from_source qwk_source_dir)
                    # 只构建Widgets模块；安装规则与单独编译QWindowKit时保持一致
                    set(QWINDOWKIT_BUILD_WIDGETS ON CACHE BOOL "" FORCE)
                    set(QWINDOWKIT_BUILD_QUICK OFF CACHE BOOL "" FORCE)
                    set(QWINDOWKIT_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
                    set(QWINDOWKIT_BUILD_DOCUMENTATIONS OFF CACHE BOOL "" FORCE)
                    set(QWINDOWKIT_INSTALL ON CACHE BOOL "" FORCE)

                    include(GNUInstallDirs)
                    # 让QWindowKit的运行时库和SARibbon/示例输出到同一目录，Qt Creator直接运行即可找到DLL
                    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${CMAKE_INSTALL_BINDIR}")
                    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${CMAKE_INSTALL_LIBDIR}")
                    set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${CMAKE_INSTALL_LIBDIR}")

                    add_subdirectory("${qwk_source_dir}" "${CMAKE_BINARY_DIR}/3rdparty/qwindowkit")
                endfunction()

                _saribbon_build_qwindowkit_from_source("${SARIBBON_QWK_SOURCE_DIR}")

                if(TARGET QWindowKit::Widgets)
                    message(STATUS "QWindowKit: built from source (${SARIBBON_QWK_SOURCE_DIR})")
                else()
                    message(WARNING "QWindowKit source at ${SARIBBON_QWK_SOURCE_DIR} did not provide QWindowKit::Widgets")
                endif()
            endif()
        endif()
    endif()

    # 3. 兜底：项目本地安装目录 / 系统安装
    if(NOT TARGET QWindowKit::Widgets)
        set(_qwk_search_paths)
        set(_local_qwk_dir ${SARIBBON_LOCAL_INSTALL_BIN_DIR}/lib/cmake/QWindowKit)
        if(EXISTS "${_local_qwk_dir}")
            list(APPEND _qwk_search_paths ${_local_qwk_dir})
            message(STATUS "Adding local install path for QWindowKit: ${_local_qwk_dir}")
        endif()

        find_package(QWindowKit QUIET
            PATHS ${_qwk_search_paths}
            NO_DEFAULT_PATH  # 禁止在系统默认路径查找
        )
        if(NOT QWindowKit_FOUND)
            message(STATUS "QWindowKit not found in specified paths, trying system default...")
            find_package(QWindowKit QUIET)
        endif()
    endif()

    # QWindowKit 的运行时目标，示例/测试通过 saribbon_deploy_qwindowkit_runtime() 复制到自身目录。
    # 使用已安装包时 DLL 留在安装目录，不复制就无法在构建树里直接运行
    set(SARIBBON_QWK_RUNTIME_TARGETS)
    if(TARGET QWindowKit::Widgets)
        foreach(_qwk_target QWindowKit::Widgets QWindowKit::Core)
            if(TARGET ${_qwk_target})
                list(APPEND SARIBBON_QWK_RUNTIME_TARGETS ${_qwk_target})
            endif()
        endforeach()
        # qmsetup 在部分版本里是动态库，静态/接口库会在部署时自动过滤
        if(TARGET qmsetup::library)
            list(APPEND SARIBBON_QWK_RUNTIME_TARGETS qmsetup::library)
        endif()
    endif()

    # 最终确认是否可用
    if(TARGET QWindowKit::Widgets)
        if(QWindowKit_DIR)
            message(STATUS "QWindowKit ready: ${QWindowKit_DIR}")
        else()
            message(STATUS "QWindowKit ready (built from source)")
        endif()
    else()
        set(_SARIBBON_USE_FRAMELESS_LIB OFF)
        message(WARNING
            "QWindowKit not found - disabling frameless support. Options:\n"
            "  - initialize the git submodule: git submodule update --init --recursive\n"
            "  - put the source in: ${SARIBBON_QWK_SOURCE_DIR}\n"
            "  - specify -DQWindowKit_DIR=<prefix>/lib/cmake/QWindowKit")
    endif()
endif()



include(cmake/WinResource.cmake)
include(cmake/SARibbonQwkDeploy.cmake)

########################################################
# 自动化生成配置头文件
########################################################
configure_file (
  "${CMAKE_CURRENT_LIST_DIR}/src/SARibbonBar/SARibbonBarVersionInfo.h.in"
  "${CMAKE_CURRENT_LIST_DIR}/src/SARibbonBar/SARibbonBarVersionInfo.h"
)

##################################
# 代码目录
##################################

# 根据 SARIBBON_BUILD_STATIC_LIBS 决定库类型（在 add_library 中显式指定）
# 不再使用 FORCE 覆盖 BUILD_SHARED_LIBS，避免影响子项目嵌入场景
if(SARIBBON_BUILD_STATIC_LIBS)
    message(STATUS "SARIBBON_BUILD_STATIC_LIBS is ON. Building Static Library.")
else()
    message(STATUS "SARIBBON_BUILD_STATIC_LIBS is OFF. Building Shared Library/DLL.")
endif()

add_subdirectory(src)

if(SARIBBON_BUILD_EXAMPLES)
    message(STATUS "build example")
    add_subdirectory(example)
endif()

if(BUILD_TESTS)
    message(STATUS "build tests")
    enable_testing()
    add_subdirectory(tests)
endif()



##################################
# install
##################################

# document-文档
set(SARIBBON_DOC_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/readme.md
    ${CMAKE_CURRENT_SOURCE_DIR}/readme-cn.md
    ${CMAKE_CURRENT_SOURCE_DIR}/LICENSE
)



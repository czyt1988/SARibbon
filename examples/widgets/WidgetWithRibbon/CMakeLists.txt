cmake_minimum_required(VERSION 3.15)
SET(VERSION_SHORT 0.1)
project(WidgetWithRibbon VERSION ${VERSION_SHORT})
set(CMAKE_INCLUDE_CURRENT_DIR ON)
# 显示定义FRAMELESSHELPER_FEATURE_static_build为-1 否则库引用会失败
add_definitions(-DFRAMELESSHELPER_FEATURE_static_build=-1)
# qt库加载，最低要求5.9
find_package(QT NAMES Qt6 Qt5 COMPONENTS Core REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} 5.12 COMPONENTS Core Gui Widgets REQUIRED)

add_executable(WidgetWithRibbon
    RibbonWidget.h
    RibbonWidget.cpp
    MainWidget.h
    MainWidget.cpp
    MainWidget.ui
    InnerWidget.h
    InnerWidget.cpp
    InnerWidget.ui
    main.cpp
    icon.qrc
)
if(WIN32)
    set_target_properties(WidgetWithRibbon PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

if(NOT TARGET SARibbon::Widgets)
    # 说明这个例子是单独加载：先安装 SARibbon，再 find_package 组件化包
    message(STATUS "NOT TARGET SARibbon::Widgets, find_package(SARibbon 3.0 REQUIRED COMPONENTS Widgets)")
    find_package(SARibbon 3.0 REQUIRED COMPONENTS Widgets)
endif()

target_link_libraries(WidgetWithRibbon PRIVATE SARibbon::Widgets)
target_link_libraries(WidgetWithRibbon PRIVATE
                                       Qt${QT_VERSION_MAJOR}::Core
                                       Qt${QT_VERSION_MAJOR}::Gui
                                       Qt${QT_VERSION_MAJOR}::Widgets
)

include(GNUInstallDirs)

set_target_properties(WidgetWithRibbon PROPERTIES
    AUTOMOC ON
    AUTORCC ON
    AUTOUIC ON
    CXX_EXTENSIONS OFF
    DEBUG_POSTFIX ${CMAKE_DEBUG_POSTFIX}
    VERSION ${SARIBBON_VERSION}
    EXPORT_NAME WidgetWithRibbon
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${CMAKE_INSTALL_LIBDIR}"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${CMAKE_INSTALL_LIBDIR}"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${CMAKE_INSTALL_BINDIR}"
)

include(GNUInstallDirs)
# QWindowKit 的运行时库复制到示例输出目录：QWK 来自已安装包时 DLL 留在安装目录，
# Windows 没有 RPATH，不复制就无法在构建树里直接运行
if(COMMAND saribbon_deploy_qwindowkit_runtime)
    saribbon_deploy_qwindowkit_runtime(WidgetWithRibbon)
endif()

install(TARGETS WidgetWithRibbon
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(WidgetWithRibbon)
endif()

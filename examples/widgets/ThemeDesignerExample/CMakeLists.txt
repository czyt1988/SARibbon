cmake_minimum_required(VERSION 3.15)
SET(VERSION_SHORT 0.1)
project(ThemeDesignerExample VERSION ${VERSION_SHORT})
set(CMAKE_INCLUDE_CURRENT_DIR ON)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 COMPONENTS Core REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} 5.12 COMPONENTS Core Gui Widgets REQUIRED)
add_executable(ThemeDesignerExample
    mainwindow.h
    mainwindow.cpp
    helpdialog.h
    helpdialog.cpp
    syntaxhighlighter.h
    syntaxhighlighter.cpp
    main.cpp
)
if(WIN32)
    set_target_properties(ThemeDesignerExample PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()
if(NOT TARGET SARibbon::Widgets)
    message(STATUS "NOT TARGET SARibbon::Widgets find_package(SARibbon 3.0 REQUIRED COMPONENTS Widgets)")
    find_package(SARibbon 3.0 REQUIRED COMPONENTS Widgets)
endif()
target_link_libraries(ThemeDesignerExample PRIVATE SARibbon::Widgets)
target_link_libraries(ThemeDesignerExample PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(ThemeDesignerExample PROPERTIES
    AUTOMOC ON
    CXX_EXTENSIONS OFF
    DEBUG_POSTFIX ${CMAKE_DEBUG_POSTFIX}
    VERSION ${SARIBBON_VERSION}
    EXPORT_NAME ThemeDesignerExample
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

include(GNUInstallDirs)
# QWindowKit 的运行时库复制到示例输出目录：QWK 来自已安装包时 DLL 留在安装目录，
# Windows 没有 RPATH，不复制就无法在构建树里直接运行
if(COMMAND saribbon_deploy_qwindowkit_runtime)
    saribbon_deploy_qwindowkit_runtime(ThemeDesignerExample)
endif()

install(TARGETS ThemeDesignerExample
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(ThemeDesignerExample)
endif()

# Utility function to create a test
function(add_saribbon_test TEST_NAME TEST_SOURCE)
    add_executable(${TEST_NAME} ${TEST_SOURCE})
    target_link_libraries(${TEST_NAME} PRIVATE
        SARibbon::Widgets
        Qt${QT_VERSION_MAJOR}::Test
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Gui
        Qt${QT_VERSION_MAJOR}::Widgets
    )
    target_compile_definitions(${TEST_NAME} PRIVATE
        QT_TESTCASE_SOURCEDIR="${CMAKE_CURRENT_SOURCE_DIR}"
    )
    # The shared libraries are generated in bin/<config> while tests live in tests/<config>.
    # Windows does not search the build tree for DLLs, so without this copy the test
    # executable cannot start (STATUS_DLL_NOT_FOUND) outside of an IDE.
    # 计划 02 起 widgets 依赖 core：两个运行库都要拷贝。
    # frameless 开启时（树内构建）SARibbonWidgets 还传递依赖 QWKWidgets/QWKCore，一并拷贝。
    if(NOT SARIBBON_BUILD_STATIC_LIBS)
        set(_sa_test_runtime_libs
            $<TARGET_FILE:SARibbonWidgets>
            $<TARGET_FILE:SARibbonCore>
        )
        if(TARGET QWKWidgets)
            list(APPEND _sa_test_runtime_libs
                $<TARGET_FILE:QWKWidgets>
                $<TARGET_FILE:QWKCore>
            )
        endif()
        add_custom_command(
            TARGET ${TEST_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different ${_sa_test_runtime_libs} $<TARGET_FILE_DIR:${TEST_NAME}>
            COMMENT "Copy SARibbon runtime libraries next to ${TEST_NAME}"
        )
    endif()
    add_test(NAME ${TEST_NAME} COMMAND ${TEST_NAME})
    set_target_properties(${TEST_NAME} PROPERTIES
        AUTOMOC ON
        AUTORCC ON
        AUTOUIC ON
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/tests
    )
    # Every test constructs a QApplication. If the Qt platform plugin cannot be
    # initialized Qt shows a modal error box, which blocks the process forever on a
    # headless CI runner. Keep the timeout short so such a hang fails fast instead of
    # consuming the whole job budget and hiding the real error.
    set_tests_properties(${TEST_NAME} PROPERTIES TIMEOUT 120 LABELS widgets)
endfunction()

# Add all tests
add_saribbon_test(SARibbonUtilTest SARibbonUtilTest.cpp)
add_saribbon_test(SARibbonAlignmentTest SARibbonAlignmentTest.cpp)
add_saribbon_test(SARibbonBarRegionRTLTest SARibbonBarRegionRTLTest.cpp)
add_saribbon_test(SARibbonCategoryLayoutRTLTest SARibbonCategoryLayoutRTLTest.cpp)
add_saribbon_test(SARibbonPanelLayoutRTLTest SARibbonPanelLayoutRTLTest.cpp)
add_saribbon_test(SARibbonLayoutDirectionChangeTest SARibbonLayoutDirectionChangeTest.cpp)
add_saribbon_test(SARibbonToolButtonRTLTest SARibbonToolButtonRTLTest.cpp)
add_saribbon_test(SARibbonGalleryRTLTest SARibbonGalleryRTLTest.cpp)
add_saribbon_test(SARibbonSystemButtonBarRTLTest SARibbonSystemButtonBarRTLTest.cpp)
add_saribbon_test(SARibbonContextCategoryRTLTest SARibbonContextCategoryRTLTest.cpp)
add_saribbon_test(SARibbonCategoryVisibilityTest SARibbonCategoryVisibilityTest.cpp)
add_saribbon_test(SARibbonBarEventFilterTest SARibbonBarEventFilterTest.cpp)
add_saribbon_test(ThemeCoverageTest ThemeCoverageTest.cpp)
add_saribbon_test(SARibbonThemeAutoSwitchTest SARibbonThemeAutoSwitchTest.cpp)
add_saribbon_test(SARibbonThemePaletteTest auto/SARibbonThemePalette/tst_themepalette.cpp)
add_saribbon_test(SARibbonButtonRowTest tst_buttonRow.cpp)
add_saribbon_test(SARibbonToolButtonColorTest SARibbonToolButtonColorTest.cpp)
add_saribbon_test(SARibbonSystemButtonBarGeometryTest SARibbonSystemButtonBarGeometryTest.cpp)
add_saribbon_test(SARibbonSystemButtonRegionTest tst_systemButtonRegion.cpp)
set_tests_properties(SARibbonSystemButtonRegionTest PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_saribbon_test(SARibbonAutomationIdTest SARibbonAutomationIdTest.cpp)
add_saribbon_test(SARibbonGalleryStretchFactorTest SARibbonGalleryStretchFactorTest.cpp)
add_saribbon_test(SARibbonGalleryPopupLayoutTest SARibbonGalleryPopupLayoutTest.cpp)
set_tests_properties(SARibbonGalleryPopupLayoutTest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
add_saribbon_test(SARibbonExpandingPanelWidthTest SARibbonExpandingPanelWidthTest.cpp)
add_saribbon_test(SARibbonTitleIconMenuTest SARibbonTitleIconMenuTest.cpp)
add_saribbon_test(SARibbonMinimumModeButtonTest SARibbonMinimumModeButtonTest.cpp)
add_saribbon_test(SARibbonMainWindowFrameBorderTest SARibbonMainWindowFrameBorderTest.cpp)
add_saribbon_test(SARibbonTitleBarHitTestTest SARibbonTitleBarHitTestTest.cpp)
add_saribbon_test(SARibbonFrameShadowTest SARibbonFrameShadowTest.cpp)
add_saribbon_test(SARibbonQuickAccessCustomizeTest SARibbonQuickAccessCustomizeTest.cpp)
add_saribbon_test(SARibbonPlacementChannelTest SARibbonPlacementChannelTest.cpp)
add_saribbon_test(SARibbonActionsManagerTest SARibbonActionsManagerTest.cpp)
add_saribbon_test(SARibbonLargeButtonAspectRatioTest SARibbonLargeButtonAspectRatioTest.cpp)
add_saribbon_test(SARibbonLargeButtonMinWidthTest SARibbonLargeButtonMinWidthTest.cpp)
add_saribbon_test(SARibbonToolButtonWordWrapTest SARibbonToolButtonWordWrapTest.cpp)
add_saribbon_test(SARibbonParamGridTest SARibbonParamGridTest.cpp)

# Plan 08 S0: structural assertions for the ribbon bar regions (both lanes).
add_saribbon_test(SARibbonBarRegionsTest tst_barRegions.cpp)
set_tests_properties(SARibbonBarRegionsTest PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Regression guard: the max/restore/close controls of a maximized MDI sub window must be
# painted by SARibbonMdiControlsStyle (the proxy style was lost once during the region refactor).
add_saribbon_test(SARibbonMdiControlsStyleTest tst_mdiControlsStyle.cpp)
set_tests_properties(SARibbonMdiControlsStyleTest PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Plan 08 S0: absolute-coordinate + screenshot goldens. Qt6 lane only
# (contract D5 discipline 3: the Qt5 offscreen lane has no font rendering).
if(QT_VERSION_MAJOR GREATER_EQUAL 6)
    add_saribbon_test(SARibbonBarRegionGolden tst_barRegionGolden.cpp)
    set_tests_properties(SARibbonBarRegionGolden PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
add_saribbon_test(SARibbonPanelCompressionTest SARibbonPanelCompressionTest.cpp)

# Regression guard (2.x b21250eb ported to 3.0): a SARibbonToolButton owns its proxy style in
# the private data, so with an application stylesheet QWidget::setStyle() wraps it in a
# QStyleSheetStyle whose base dangles once the private data is destroyed. Destroying such a
# button (and its children) must not crash.
add_saribbon_test(SARibbonToolButtonStyleLifetimeTest SARibbonToolButtonStyleLifetimeTest.cpp)
add_saribbon_test(SARibbonLargeButtonTextLayoutTest SARibbonLargeButtonTextLayoutTest.cpp)

# Plan ribbon-keytips S2: widgets Key Tips controller/overlay event semantics.
add_saribbon_test(SARibbonKeyTipTest SARibbonKeyTipTest.cpp)
set_tests_properties(SARibbonKeyTipTest PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# Plan ribbon-keytips: multi-letter (2/3-character) progressive Key Tips in the
# regular, non-minimized widgets flow.
add_saribbon_test(SARibbonKeyTipMultiLetterTest SARibbonKeyTipMultiLetterTest.cpp)
set_tests_properties(SARibbonKeyTipMultiLetterTest PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

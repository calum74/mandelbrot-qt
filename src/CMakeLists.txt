
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

include_directories(../mandelbrot/include)
include_directories(../json/include)
link_libraries(mandelbrot)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        addbookmark.h
        addbookmark.cpp
        addbookmark.ui
        BackgroundTask.hpp
        ViewerWidget.h
        ViewerWidget.cpp
        gotodialog.h
        gotodialog.cpp
        json.cpp
        json.hpp
)

set(MACOSX_BUNDLE_ICON_FILE icon.icns)
set(app_icon_macos "${CMAKE_CURRENT_SOURCE_DIR}/icon.icns")

set_source_files_properties(${app_icon_macos} PROPERTIES MACOSX_PACKAGE_LOCATION "Resources")

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)

qt_add_executable(mandelbrot-qt
        MANUAL_FINALIZATION
        MACOSX_BUNDLE
        ${app_icon_macos}
        ${PROJECT_SOURCES}
        ViewerWidget.h ViewerWidget.cpp
        gotodialog.h gotodialog.cpp gotodialog.ui
        resources.qrc
        controlpanel.h controlpanel.cpp controlpanel.ui
    )
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET mandelbrot-qt APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(mandelbrot-qt SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(mandelbrot-qt
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_link_libraries(mandelbrot-qt PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

set(BUNDLE_IDENTIFIER "io.github.calum74.mandelbrot-qt" CACHE STRING
    "Bundle identifier of the macOS app")

# Increase this for each upload to the App Store
set(BUILD_NUMBER 1)

set_target_properties(mandelbrot-qt PROPERTIES
    MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/macos/Info.plist.in
    MACOSX_BUNDLE_BUNDLE_NAME "Deep Mandelbrot Explorer"
    MACOSX_BUNDLE_GUI_IDENTIFIER ${BUNDLE_IDENTIFIER}
    MACOSX_BUNDLE_COPYRIGHT "Copyright © 2025-2026 Calum Grant"
    MACOSX_BUNDLE_BUNDLE_VERSION ${BUILD_NUMBER}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE_ICON_FILE icon.icns
)

# The Xcode project is for the Mac App Store. The other generators make the
# package for downloading, which isn't sandboxed.
if(CMAKE_GENERATOR STREQUAL "Xcode")
    set(DEVELOPMENT_TEAM "" CACHE STRING "Apple team ID, for the App Store")

    set_target_properties(mandelbrot-qt PROPERTIES
        XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER ${BUNDLE_IDENTIFIER}
        XCODE_ATTRIBUTE_CODE_SIGN_ENTITLEMENTS
            ${CMAKE_CURRENT_SOURCE_DIR}/macos/mandelbrot-qt.entitlements
        # Otherwise "xcodebuild archive" makes an archive without the app in it
        XCODE_ATTRIBUTE_SKIP_INSTALL NO
        XCODE_ATTRIBUTE_INSTALL_PATH "$(LOCAL_APPS_DIR)"
        # Otherwise archives use the same directory as normal builds, and leave
        # a broken link there that makes the next build fail
        XCODE_ATTRIBUTE_CONFIGURATION_BUILD_DIR "$(BUILD_DIR)/$(CONFIGURATION)"
        # Otherwise the debugging symbols go into CMake's output directory, and
        # archives don't include them
        XCODE_ATTRIBUTE_DWARF_DSYM_FOLDER_PATH "$(BUILD_DIR)/$(CONFIGURATION)"
        XCODE_GENERATE_SCHEME ON)

    if(DEVELOPMENT_TEAM)
        set_target_properties(mandelbrot-qt PROPERTIES
            XCODE_ATTRIBUTE_CODE_SIGN_STYLE Automatic
            XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "Apple Development"
            XCODE_ATTRIBUTE_DEVELOPMENT_TEAM "${DEVELOPMENT_TEAM}"
            XCODE_ATTRIBUTE_ENABLE_HARDENED_RUNTIME YES)
    else()
        # Ad-hoc signing, to try the sandbox without a developer account. The
        # hardened runtime would refuse to load Qt.
        set_target_properties(mandelbrot-qt PROPERTIES
            XCODE_ATTRIBUTE_CODE_SIGN_STYLE Manual
            XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "-")
    endif()

    # Xcode doesn't run the install step, which is what normally deploys Qt
    add_custom_command(TARGET mandelbrot-qt POST_BUILD
        COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/macos/deploy-xcode.sh
            ${QT6_INSTALL_PREFIX}/${QT6_INSTALL_BINS}/macdeployqt
        VERBATIM)
endif()

include(GNUInstallDirs)
install(TARGETS mandelbrot-qt
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(mandelbrot-qt)
endif()

# By default, ad-hoc sign the bundle, otherwise its signature is invalid after
# deployment and macOS can report a downloaded copy as damaged.
# To distribute it, use a "Developer ID Application" certificate, which also
# turns on the hardened runtime and timestamp needed for notarization.
# DEPLOY_TOOL_OPTIONS needs Qt 6.7
set(MACOS_SIGNING_IDENTITY "-" CACHE STRING "Code signing identity for the macOS package")
set(deploy_options)
if(APPLE AND QT_VERSION VERSION_GREATER_EQUAL 6.7)
    if(MACOS_SIGNING_IDENTITY STREQUAL "-")
        set(deploy_options DEPLOY_TOOL_OPTIONS -codesign=-)
    else()
        set(deploy_options DEPLOY_TOOL_OPTIONS "-sign-for-notarization=${MACOS_SIGNING_IDENTITY}")
    endif()
endif()

qt_generate_deploy_app_script(
    TARGET mandelbrot-qt
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
    ${deploy_options}
)

install(SCRIPT ${deploy_script})

set(CPACK_PACKAGE_NAME "mandelbrot-qt")
set(CPACK_PACKAGE_VENDOR "github.com/calum74")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "A viewer for the Mandelbrot set")
set(CPACK_PACKAGE_VERSION "1.0.0")
set(CPACK_PACKAGE_VERSION_MAJOR "1")
set(CPACK_PACKAGE_VERSION_MINOR "0")
set(CPACK_PACKAGE_VERSION_PATCH "0")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "MandelbrotQt")
set(CPACK_PACKAGE_EXECUTABLES mandelbrot-qt "Deep Mandelbrot Explorer")

# Must come after the CPACK_ variables are set, otherwise they are ignored
include(CPack)

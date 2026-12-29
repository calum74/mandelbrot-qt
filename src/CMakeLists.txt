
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

set_target_properties(mandelbrot-qt PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "Deep Mandelbrot Explorer"
    MACOSX_BUNDLE_GUI_IDENTIFIER io.github.calum74.mandelbrot-qt
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE_ICON_FILE icon.icns
)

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

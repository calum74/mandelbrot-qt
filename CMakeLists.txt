cmake_minimum_required(VERSION 3.21)

project(mandelbrot-qt VERSION 1.0 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

if(CMAKE_GENERATOR STREQUAL "Xcode")
    # Put debugging symbols in the archive (but not the app), so that crash
    # reports are readable. CMake leaves them out of release builds.
    add_compile_options(-g)
    set(CMAKE_XCODE_ATTRIBUTE_DEBUG_INFORMATION_FORMAT "dwarf-with-dsym")

    # The Xcode project is for the App Store, so it only has the app. Run the
    # tests using a different generator.
    add_subdirectory(mandelbrot/src)

    # Archiving would otherwise remove the debugging symbols from the library
    # before it is linked. They are still removed from the app.
    set_target_properties(mandelbrot PROPERTIES
        XCODE_ATTRIBUTE_STRIP_INSTALLED_PRODUCT NO)
else()
    enable_testing()
    add_subdirectory(mandelbrot)
endif()
add_subdirectory(src)


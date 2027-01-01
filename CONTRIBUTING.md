# Contributing to Mandelview

Contributions are very welcome! There are many ways to contribute:

- Filing bug reports
- Asking questions
- Suggesting new features
- Reviewing pull requests
- Creating pull requests

To get in touch, [open an issue](https://github.com/calum74/mandelbrot-qt/issues/new). You can also find me as `@drcalum` on Bluesky.

## Which repository?

| To change | Go to |
| --- | --- |
| The windows, menus and dialogs of the desktop application | This repository |
| The algorithms, rendering, navigation, animation and colours | [mandelbrot](https://github.com/calum74/mandelbrot), and its [contributing guide](https://github.com/calum74/mandelbrot/blob/main/CONTRIBUTING.md) |
| The [web viewer](https://www.calumgrant.net/mandelview/) | [mandelbrot-web](https://github.com/calum74/mandelbrot-web) |

This repository contains:

- `src`: the application. `mainwindow` has the menus and bookmarks, and `ViewerWidget` displays the fractal and handles the mouse.
- `src/macos`: files for packaging and signing the Mac application.
- `mandelbrot`: the [mandelbrot](https://github.com/calum74/mandelbrot) library, as a Git submodule.
- `json`: the [JSON library](https://github.com/nlohmann/json) used for bookmarks and saved images, as a Git submodule.

## Prerequisites

- Git
- CMake 3.21 or later
- A compiler that supports C++23
- Qt 6.3 or later, or 6.9.2 or later on a Mac. Earlier versions link to the AGL framework, which was removed from the macOS SDK.

The [automated builds](.github/workflows/cmake-multi-platform.yml) use Qt 6.9.3, with GCC and Clang on Linux, Clang on macOS, and Visual C++ on Windows.

**On Linux** (Debian or Ubuntu):

```
sudo apt install git clang cmake qt6-base-dev libxkbcommon-dev
```

Ubuntu 22.04's version of Qt is too old, so use a later version of Ubuntu, or the Qt installer.

**On Mac**, install the Xcode command line tools and [Homebrew](https://brew.sh), then:

```
xcode-select --install
brew install cmake qt
```

**On Windows**, install Visual Studio with the "Desktop development with C++" workload, which includes CMake. Then install Qt using the [Qt installer](https://www.qt.io/download-qt-installer-oss), selecting the MSVC version for your processor.

The Qt installer also works on Linux and Mac.

## Downloading the source code

Use `--recursive` to include the submodules:

```
git clone --recursive https://github.com/calum74/mandelbrot-qt.git
cd mandelbrot-qt
```

If you forgot `--recursive`, or after pulling changes, update the submodules:

```
git submodule update --init --recursive
```

## Building the software

Run these commands from the `mandelbrot-qt` directory. Always use a Release build unless you are debugging, because it's slow without optimization.

**On Linux and Mac:**

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

**On Windows**, in a "Developer Command Prompt for VS", using the location of your version of Qt:

```
cmake -B build -DCMAKE_PREFIX_PATH=C:\Qt\6.9.3\msvc2022_64
cmake --build build --config Release --parallel
```

You can also open `CMakeLists.txt` in Qt Creator, and build it there.

## Running it

**On Linux:** `./build/src/mandelbrot-qt`

**On Mac:** `open build/src/mandelbrot-qt.app`

**On Windows**, add Qt to the path first, so that it can find Qt's DLLs:

```
set PATH=C:\Qt\6.9.3\msvc2022_64\bin;%PATH%
build\src\Release\mandelbrot-qt.exe
```

## Running the tests

```
ctest --test-dir build -C Release --parallel 4 --output-on-failure
```

These test the `mandelbrot` library. There are no automated tests of the user interface, so try your changes in the application.

## When Qt breaks

**CMake can't find Qt** (`Could not find a package configuration file provided by "QT"`). Tell CMake where Qt is, using the directory that contains `bin` and `lib`:

```
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$HOME/Qt/6.9.3/macos
```

For Homebrew, use `-DCMAKE_PREFIX_PATH=$(brew --prefix qt)`. Alternatively, use the `qt-cmake` program in Qt's `bin` directory instead of `cmake`, with the same arguments.

**It still uses the wrong version of Qt, or fails after upgrading Qt.** CMake remembers the previous location. Delete the `build` directory and start again.

**`mandelbrot` or `json` is empty, or doesn't contain a `CMakeLists.txt`.** The submodules are missing, see [Downloading the source code](#downloading-the-source-code).

**The linker can't find the AGL framework on a Mac.** Use Qt 6.9.2 or later.

If none of this works, try a version of Qt from the Qt installer, or [build Qt yourself](#building-qt-from-source).

## Making a change

To change only the application, create a pull request in this repository.

To change the library, work in the `mandelbrot` directory, which is a complete Git repository. Create a pull request for [mandelbrot](https://github.com/calum74/mandelbrot) first. Once it is merged, update the submodule to that commit, and include this in your pull request here.

When creating a pull request, bear in mind:

- Adhere to existing conventions.
- Where possible, create unit tests or benchmarks that demonstrate the fix. If something is just an aesthetic improvement or a theoretical improvement, it might get rejected.
- The automated builds must pass on Linux, macOS and Windows.

By contributing, you agree that your work is published under the [MIT License](LICENSE), and confirm that you have the right to do this.

## Creating an installer

First, [build the software](#building-the-software). Then, from the `build` directory:

| Platform | Command |
| --- | --- |
| Mac | `cpack -C Release -G DragNDrop` |
| Windows | `cpack -C Release -G ZIP` |
| Linux | `cpack -C Release -G TGZ` |

The automated builds also do this, and the packages can be downloaded from each run on the [Actions](https://github.com/calum74/mandelbrot-qt/actions/workflows/cmake-multi-platform.yml) page.

On a Mac:

- With Homebrew's Qt, this can print `Cannot resolve rpath` errors about `QtVirtualKeyboard`, which Mandelview doesn't use. The package is still created.
- To make a package that works on both Apple and Intel processors, and older versions of macOS, use Qt from the Qt installer, and configure CMake with `-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64"`.
- The package is signed ad-hoc by default, so macOS will warn people who download it. To sign it for notarization, configure CMake with `"-DMACOS_SIGNING_IDENTITY=Developer ID Application: <name> (<team ID>)"`. This needs Qt 6.7 or later.

These packages contain the shared Qt libraries. We prefer to distribute Mandelview using a static build of Qt, see below.

## Building Qt from source

You need this to link Qt statically, or if no other version of Qt works. Mandelview only needs the `qtbase` module. See also Qt's [instructions](https://doc.qt.io/qt-6/build-sources.html), and its [requirements for Linux](https://doc.qt.io/qt-6/linux-requirements.html).

On Linux and Mac, in a directory outside `mandelbrot-qt`:

```
git clone --branch v6.9.3 --depth 1 https://github.com/qt/qtbase.git
mkdir qtbase-build
cd qtbase-build
../qtbase/configure -static -release -prefix $HOME/Qt-6.9.3-static
cmake --build . --parallel
cmake --install .
```

Leave out `-static` to build shared libraries.

Then, from the `mandelbrot-qt` directory, build Mandelview using this version of Qt:

```
cmake -B ../mandelbrot-qt-static -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$HOME/Qt-6.9.3-static
cmake --build ../mandelbrot-qt-static --parallel
```

## Building for the Mac App Store

The App Store build uses the Xcode generator, which sandboxes and signs the app, and copies Qt into it. The other generators make the package for downloading, which isn't sandboxed.

Use the shared, universal build of Qt from the Qt installer, version 6.9.2 or later. Homebrew's Qt only supports your own processor and version of macOS.

```
cmake -G Xcode -S . -B build-appstore \
    -DCMAKE_PREFIX_PATH=$HOME/Qt/6.9.3/macos \
    "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64" \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 \
    -DDEVELOPMENT_TEAM=<team ID>
open build-appstore/mandelbrot-qt.xcodeproj
```

Select the `mandelbrot-qt` scheme, then Product > Archive. Or, from the command line:

```
xcodebuild -project build-appstore/mandelbrot-qt.xcodeproj -scheme mandelbrot-qt \
    -destination 'generic/platform=macOS' \
    -archivePath build-appstore/mandelbrot-qt.xcarchive archive
```

- Without `DEVELOPMENT_TEAM`, the app is signed ad-hoc. This is enough to try the sandbox, but not to upload it.
- To use a different bundle identifier, add `-DBUNDLE_IDENTIFIER=<identifier>`.
- Increase `BUILD_NUMBER` in `src/CMakeLists.txt` for each upload.
- Settings changed in Xcode are lost when CMake regenerates the project.
- The Xcode project doesn't have the tests, so run them using a different generator.

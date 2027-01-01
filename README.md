# Welcome to Mandelview

[![CMake on multiple platforms](https://github.com/calum74/mandelbrot-qt/actions/workflows/cmake-multi-platform.yml/badge.svg)](https://github.com/calum74/mandelbrot-qt/actions/workflows/cmake-multi-platform.yml)

Mandelview is a desktop application to explore the Mandelbrot set, for macOS, Windows and Linux.

**[Try it in your web browser](https://www.calumgrant.net/mandelview/)**, without installing anything, or [download the desktop application](https://github.com/calum74/mandelbrot-qt/releases).

![A view of the Mandelbrot set, surrounded by spines](https://raw.githubusercontent.com/calum74/mandelbrot/main/doc/myosis.jpg)

*A view with a radius of 3e-61.*

## Related projects

- [mandelbrot](https://github.com/calum74/mandelbrot): the C++ library that calculates and colours the images. The mathematics and algorithms are here.
- [Mandelview for the web](https://www.calumgrant.net/mandelview/): the web viewer, which uses the same library ([source code](https://github.com/calum74/mandelbrot-web)).
- [mandelbrot-bench](https://github.com/calum74/mandelbrot-bench): benchmarks comparing different Mandelbrot engines.

## Running the software

The [releases](https://github.com/calum74/mandelbrot-qt/releases) page has binaries for macOS and Windows.

On Linux, or to get the latest features, [build it from source](CONTRIBUTING.md#building-the-software).

## How to use it

You will be presented with a view of the Mandelbrot set.

- **Zoom** using the mouse wheel or touchpad.
- **Pan** by dragging the mouse.
- **Click** to zoom in continuously at the cursor. Click again to stop.

You can go very "deep", up to a radius of 1e-10000, and a high "depth" of over 1 million iterations.

Some regions take longer to render. This is generally caused by a high number of iterations, or by areas that are highly complex and close to black regions. This is not a bug.

### Keyboard shortcuts

On a Mac, use `Cmd` instead of `Ctrl`.

| Key | Action |
| --- | --- |
| `Z` / `X` | Zoom in at the cursor / zoom out |
| `C` | Zoom in continuously at the cursor |
| `F` | Find the Mandelbrot at the center of a rotationally symmetric image, and zoom in to it. This does nothing if there isn't one. |
| `S` | Locate a "shallow clone": a similar view that needs fewer iterations ([explanation](https://github.com/calum74/mandelbrot/blob/main/doc/shallow_clones.md)) |
| `R` | Recolour the palette, if the current colours do not work well |
| `E` | Enhance the palette, to suit the number of iterations in the current image. When you zoom out again, you might need to press `E` again. |
| `A` | Turn shading on or off |
| `B` | Add a bookmark |
| `Ctrl+G` | Go to: shows the current coordinates, and lets you change them |
| `Ctrl+C` | Copy the image and its coordinates |
| `Ctrl+V` | Go to the coordinates that you copied |
| `Ctrl+S` / `Ctrl+O` | Save an image / open a saved image at the same position |
| `Shift+S` | Quick save to your desktop, or to your Pictures folder in the Mac App Store version |
| `Ctrl+N` | New window |

### Other options

- The **Fractal** menu has variations of the Mandelbrot set, using powers from 2 to 7.
- The **Bookmarks** menu has some interesting places to start from, as well as the bookmarks that you add.
- **Rendering > Automatic depth** estimates the maximum number of iterations. If this is too low, the image can contain excess black areas. To control it yourself, turn this off and use "Increase depth" and "Decrease depth".
- **Rendering > Orbit tree** is on by default. It calculates the image in tiles, which is usually much faster. Turn it off if you prefer the image to get gradually sharper.
- **Rendering > Use symmetry** speeds up images that look the same when they are rotated by a half or a quarter turn, by copying pixels instead of calculating them. This is approximate, and is off by default because finding the symmetry often takes longer than it saves when "Orbit tree" is on.
- **Rendering > High quality** calculates, and saves, the image at twice the width and height. This is slower. To change the size of the image in other ways, resize the window.
- **Rendering > Colour controls...** changes the colours, gradient and lighting.

Saved images contain their position and colours, which is how "Open..." can return to them. See the [privacy policy](doc/privacy.md).

## What is a Mandelbrot set?

In brief, the Mandelbrot set is a type of "fractal", a mathematical object of unlimited complexity. The Mandelbrot set is a particularly interesting and beautiful fractal, and is in my opinion unrivalled.

## What to do

- Find minibrots - miniature Mandelbrot sets embedded in the original image. There are an unlimited number of these. To find minibrots, observe an area with a rotational symmetry, which as you zoom in will resemble a cross, star, and circle. Carry on zooming right to the center, or press `F`.
- What is the smallest minibrot you can find?
- Make sure to explore all the different regions.

## How it works

This repository contains only the windows, menus and dialogs, which use [Qt](https://www.qt.io/). Everything else is in the [mandelbrot](https://github.com/calum74/mandelbrot) library. To learn how it works, read the library's [documentation](https://github.com/calum74/mandelbrot/blob/main/doc/README.md), which explains the algorithms and the [architecture](https://github.com/calum74/mandelbrot/blob/main/doc/architecture.md).

## Contributing to Mandelview

Contributions are very welcome! See [CONTRIBUTING.md](CONTRIBUTING.md) for how to build and change Mandelview.

## License

[MIT](LICENSE). Mandelview uses [Qt](https://www.qt.io/licensing/), which has its own license.

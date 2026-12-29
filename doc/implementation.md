# Implementation of Deep Mandelbrot Explorer

*This document is a work in progress and might be out of date in places*

## Introduction

Why do we need yet another viewer of the Mandelbrot set? Well, the venerable [Kalles Fractaler](https://fraktaler.mathr.co.uk/) didn't run on Mac, and looks to be in maintenance mode for now. I just couldn't find a browser for the Mandelbrot set that I was happy with, so I wrote my own.

I wanted something that was extremely intuitive to use.

## Code layout

The code is split across 2 repos: 

- https://github.com/calum74/mandelbrot contains the basic algorithms and mathematics
- https://github.com/calum74/mandelbrot-qt contains an app to render and navigate

The motivation for splitting the code like this is to allow for different GUI front-ends if so desired, and Qt can be a bit difficult to build. The intention is that all reusable components, algorithms and logic be migrated into the `mandelbrot` repository.

## Underlying maths

The mathematics of the Mandelbrot set is quite simple, and just counts the number of iterations of the formula (z -> z*z+c) for each point c on the complex plane. Provided you understand complex numbers, it's not a big deal.

There are some extra pieces of maths to understand however:

1. Perturbation theory. In order to get deep views beyond about 10^-14, you'll need higher-precision numbers, because the hardware based 64-bit `double` datatype just lose precision. Fortunately, you can rearrange the equation for the mandelbrot set to calculate the distance from a "reference orbit" (calculated using higher precision numbers), and compute deltas using regular `double` numbers. This drastically speeds up calculation.
2. High precision numbers. These are needed to compute reference orbits. An off-the shelf library for high precision numbers (like GMP) would be an excellent choice, but I rolled my own.
3. Bilinear approximation. While a point is much closer to the reference orbit than the reference orbit is to 0, many iterations can be combined into a single linear step. A table of these steps lets us skip most of the iterations. See the [references](https://github.com/calum74/mandelbrot/blob/main/doc/references.md) for the details.
4. Smooth colouration. A nice aesthetic enhancement is to look at the distance of the escaped orbit in order to give a fractional iteration count.

To be clear, I didn't invent any of these ideas.

## Smooth scaling

As well as making the underlying calculation as fast as possible, we'll want to be as smart as possible about rendering the image. Deep Mandelbrot Explorer prioritises smooth speed and navigation over image quality.

- When zooming, we'll scale the current image
- When panning, we'll scroll the pixels
- When computing, we compute the image in 16x16, 8x8, 4x4, 2x2 and 1x1 tiles, so that we can display something to the user without waiting for every pixel to be computed.
- When a 4x4 tile has 4 identical corners, we avoid computing the center of the tile. This is technically an imprecision but it works fine in practise.
- Calculations must be interruptible with a cancellation token, implemented using `std::atomic<bool>&`. Slow algorithms must check the value of this token frequently so that the current calculation can be abandoned quickly.

Pixels store an "error" (actually hacked into the upper 8 bits of each pixel). When the error is 0, it means we don't need to recompute that pixel.

The class `rendering_sequence` returns a sequence of (x,y) coordinates to calculate.

## Auto-depth

To avoid having to manually tweak the depth (bailout/maximum iteration count), I use a heuristic to look at the distribution of depths in the current image.
Then, look at the 99.9 percentile depth, which is close to the maximum depth but allows a small number of points to be excluded, and then double this (see `AsyncRenderer::discovered_depth()`) to get the new bailout.

Computing the 99.9 percentile is found in `percentile.hpp`.

## Orbits library

## Mandelbrot calculation library

## High precision arithmetic library

## Threading

Rendering the Mandelbrot set is an "embarrassingly parallel" problem, meaning that it is in theory trivial to render the MB set, since each point can be computed independently. This is only partially true - if you need to juggle multiple reference orbits then certainly there is more work to do. In its first version, Deep Mandelbrot Explorer only uses a single reference orbit per image however, but this could be improved.

Algorithms typically segment the image into "tiles" which can be rendered independently. However, Deep Mandelbrot Explorer takes a different approach by using a thread pool to process one pixel at a time. This might seem suboptimal, but the overheads of doing this are quite small relative to the computation required for each pixel. This also means that all threads are fully occupied, rather than waiting for the last tile to finish, and this algorithm scales very easily with the number of cores.

# Lessons learned

* Zoom in around a point, not to the center of the screen

* Auto-depth is super-useful

* Be able to adjust the colour gradient.

* Auto-gradient is helpful

* Shadows are easy and cool

* Store the image as depths, not as pixels.

* Animation is difficult but worth it.

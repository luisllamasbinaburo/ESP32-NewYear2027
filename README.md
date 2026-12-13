# ESP32-NewYear2027

A three-second countdown opens a waterfront celebration. Fireworks light up the skyline behind a Spanish “¡Feliz Año!” greeting and gold 2027 numerals. This is a repeating greeting card, independent of the calendar and clock. The eight-second animation starts automatically.

<p align="center"><img src="docs/images/demo.gif" width="432" alt="New Year fireworks on a simulated M5StickC Plus"></p>

[Watch the animation without the bezel](docs/images/newyear2027.gif)

## Controls

| Action | ESP32 | Windows |
|---|---|---|
| Launch extra fireworks | Tap A | Z |
| Change the palette | Tap B | X |
| Pause or resume | Hold A | Space |
| Steer the sparks | Tilt the device | Arrow keys |

![Three colour palettes](docs/images/themes.png)

## Hardware

Install the M5Stack board package, [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX). The build targets m5stack:esp32 2.0.8 with both libraries at 0.3.1. Open [NewYear2027.ino](NewYear2027/NewYear2027.ino) in Arduino IDE, choose M5StickC Plus or Core2, select the serial port and upload.

The M5StickC Plus uses its native 240 × 135 display. Core2 centres a 320 × 180 image. [Config.h](NewYear2027/Config.h) sets brightness, tilt sensitivity and the minimum frame interval. Monitor frame timing at 115200 baud.

## Animation

[Scene.cpp](NewYear2027/Scene.cpp) draws each frame in RGB565. The renderer samples each spark at different points in time to draw fading trails. Horizontal offsets in the reflected skyline create ripples. The simulation advances in 25 ms steps. The sketch transfers the image in alternating DMA strips.

![Midnight](docs/images/action.png)

## Desktop simulator

Build with CMake 3.16 or later and a C++17 compiler.

~~~powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
~~~

Open NewYear2027.exe in build/tools/simulator or its Release subdirectory. Press Escape to close. See [simulator notes](tools/simulator/README.md) to regenerate the previews.

## License

[Apache License 2.0](LICENSE). Original artwork drawn in C++. The sketch and simulator build on ESP32-Christmas and ESP32-DrStrangePortal by Luis Llamas.

# SkyDeck GCS

A ground control station for civil drones, with a strong focus on post-flight review.

**Status: early development.** The application currently opens a window with an OpenStreetMap map.
Flight log replay and automatic event detection come next.

> Demo project, civil use only. Not intended for controlling a real aircraft.

## Plan

| Version | Content |
|---|---|
| 0.1 | Telemetry log replay, instruments, automatic detection of flight events |
| 0.2 | Geo-referenced video on the same timeline |
| 0.3 | Live telemetry and video, gimbal control in a simulator |
| 0.4 | Flight route |

See [docs/architecture.md](docs/architecture.md) for the design and the reasons behind it.

## Build

Requirements: a C++20 compiler, CMake 3.25+, Ninja, Qt 6.8+ with the Qt Location and Qt Positioning modules.

On Windows, run these commands in the "x64 Native Tools Command Prompt for VS 2022",
with `CMAKE_PREFIX_PATH` pointing to the Qt kit, for example `D:\Qt\6.12.1\msvc2022_64`:

```
cmake --preset windows-debug
cmake --build --preset windows-debug
ctest --preset windows-debug
```

`linux-debug` presets are provided but have not been tested yet.

## License

Copyright (C) 2026 Sergey Smirnov

SkyDeck GCS is free software: you can redistribute it and/or modify it under the terms of the
GNU General Public License as published by the Free Software Foundation, either version 3 of the
License, or (at your option) any later version. It comes with no warranty. See [LICENSE](LICENSE).

The application uses [Qt](https://www.qt.io) under the LGPLv3, linked dynamically.
Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright).

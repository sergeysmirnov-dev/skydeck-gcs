# GroundSeen

A desktop ground control station for civil drones. It is designed to plan and fly missions, and then show
what the drone filmed, in how much detail, and what it missed.
Intended for civil surveys, site inspection and search for missing people.

**Status: early development.** The application currently shows the review screen with an
invented flight. Reading recorded flights comes next.

> Demo project, civil use only. Not tested with a real aircraft.
> If you connect one, you do so at your own risk: the author is not liable for crashes, damage or injury.

## Goals

- **Flight and review on one screen.** Routes, basic commands and live data share the layout with recorded flights.
- **Events in plain words.** Lost GPS, low battery or a broken link is listed with its measured effect.
  Selecting an event moves the map and instruments to that moment.
- **Coverage check.** Outline a site and see which parts were filmed, at what ground resolution, and which
  were missed. The result is an estimate and its limits are shown on the map.
- **Geo-referenced video** on the same timeline as the map and events.
- **PDF report** of the flight.
- **Local data.** Flight logs stay on the user's computer.

The design and the reasons behind it are described in [docs/architecture.md](docs/architecture.md).

## Roadmap

| Version | Content |
|---|---|
| 0.1 | Log replay, instruments, flight events, basic PDF report |
| 0.2 | Coverage check from telemetry: filmed area, ground resolution, gaps; when a selected place was filmed |
| 0.3 | Geo-referenced video on the shared timeline, export of frames with coordinates |
| 0.4 | Live telemetry and video, gimbal, basic flight commands, offline maps |
| 0.5 | Route, planned versus actual flight, terrain elevation |
| 0.6 | Hints for finding missing people in video |
| 0.7 | Virtual joystick |
| 0.8 | Video in the browser |

Flight commands are developed and tested with a simulator.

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

GroundSeen is free software: you can redistribute it and/or modify it under the terms of the
GNU General Public License as published by the Free Software Foundation, either version 3 of the
License, or (at your option) any later version. It comes with no warranty. See [LICENSE](LICENSE).

The application uses [Qt](https://www.qt.io) under the LGPLv3, linked dynamically.
It includes generated [MAVLink](https://mavlink.io) headers under the [MIT license](third_party/mavlink/LICENSE).
Map data © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright).

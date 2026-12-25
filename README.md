# SkyDeck GCS

A desktop ground control station for civil drones used in inspection, mapping and search for people.
It is meant to help carry out a flight, then show what happened and whether the job was completed.

**Status: early development.** The application currently opens a window with an OpenStreetMap map.
Replay of recorded flights comes next.

> Demo project, civil use only. Not intended for controlling a real aircraft.

## Goals

- **One screen for flight and review.** Live data and recorded flights share the same layout.
- **Events in plain words.** Lost GPS, low battery or a broken link is listed with its measured effect.
  Selecting an event moves the map and instruments to that moment.
- **Coverage check.** Shows which parts of the site were filmed and which were missed.
- **Geo-referenced video** on the same timeline as the map and events.
- **PDF report** of the flight.
- **Local data.** Flight logs stay on the user's computer.

The design and the reasons behind it are described in [docs/architecture.md](docs/architecture.md).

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

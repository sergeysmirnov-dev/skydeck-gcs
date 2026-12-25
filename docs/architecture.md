# Architecture

This document describes the intended design. **Implemented so far:** the application window,
flight review without coverage and video: `src/sources`, `src/mavlink`, `src/core`, `src/analysis`,
`src/models` and `qml`. The map is still part of `qml`. Everything else below is planned.

## Goals

1. The same screen works for a recorded flight (*Review*) and a live one (*Flight*).
2. Moving to any moment of a flight is instant and exact.
3. The same log always produces the same events.
4. Damaged or incomplete data never crashes the application.

## Overview

```mermaid
flowchart LR
    tlog[Log file] --> parser
    udp[UDP link, later] --> parser
    parser[MAVLink decoder] --> store[(Flight store)]
    store --> rules[Analysis rules]
    rules --> events[(Events)]
    cursor[Time cursor] --> models
    store --> models[Qt models]
    events --> models
    models --> qml[QML]
```

It is one application built from static libraries. Dependencies point one way, towards `core`:

| Library | Responsibility | Depends on |
|---|---|---|
| `src/core` | Time, vehicle samples, flight store, events | C++ standard library only |
| `src/mavlink` | Decoding messages, converting units | `core`, generated MAVLink headers |
| `src/sources` | Reading log files, later UDP | generated MAVLink headers, later Qt Network |
| `src/analysis` | Rules that find events, coverage calculation | `core` |
| `src/map` | Map view, tracks, markers, tile cache | Qt Location |
| `src/video` | Playing a file or an RTSP stream (later) | Qt, a video library to be chosen |
| `src/models` | Worker thread, Qt models for QML | `core`, `mavlink`, `sources`, `analysis`, Qt |
| `qml` | Application screens, no calculations | `models`, `map`, `video` |
| `src/app` | `main` | all of the above, Qt |

## Key decisions

### The whole flight is kept in memory

A source decodes messages and appends samples to the flight store. Each kind of data is an array
sorted by time, so the state at any moment is a binary search.

Replay therefore does not send old messages through the program again. It only moves the time cursor,
which makes seeking exact and lets any playback speed use the same code.

*Cost:* memory grows with flight length. We will measure it on a long log before optimising.

### Review and Flight differ only in the source and the cursor

| Mode | Source | Time cursor |
|---|---|---|
| Review | Log file | Moved by the user or by playback |
| Flight | UDP link | Follows the newest sample |

The rest of the program does not know which mode is active.

### Time comes from the data

All timestamps are Unix microseconds taken from the recording, never from the system clock.
Each source reports the time range it covers, and the timeline combines these ranges. Video can
join the timeline later without changing it; its clock offset is stored separately.

### Data belongs to a vehicle

Samples and events are stored per MAVLink system ID, even though the interface shows one vehicle.
Adding this later would affect every layer.

### Two extension points

Interfaces exist only where several implementations are certain:

- **Telemetry source:** log file, then UDP.
- **Analysis rule:** one class per kind of event. A rule reads the stored flight and keeps no state, so the
  same rule works on a log and, run again every second, on a live link. Thresholds come from settings.

A new source or rule is a new class plus one line of registration. There is no runtime plugin system:
nobody needs to add modules without rebuilding, and it would complicate deployment and testing.

### Map and video are reusable modules

Both are useful outside a ground station, so they follow stricter rules:

- they know nothing about drones, MAVLink or this application;
- they accept simple data: coordinates, a list of points, a stream address, a position in time;
- each has its own `CMakeLists.txt` and tests.

A camera footprint, for example, is calculated elsewhere and reaches the map as a plain polygon.
The modules stay in this repository until a second project needs them. Splitting earlier would mean
maintaining versions with only one user.

### Coverage is calculated from telemetry

The filmed area depends on aircraft position, camera angles and field of view, so it does not need the
video itself. Each part of the frame is projected onto the ground separately, because in a tilted view
the far edge has a lower resolution than the near one.

Ground height comes through one function. The first version returns flat ground; elevation files can
replace it later without changing the rest of the calculation.

### One owner for shared data

Sources read and decode on a worker thread and pass finished batches to the main thread, which owns
the flight store. The interface stays responsive and the store needs no locks.

## Events

An event has a start and end time, vehicle, position, type, severity, measured value and threshold.
The user-facing sentence is built from these fields in the application layer, so rules stay
independent of language.

An event states only what the data supports, and a cause is only ever given as possible. While GPS is lost, the true
position is unknown, so the text says "position jumped 18 m when GPS returned", not "the drone drifted 18 m".
A mode change quotes the last warning the autopilot sent before it, without saying that one caused the other.

A value that trembles around a limit gives one event, not many: short breaks do not split it.

## Link quality

The autopilot numbers its packets, so missing numbers show how many were lost. The quality is the share
of packets received during the last five seconds. After three seconds without any packet the link counts
as lost: charts break there instead of drawing a line through the gap, and the readings keep the last
known values next to a "Lost" mark.

## Errors

Damaged packets are skipped and counted, then reading continues with the next valid packet.
The packet checksum does not cover the time in a log file, so a single timestamp that contradicts its
neighbours is replaced with the previous one and counted.
The interface shows how much was skipped. A gap in the data is itself an event.

## Testing

- The screen is tested with Qt Quick Test: it opens a real log, clicks and presses keys.
- `core`, `mavlink` and `analysis` are tested without a window.
- Test logs are generated by a script in `tools/`, so every planted problem is known in advance.
- Each rule has at least two tests: the event is found, and no event is reported on normal data.
- Log reading is tested with truncated and corrupted files.

# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

# Plain C++ on purpose: the core must not depend on the user interface.
add_library(groundseen_core STATIC
    chart_series.cpp
    chart_series.h
    flight_store.cpp
    flight_store.h
    flight_summary.cpp
    flight_summary.h
    geo.cpp
    geo.h
    link_quality.cpp
    link_quality.h
    mode_spans.cpp
    mode_spans.h
    time_range.cpp
    time_range.h
    time_series.h
    vehicle_state.cpp
    vehicle_state.h
)
target_include_directories(groundseen_core PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(groundseen_core PRIVATE groundseen_warnings)

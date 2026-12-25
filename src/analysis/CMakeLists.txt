# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

add_library(groundseen_analysis STATIC
    flight_analysis.cpp
    flight_analysis.h
    flight_event.h
    rules.cpp
    rules.h
)
target_include_directories(groundseen_analysis PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(groundseen_analysis
    PUBLIC groundseen_core
    PRIVATE groundseen_warnings
)

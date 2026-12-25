# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

add_library(groundseen_mavlink STATIC
    flight_mode.cpp
    flight_mode.h
    message_decoder.cpp
    message_decoder.h
)
target_include_directories(groundseen_mavlink PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(groundseen_mavlink
    PUBLIC groundseen_core mavlink_headers
    PRIVATE groundseen_warnings
)

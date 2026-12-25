# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

add_library(groundseen_sources STATIC
    tlog_reader.cpp
    tlog_reader.h
)
target_include_directories(groundseen_sources PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(groundseen_sources
    PUBLIC mavlink_headers
    PRIVATE groundseen_warnings
)

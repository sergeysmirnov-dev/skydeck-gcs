# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

# Plain C++ on purpose: the core must not depend on the user interface.
add_library(groundseen_core STATIC
    time_range.cpp
    time_range.h
)
target_include_directories(groundseen_core PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(groundseen_core PRIVATE groundseen_warnings)

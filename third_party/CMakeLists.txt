# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

# SYSTEM keeps warnings from generated code out of our build output.
add_library(mavlink_headers INTERFACE)
target_include_directories(mavlink_headers SYSTEM INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

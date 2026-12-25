# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

cmake_minimum_required(VERSION 3.25)

project(groundseen VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.8 REQUIRED COMPONENTS Gui Location Positioning Qml Quick QuickTest Test)
qt_standard_project_setup(REQUIRES 6.8)

# Link to this target to compile our own code with warnings enabled.
add_library(groundseen_warnings INTERFACE)
if(MSVC)
    target_compile_options(groundseen_warnings INTERFACE /W4 /permissive-)
else()
    target_compile_options(groundseen_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

add_subdirectory(third_party)
add_subdirectory(src/core)
add_subdirectory(src/analysis)
add_subdirectory(src/mavlink)
add_subdirectory(src/sources)
add_subdirectory(src/models)
add_subdirectory(qml)
add_subdirectory(src/app)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

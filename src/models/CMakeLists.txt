# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_library(groundseen_models STATIC)
qt_add_qml_module(groundseen_models
    URI GroundSeen.Models
    OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/qml_modules/GroundSeen/Models
    SOURCES
        chart_data.h
        event_text.cpp
        event_text.h
        flight_loader.cpp
        flight_loader.h
        flight_replay.cpp
        flight_replay.h
        flight_report.cpp
        flight_report.h
        timeline_items.h
)
# The generated type registration includes our headers by file name only.
target_include_directories(groundseen_models
    PUBLIC ${PROJECT_SOURCE_DIR}/src
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(groundseen_models
    PUBLIC groundseen_analysis groundseen_core groundseen_sources Qt6::Gui Qt6::Positioning Qt6::Qml
    PRIVATE groundseen_mavlink groundseen_warnings
)

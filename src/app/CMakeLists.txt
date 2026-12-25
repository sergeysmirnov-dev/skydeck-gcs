# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_executable(skydeck-gcs main.cpp)
set_target_properties(skydeck-gcs PROPERTIES WIN32_EXECUTABLE ON)
target_compile_definitions(skydeck-gcs PRIVATE SKYDECK_VERSION="${PROJECT_VERSION}")
target_link_libraries(skydeck-gcs PRIVATE
    Qt6::Quick
    skydeck_uiplugin
    skydeck_warnings
)

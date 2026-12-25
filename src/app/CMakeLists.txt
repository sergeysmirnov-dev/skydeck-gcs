# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_executable(groundseen main.cpp)
set_target_properties(groundseen PROPERTIES WIN32_EXECUTABLE ON)
target_compile_definitions(groundseen PRIVATE GROUNDSEEN_VERSION="${PROJECT_VERSION}")
target_link_libraries(groundseen PRIVATE
    Qt6::Quick
    groundseen_modelsplugin
    groundseen_uiplugin
    groundseen_warnings
)

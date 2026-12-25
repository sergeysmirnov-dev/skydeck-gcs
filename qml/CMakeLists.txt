# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_library(groundseen_ui STATIC)
set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(groundseen_ui
    URI GroundSeen
    # QML tools expect the module directory to be named after the URI.
    OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/qml_modules/GroundSeen
    QML_FILES
        EventIcon.qml
        EventPanel.qml
        FlightMap.qml
        LimitsDialog.qml
        LineChart.qml
        Main.qml
        ReadoutBar.qml
        ReviewScreen.qml
        Theme.qml
        Timeline.qml
        TopBar.qml
    DEPENDENCIES
        TARGET groundseen_models
)
target_link_libraries(groundseen_ui PRIVATE Qt6::Quick Qt6::Location Qt6::Positioning)

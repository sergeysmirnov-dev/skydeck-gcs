# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

qt_add_library(skydeck_ui STATIC)
qt_add_qml_module(skydeck_ui
    URI SkyDeck
    # QML tools expect the module directory to be named after the URI.
    OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/qml_modules/SkyDeck
    QML_FILES
        FlightMap.qml
        Main.qml
)
target_link_libraries(skydeck_ui PRIVATE Qt6::Quick Qt6::Location Qt6::Positioning)

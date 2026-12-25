# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

# Usage: groundseen_add_test(<name> [libraries...])
function(groundseen_add_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE Qt6::Test groundseen_warnings ${ARGN})
    add_test(NAME ${name} COMMAND ${name})
    if(WIN32)
        # Let ctest find the Qt DLLs without changing the system PATH, and make Qt
        # print results even when there is no console, so that ctest can show them.
        set_tests_properties(${name} PROPERTIES ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>;QT_FORCE_STDERR_LOGGING=set:1")
    endif()
endfunction()

groundseen_add_test(tst_time_range groundseen_core)
groundseen_add_test(tst_flight_store groundseen_core)
groundseen_add_test(tst_flight_summary groundseen_core)
groundseen_add_test(tst_analysis groundseen_analysis)
groundseen_add_test(tst_link_quality groundseen_core)
groundseen_add_test(tst_chart_series groundseen_core)
groundseen_add_test(tst_message_decoder groundseen_mavlink)

groundseen_add_test(tst_tlog_reader groundseen_sources)
groundseen_add_test(tst_event_text groundseen_models)
groundseen_add_test(tst_flight_replay groundseen_models)
groundseen_add_test(tst_flight_report groundseen_models)
groundseen_add_test(tst_review_screen
    Qt6::QuickTest groundseen_modelsplugin groundseen_uiplugin)
target_compile_definitions(tst_review_screen PRIVATE
    QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/ui")
# A real window could lose keyboard focus to another program during the test.
set_property(TEST tst_review_screen tst_flight_report APPEND PROPERTY
    ENVIRONMENT_MODIFICATION "QT_QPA_PLATFORM=set:offscreen")

foreach(name tst_tlog_reader tst_flight_replay tst_flight_report)
    target_compile_definitions(${name} PRIVATE
        GROUNDSEEN_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
endforeach()

# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

# Usage: groundseen_add_test(<name> [libraries...])
function(groundseen_add_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE Qt6::Test groundseen_warnings ${ARGN})
    add_test(NAME ${name} COMMAND ${name})
    if(WIN32)
        # Let ctest find the Qt DLLs without changing the system PATH.
        set_tests_properties(${name} PROPERTIES ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    endif()
endfunction()

groundseen_add_test(tst_time_range groundseen_core)
groundseen_add_test(tst_flight_store groundseen_core)
groundseen_add_test(tst_chart_series groundseen_core)
groundseen_add_test(tst_message_decoder groundseen_mavlink)

groundseen_add_test(tst_tlog_reader groundseen_sources)
target_compile_definitions(tst_tlog_reader PRIVATE
    GROUNDSEEN_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")

# SPDX-FileCopyrightText: 2026 Sergey Smirnov
# SPDX-License-Identifier: GPL-3.0-or-later

function(groundseen_add_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE Qt6::Test groundseen_core groundseen_warnings)
    add_test(NAME ${name} COMMAND ${name})
    if(WIN32)
        # Let ctest find the Qt DLLs without changing the system PATH.
        set_tests_properties(${name} PROPERTIES ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    endif()
endfunction()

groundseen_add_test(tst_time_range)

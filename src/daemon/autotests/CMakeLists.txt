# SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause

macro(add_kde_workspace_assist_daemon_unittest _source)
    get_filename_component(_name ${_source} NAME_WE)
    ecm_add_test(${_source} ${_name}.h TEST_NAME ${_name}
        NAME_PREFIX "kde-workspace-assist-daemon-"
        LINK_LIBRARIES Qt::Test kdeworkspaceassistdaemon
    )
    # Tests call troubleshooter built next to them
    add_dependencies(${_name} kde-workspace-assist-troubleshooter)
endmacro()

add_kde_workspace_assist_daemon_unittest(assistanttest.cpp)
add_kde_workspace_assist_daemon_unittest(confirmationmanagertest.cpp)

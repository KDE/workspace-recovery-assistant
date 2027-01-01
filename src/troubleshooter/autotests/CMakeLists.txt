# SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause

macro(add_kde_workspace_assist_troubleshooter_unittest _source)
    get_filename_component(_name ${_source} NAME_WE)
    ecm_add_test(${_source} ${_name}.h TEST_NAME ${_name}
        NAME_PREFIX "kde-workspace-assist-troubleshooter-"
        LINK_LIBRARIES Qt::Test kdeworkspaceassisttroubleshooter
    )
    target_compile_definitions(
        ${_name}
        PRIVATE
            TROUBLESHOOTER_BINARY="$<TARGET_FILE:kde-workspace-assist-troubleshooter>"
    )
    add_dependencies(${_name} kde-workspace-assist-troubleshooter)
endmacro()

add_kde_workspace_assist_troubleshooter_unittest(troubleshooterservertest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(systemmoduletest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(audiomoduletest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(displaymoduletest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(privacyfiltertest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(networkmoduletest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(powermoduletest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(crashmoduletest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(desktopmoduletest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(logmoduletest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(reportmoduletest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(changejournaltest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(actionrunnertest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(audioactionstest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(displayactionstest.cpp)
add_kde_workspace_assist_troubleshooter_unittest(scenariopromptstest.cpp)

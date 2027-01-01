# SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause

macro(add_kde_workspace_assist_applet_unittest _source)
    get_filename_component(_name ${_source} NAME_WE)
    ecm_add_test(${_source} ${_name}.h TEST_NAME ${_name}
        NAME_PREFIX "kde-workspace-assist-applet-"
        LINK_LIBRARIES Qt::Test kdeworkspaceassistappletmodels
    )
endmacro()

add_kde_workspace_assist_applet_unittest(conversationmodeltest.cpp)
add_kde_workspace_assist_applet_unittest(scenariomodeltest.cpp)

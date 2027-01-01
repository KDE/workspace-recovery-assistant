# SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause

add_library(kdeworkspaceassistdaemon STATIC)
ecm_qt_declare_logging_category(kdeworkspaceassistdaemon HEADER kdeworkspaceassist_daemon_debug.h IDENTIFIER KDE_WORKSPACE_ASSIST_DAEMON_LOG
    CATEGORY_NAME org.kde.workspace.assist.daemon DESCRIPTION "kde-workspace-assist (daemon)" EXPORT KDE_WORKSPACE_ASSIST
)

set(kdeworkspaceassistdaemon_dbus_SRCS)
qt_add_dbus_adaptor(kdeworkspaceassistdaemon_dbus_SRCS org.kde.workspace.assist.Assistant.xml assistant.h Assistant assistantadaptor AssistantAdaptor)

target_sources(
    kdeworkspaceassistdaemon
    PRIVATE
        assistant.h
        assistant.cpp
        conversationmanager.h
        conversationmanager.cpp
        confirmationmanager.h
        confirmationmanager.cpp
        troubleshooterclient.h
        troubleshooterclient.cpp
        ${kdeworkspaceassistdaemon_dbus_SRCS}
)

if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        kdeworkspaceassistdaemon
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()

target_compile_definitions(
    kdeworkspaceassistdaemon
    PRIVATE
        KDE_WORKSPACE_ASSIST_TROUBLESHOOTER_BINARY="${KDE_INSTALL_FULL_BINDIR}/kde-workspace-assist-troubleshooter"
)
target_link_libraries(
    kdeworkspaceassistdaemon
    PUBLIC
        Qt::DBus
        Qt::Widgets
        KF6::ConfigCore
        KF6::I18n
        KF6::TextAutoGenerateText
        KF6::TextAutoGenerateTextMcpProtocolCore
)

add_executable(kde-workspace-assistd main.cpp)
target_link_libraries(
    kde-workspace-assistd
    kdeworkspaceassistdaemon
    KF6::CoreAddons
    KF6::I18n
)

install(
    TARGETS
        kde-workspace-assistd
        ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
)

configure_file(org.kde.workspace.assist.service.in ${CMAKE_CURRENT_BINARY_DIR}/org.kde.workspace.assist.service)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/org.kde.workspace.assist.service DESTINATION ${KDE_INSTALL_DBUSSERVICEDIR})
install(FILES org.kde.workspace.assist.Assistant.xml DESTINATION ${KDE_INSTALL_DBUSINTERFACEDIR})

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()

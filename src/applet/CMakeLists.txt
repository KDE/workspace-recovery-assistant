# SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>
# SPDX-License-Identifier: BSD-3-Clause

# Plasma loads applet translations from this domain
remove_definitions(-DTRANSLATION_DOMAIN="kde_workspace_assist")
add_definitions(-DTRANSLATION_DOMAIN="plasma_applet_org.kde.workspace.assist")

# Models are in a static library to be tested
add_library(kdeworkspaceassistappletmodels STATIC)
target_sources(
    kdeworkspaceassistappletmodels
    PRIVATE
        conversationmodel.h
        conversationmodel.cpp
        scenariomodel.h
        scenariomodel.cpp
)
set_target_properties(
    kdeworkspaceassistappletmodels
    PROPERTIES
        POSITION_INDEPENDENT_CODE
            ON
)
target_include_directories(kdeworkspaceassistappletmodels PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(
    kdeworkspaceassistappletmodels
    PUBLIC
        Qt::Core
        KF6::I18n
)

plasma_add_applet(org.kde.workspace.assist
    QML_SOURCES
        qml/main.qml
        qml/HomePage.qml
        qml/ConversationPage.qml
        qml/ToolCallCard.qml
        qml/ConfirmationCard.qml
        qml/ChangesPage.qml
        qml/LanguageModelPage.qml
    CPP_SOURCES
        assistapplet.h
        assistapplet.cpp
)

ecm_qt_declare_logging_category(org.kde.workspace.assist HEADER kdeworkspaceassist_applet_debug.h IDENTIFIER KDE_WORKSPACE_ASSIST_APPLET_LOG
    CATEGORY_NAME org.kde.workspace.assist.applet DESCRIPTION "kde-workspace-assist (applet)" EXPORT KDE_WORKSPACE_ASSIST
)

set(kdeworkspaceassistapplet_dbus_SRCS)
qt_add_dbus_interface(kdeworkspaceassistapplet_dbus_SRCS ../daemon/org.kde.workspace.assist.Assistant.xml assistantinterface)
target_sources(org.kde.workspace.assist PRIVATE ${kdeworkspaceassistapplet_dbus_SRCS})

target_link_libraries(
    org.kde.workspace.assist
    PRIVATE
        kdeworkspaceassistappletmodels
        Qt::DBus
        Qt::Quick
        Plasma::Plasma
        KF6::CoreAddons
        KF6::I18n
        KF6::Notifications
)

install(FILES kde_workspace_assist.notifyrc DESTINATION ${KDE_INSTALL_KNOTIFYRCDIR})

if(BUILD_TESTING)
    add_subdirectory(autotests)
endif()

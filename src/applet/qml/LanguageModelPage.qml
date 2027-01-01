/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.plasma.plasmoid
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.components as PlasmaComponents3
import org.kde.kirigami as Kirigami

// Instance of language model (Ollama, llama.cpp…) and its model
ColumnLayout {
    id: page

    signal closeRequested()

    readonly property var configuration: Plasmoid.languageModelConfiguration
    readonly property var instances: configuration.instances ?? []
    readonly property var models: configuration.models ?? []
    readonly property string currentInstance: configuration.currentInstance ?? ""
    readonly property var currentInstanceData: instances.find(instance => instance.id === currentInstance) ?? null
    readonly property string languageModelStatus: {
        const status = JSON.parse(Plasmoid.daemonStatus || "{}");
        return status.languageModel?.status ?? "";
    }
    // Instance which waits for a confirmation of removal
    property var instanceToRemove: null

    spacing: 0

    Component.onCompleted: Plasmoid.languageModelSettingsOpen = true
    Component.onDestruction: Plasmoid.languageModelSettingsOpen = false

    RowLayout {
        Layout.fillWidth: true
        Layout.margins: Kirigami.Units.smallSpacing

        PlasmaComponents3.ToolButton {
            icon.name: "go-previous"
            text: i18nc("@action:button", "Back")
            display: PlasmaComponents3.AbstractButton.IconOnly
            PlasmaComponents3.ToolTip.text: text
            PlasmaComponents3.ToolTip.visible: hovered
            onClicked: page.closeRequested()
        }

        Kirigami.Heading {
            Layout.fillWidth: true
            level: 3
            text: i18n("Language Model")
            elide: Text.ElideRight
        }
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        Layout.margins: Kirigami.Units.smallSpacing
        type: Kirigami.MessageType.Error
        text: Plasmoid.languageModelConfigurationError
        visible: text.length > 0
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        Layout.margins: Kirigami.Units.smallSpacing
        type: Kirigami.MessageType.Warning
        text: Plasmoid.languageModelError
        visible: text.length > 0 && page.languageModelStatus !== "loading"
    }

    Kirigami.InlineMessage {
        Layout.fillWidth: true
        Layout.margins: Kirigami.Units.smallSpacing
        type: Kirigami.MessageType.Warning
        text: page.instanceToRemove ? i18n("Remove language model \"%1\"?", page.instanceToRemove.name) : ""
        visible: page.instanceToRemove !== null
        actions: [
            Kirigami.Action {
                icon.name: "edit-delete"
                text: i18nc("@action:button", "Remove")
                onTriggered: {
                    Plasmoid.removeLanguageModelInstance(page.instanceToRemove.id);
                    page.instanceToRemove = null;
                }
            },
            Kirigami.Action {
                icon.name: "dialog-cancel"
                text: i18nc("@action:button", "Cancel")
                onTriggered: page.instanceToRemove = null
            }
        ]
    }

    PlasmaComponents3.ScrollView {
        id: scrollView

        Layout.fillWidth: true
        Layout.fillHeight: true
        contentWidth: availableWidth

        ColumnLayout {
            width: scrollView.availableWidth
            spacing: Kirigami.Units.smallSpacing

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: Kirigami.Units.largeSpacing
                Layout.rightMargin: Kirigami.Units.largeSpacing

                PlasmaExtras.Heading {
                    Layout.fillWidth: true
                    level: 4
                    text: i18n("Instances")
                }

                PlasmaComponents3.ToolButton {
                    icon.name: "list-add"
                    text: i18nc("@action:button", "Add Instance…")
                    PlasmaComponents3.ToolTip.text: i18n("Add a language model (Ollama, llama.cpp, LM Studio…)")
                    PlasmaComponents3.ToolTip.visible: hovered
                    onClicked: Plasmoid.showConfigureDialog()
                }
            }

            Repeater {
                model: page.instances

                PlasmaComponents3.ItemDelegate {
                    id: delegate

                    required property var modelData
                    readonly property bool current: modelData.id === page.currentInstance
                    // Daemon refuses remote language models without agreement of user
                    readonly property bool allowed: modelData.local || (page.configuration.remoteAllowed ?? false)

                    Layout.fillWidth: true
                    highlighted: current
                    Accessible.name: modelData.name
                    Accessible.description: description.text
                    // Not disabled: instance can still be removed
                    onClicked: {
                        if (allowed && !current) {
                            Plasmoid.setCurrentLanguageModelInstance(modelData.id);
                        }
                    }

                    contentItem: RowLayout {
                        spacing: Kirigami.Units.smallSpacing

                        Kirigami.Icon {
                            Layout.preferredWidth: Kirigami.Units.iconSizes.small
                            Layout.preferredHeight: Kirigami.Units.iconSizes.small
                            source: delegate.current ? "checkmark" : (delegate.modelData.local ? "computer" : "network-server")
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 0

                            PlasmaComponents3.Label {
                                Layout.fillWidth: true
                                text: delegate.modelData.name
                                elide: Text.ElideRight
                                font.bold: delegate.current
                                opacity: delegate.allowed ? 1 : 0.5
                            }
                            PlasmaComponents3.Label {
                                id: description

                                Layout.fillWidth: true
                                text: {
                                    if (!delegate.allowed) {
                                        return i18n("Remote server, not allowed");
                                    }
                                    const location = delegate.modelData.local ? i18n("Local") : i18n("Remote server");
                                    return delegate.modelData.model.length > 0 ? i18nc("location — model", "%1 — %2", location, delegate.modelData.model)
                                                                               : location;
                                }
                                elide: Text.ElideRight
                                font: Kirigami.Theme.smallFont
                                opacity: 0.7
                            }
                        }

                        PlasmaComponents3.ToolButton {
                            icon.name: "configure"
                            text: i18nc("@action:button", "Configure")
                            display: PlasmaComponents3.AbstractButton.IconOnly
                            Accessible.description: i18n("Configure %1", delegate.modelData.name)
                            PlasmaComponents3.ToolTip.text: i18n("Configure server address and options")
                            PlasmaComponents3.ToolTip.visible: hovered
                            onClicked: Plasmoid.configureLanguageModelInstance(delegate.modelData.id)
                        }

                        PlasmaComponents3.ToolButton {
                            icon.name: "edit-delete"
                            text: i18nc("@action:button", "Remove")
                            display: PlasmaComponents3.AbstractButton.IconOnly
                            Accessible.description: i18n("Remove %1", delegate.modelData.name)
                            PlasmaComponents3.ToolTip.text: text
                            PlasmaComponents3.ToolTip.visible: hovered
                            onClicked: page.instanceToRemove = delegate.modelData
                        }
                    }
                }
            }

            PlasmaExtras.PlaceholderMessage {
                Layout.fillWidth: true
                Layout.margins: Kirigami.Units.largeSpacing
                visible: page.instances.length === 0
                iconName: "dialog-messages"
                text: i18n("No language model is configured")
                explanation: i18n("Install a local language model like Ollama, then add an instance.")
                helpfulAction: Kirigami.Action {
                    icon.name: "internet-services"
                    text: i18nc("@action:button", "Ollama Website")
                    onTriggered: Qt.openUrlExternally("https://ollama.com")
                }
            }

            PlasmaExtras.Heading {
                Layout.fillWidth: true
                Layout.leftMargin: Kirigami.Units.largeSpacing
                Layout.rightMargin: Kirigami.Units.largeSpacing
                Layout.topMargin: Kirigami.Units.largeSpacing
                visible: page.currentInstanceData !== null
                level: 4
                text: i18n("Model")
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: Kirigami.Units.largeSpacing
                Layout.rightMargin: Kirigami.Units.largeSpacing
                visible: page.currentInstanceData !== null

                PlasmaComponents3.ComboBox {
                    id: modelComboBox

                    Layout.fillWidth: true
                    visible: page.models.length > 0
                    model: page.models
                    // Several identifiers (aliases) can have the same name
                    textRole: "identifier"
                    valueRole: "identifier"
                    // Without selected model, assistant can't answer
                    displayText: currentIndex < 0 ? i18n("Select a model…") : currentText
                    currentIndex: indexOfValue(page.currentInstanceData?.model ?? "")
                    Accessible.name: i18n("Model")
                    onActivated: Plasmoid.setCurrentLanguageModel(currentValue)
                }

                PlasmaComponents3.BusyIndicator {
                    Layout.preferredWidth: Kirigami.Units.iconSizes.small
                    Layout.preferredHeight: Kirigami.Units.iconSizes.small
                    visible: page.languageModelStatus === "loading"
                    running: visible
                }

                PlasmaComponents3.Label {
                    Layout.fillWidth: true
                    visible: page.models.length === 0
                    text: page.languageModelStatus === "loading" ? i18n("Loading models…")
                                                                : i18n("No model is available. Check that the server is running and that a model is installed (\"ollama pull\").")
                    wrapMode: Text.Wrap
                }
            }

            PlasmaComponents3.Label {
                Layout.fillWidth: true
                Layout.leftMargin: Kirigami.Units.largeSpacing
                Layout.rightMargin: Kirigami.Units.largeSpacing
                visible: page.currentInstanceData !== null && page.models.length > 0
                text: i18n("Choose a model which supports tools, the assistant uses them to diagnose problems.")
                wrapMode: Text.Wrap
                font: Kirigami.Theme.smallFont
                opacity: 0.7
            }
        }
    }
}

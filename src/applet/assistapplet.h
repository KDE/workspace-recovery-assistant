/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <Plasma/Applet>
#include <QAbstractListModel>
#include <QHash>
#include <QPointer>
#include <QVariantMap>
#include <functional>

class ConversationModel;
class KNotification;
class QDBusPendingCall;
class OrgKdeWorkspaceAssistAssistantInterface;
class QDBusServiceWatcher;
class ScenarioModel;

// Applet: user interface of kde-workspace-assistd (D-Bus)
class AssistApplet : public Plasma::Applet
{
    Q_OBJECT
    Q_PROPERTY(bool daemonAvailable READ daemonAvailable NOTIFY daemonAvailableChanged)
    Q_PROPERTY(QString daemonStatus READ daemonStatus NOTIFY daemonStatusChanged)
    // Error of language model reported by daemon (not configured, remote model refused…)
    Q_PROPERTY(QString languageModelError READ languageModelError NOTIFY daemonStatusChanged)
    Q_PROPERTY(QAbstractListModel *scenarioModel READ scenarioModel CONSTANT)
    Q_PROPERTY(QAbstractListModel *conversationModel READ conversationModel CONSTANT)
    // Conversation page is shown
    Q_PROPERTY(bool conversationOpen READ conversationOpen NOTIFY conversationOpenChanged)
    // Waiting for answer of assistant
    Q_PROPERTY(bool answerInProgress READ answerInProgress NOTIFY answerInProgressChanged)
    // JSON objects: id, title, dateTime (most recent first)
    Q_PROPERTY(QVariantList recentConversations READ recentConversations NOTIFY recentConversationsChanged)
    // Assistant can change system (after a confirmation of user)
    Q_PROPERTY(bool actionsAllowed READ actionsAllowed NOTIFY daemonStatusChanged)
    // A confirmation waits for an answer of user
    Q_PROPERTY(bool confirmationPending READ confirmationPending NOTIFY confirmationPendingChanged)
    // JSON objects: id, dateTime, tool, summary, undoable, undone (most recent first)
    Q_PROPERTY(QVariantList changes READ changes NOTIFY changesChanged)
    // Error of last undo
    Q_PROPERTY(QString changesError READ changesError NOTIFY changesChanged)
    // Popup of applet is shown (set by QML): confirmations are notified when it's closed
    Q_PROPERTY(bool popupOpen READ popupOpen WRITE setPopupOpen NOTIFY popupOpenChanged)
    // Configuration sent by daemon: currentInstance, remoteAllowed, instances (id, name, local, model), models (identifier, name)
    Q_PROPERTY(QVariantMap languageModelConfiguration READ languageModelConfiguration NOTIFY languageModelConfigurationChanged)
    // Error of last change of language model configuration
    Q_PROPERTY(QString languageModelConfigurationError READ languageModelConfigurationError NOTIFY languageModelConfigurationChanged)
    // Settings page of language model is shown (set by QML): configuration is refreshed while it's shown
    Q_PROPERTY(bool languageModelSettingsOpen READ languageModelSettingsOpen WRITE setLanguageModelSettingsOpen NOTIFY languageModelSettingsOpenChanged)
public:
    AssistApplet(QObject *parent, const KPluginMetaData &data, const QVariantList &args);
    ~AssistApplet() override;

    [[nodiscard]] bool daemonAvailable() const;
    // JSON status sent by daemon
    [[nodiscard]] QString daemonStatus() const;
    [[nodiscard]] QString languageModelError() const;
    [[nodiscard]] QAbstractListModel *scenarioModel() const;
    [[nodiscard]] QAbstractListModel *conversationModel() const;
    [[nodiscard]] bool conversationOpen() const;
    [[nodiscard]] bool answerInProgress() const;
    [[nodiscard]] QVariantList recentConversations() const;
    [[nodiscard]] bool actionsAllowed() const;
    [[nodiscard]] bool confirmationPending() const;
    [[nodiscard]] QVariantList changes() const;
    [[nodiscard]] QString changesError() const;
    [[nodiscard]] bool popupOpen() const;
    void setPopupOpen(bool open);
    [[nodiscard]] QVariantMap languageModelConfiguration() const;
    [[nodiscard]] QString languageModelConfigurationError() const;
    [[nodiscard]] bool languageModelSettingsOpen() const;
    void setLanguageModelSettingsOpen(bool open);

    // Starts daemon by D-Bus activation
    Q_INVOKABLE void startDaemon();
    // Sends \a text in current conversation, a conversation is created when none is open
    Q_INVOKABLE void sendMessage(const QString &text);
    // Guided scenario of server (identifier of scenario model). Without language model, its diagnostic tools are run
    Q_INVOKABLE void startScenario(const QString &scenario);
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void openConversation(const QString &identifier);
    // Back to home page
    Q_INVOKABLE void closeConversation();
    Q_INVOKABLE void refreshConversations();
    // Removes all conversations (except those whose answer is in progress)
    Q_INVOKABLE void clearConversations();
    // \a answer: 0 deny, 1 allow, 2 always allow this tool
    Q_INVOKABLE void confirm(const QString &requestId, int answer);
    Q_INVOKABLE void setActionsAllowed(bool allowed);
    Q_INVOKABLE void refreshChanges();
    Q_INVOKABLE void undoChange(const QString &changeId);
    // Dialog of ktextaddons to choose language model (shown by daemon)
    Q_INVOKABLE void showConfigureDialog();
    Q_INVOKABLE void setCurrentLanguageModelInstance(const QString &instance);
    Q_INVOKABLE void removeLanguageModelInstance(const QString &instance);
    // Model of current instance
    Q_INVOKABLE void setCurrentLanguageModel(const QString &model);
    // Dialog of instance (server URL, options…) shown by daemon
    Q_INVOKABLE void configureLanguageModelInstance(const QString &instance);

Q_SIGNALS:
    void daemonAvailableChanged();
    void daemonStatusChanged();
    void conversationOpenChanged();
    void answerInProgressChanged();
    void recentConversationsChanged();
    void confirmationPendingChanged();
    void changesChanged();
    void popupOpenChanged();
    void languageModelConfigurationChanged();
    void languageModelSettingsOpenChanged();

private:
    void setDaemonAvailable(bool available);
    void setDaemonStatus(const QString &status);
    void fetchStatus();
    void setConversationOpen(bool open);
    void setAnswerInProgress(bool inProgress);
    void send(const QString &text);
    // Opens conversation, shows \a userMessage and calls \a request when conversation exists
    void startRequest(const QString &userMessage, const std::function<void()> &request);
    void runQuickDiagnostic(const QString &scenario);
    void refreshScenarios();
    void showError(const QString &error);
    void updateConfirmationPending();
    void notifyConfirmation(const QString &requestId, const QString &summary, const QString &risk);
    void refreshLanguageModelConfiguration();
    // \a call returns an error, empty on success
    void changeLanguageModelConfiguration(const QDBusPendingCall &call);

    OrgKdeWorkspaceAssistAssistantInterface *const mInterface;
    QDBusServiceWatcher *const mServiceWatcher;
    ScenarioModel *const mScenarioModel;
    ConversationModel *const mConversationModel;
    QString mDaemonStatus;
    QString mConversationId;
    // Scenario waiting for its answer
    QString mScenario;
    QVariantList mRecentConversations;
    QVariantList mChanges;
    QString mChangesError;
    QVariantMap mLanguageModelConfiguration;
    QString mLanguageModelConfigurationError;
    bool mDaemonAvailable = false;
    bool mConversationOpen = false;
    bool mAnswerInProgress = false;
    bool mConfirmationPending = false;
    bool mPopupOpen = false;
    bool mLanguageModelSettingsOpen = false;
    // Notifications of confirmations, by request
    QHash<QString, QPointer<KNotification>> mNotifications;
};

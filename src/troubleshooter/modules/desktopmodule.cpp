/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "desktopmodule.h"
#include "backends/commandrunner.h"
#include "core/toolhelpers.h"
#include <KLocalizedString>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusVariant>
#include <QDateTime>
#include <QJsonArray>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerProtocolManager>
#include <TextAutoGenerateTextMcpProtocolCore/McpProtocolServerToolCall>

using namespace Qt::Literals::StringLiterals;
using namespace TextAutoGenerateTextMcpProtocolCore;

namespace
{
const QString kwinService = u"org.kde.KWin"_s;
const QString plasmashellUnit = u"plasma-plasmashell.service"_s;

// Calls \a callback with reply of \a message, it's not called if \a context is deleted
void callDBus(const QDBusMessage &message, QObject *context, const std::function<void(const QDBusMessage &reply)> &callback)
{
    auto watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context, [callback](QDBusPendingCallWatcher *call) {
        call->deleteLater();
        callback(call->reply());
    });
}

QDBusMessage propertiesMessage(const QString &path, const QString &interface, const QString &property = {})
{
    QDBusMessage message = QDBusMessage::createMethodCall(kwinService, path, u"org.freedesktop.DBus.Properties"_s, property.isEmpty() ? u"GetAll"_s : u"Get"_s);
    message.setArguments(property.isEmpty() ? QVariantList{interface} : QVariantList{interface, property});
    return message;
}

DesktopService serviceFromProperties(const QMap<QString, QString> &properties)
{
    DesktopService service;
    service.unit = properties.value(u"Id"_s);
    service.loadState = properties.value(u"LoadState"_s);
    service.activeState = properties.value(u"ActiveState"_s);
    service.subState = properties.value(u"SubState"_s);
    service.restarts = properties.value(u"NRestarts"_s).toInt();
    // --timestamp=unix: "@1793720441"
    if (const QString timestamp = properties.value(u"ActiveEnterTimestamp"_s); timestamp.startsWith(u'@')) {
        service.activeSinceSec = timestamp.mid(1).toLongLong();
    }
    return service;
}

// Status is sent when systemctl and KWin answered
struct StatusRequest {
    DesktopStatus status;
    int pending = 3;
};
}

const QStringList &DesktopModule::serviceUnits()
{
    static const QStringList units{
        plasmashellUnit,
        u"plasma-kwin_wayland.service"_s,
        u"plasma-kwin_x11.service"_s,
        u"plasma-kded6.service"_s,
        u"plasma-xdg-desktop-portal-kde.service"_s,
        u"plasma-polkit-agent.service"_s,
        u"plasma-powerdevil.service"_s,
    };
    return units;
}

QList<DesktopService> DesktopModule::parseServices(const QByteArray &output)
{
    QList<DesktopService> result;
    QMap<QString, QString> properties;
    const auto addService = [&result, &properties]() {
        if (!properties.isEmpty()) {
            if (const DesktopService service = serviceFromProperties(properties); !service.unit.isEmpty() && service.loadState != "not-found"_L1) {
                result.append(service);
            }
            properties.clear();
        }
    };
    const QList<QByteArray> lines = output.split('\n');
    for (const QByteArray &line : lines) {
        if (line.trimmed().isEmpty()) {
            addService();
            continue;
        }
        if (const qsizetype separator = line.indexOf('='); separator > 0) {
            properties.insert(QString::fromUtf8(line.left(separator)), QString::fromUtf8(line.mid(separator + 1)).trimmed());
        }
    }
    addService();
    return result;
}

QJsonObject DesktopModule::statusToJson(const DesktopStatus &status)
{
    QJsonArray services;
    for (const DesktopService &service : status.services) {
        QJsonObject object{
            {u"unit"_s, service.unit},
            {u"activeState"_s, service.activeState},
            {u"subState"_s, service.subState},
            {u"restarts"_s, service.restarts},
        };
        if (service.activeSinceSec > 0) {
            object.insert(u"activeSince"_s, QDateTime::fromSecsSinceEpoch(service.activeSinceSec).toString(Qt::ISODate));
        }
        services.append(object);
    }
    QJsonObject compositor{{u"available"_s, status.compositor.available}};
    if (status.compositor.available) {
        compositor.insert(u"active"_s, status.compositor.active);
        compositor.insert(u"possible"_s, status.compositor.possible);
        compositor.insert(u"type"_s, status.compositor.type);
        compositor.insert(u"openGLIsBroken"_s, status.compositor.openGLIsBroken);
        compositor.insert(u"platformRequiresCompositing"_s, status.compositor.platformRequiresCompositing);
        compositor.insert(u"loadedEffects"_s, QJsonArray::fromStringList(status.compositor.loadedEffects));
        if (!status.compositor.notPossibleReason.isEmpty()) {
            compositor.insert(u"notPossibleReason"_s, status.compositor.notPossibleReason);
        }
    }
    return QJsonObject{
        {u"sessionType"_s, status.sessionType},
        {u"services"_s, services},
        {u"compositor"_s, compositor},
        {u"hints"_s, QJsonArray::fromStringList(hints(status))},
    };
}

QStringList DesktopModule::hints(const DesktopStatus &status)
{
    QStringList result;
    for (const DesktopService &service : status.services) {
        if (service.activeState == "failed"_L1) {
            result.append(u"Service %1 failed: read its journal (read_journal with unit %1)"_s.arg(service.unit));
        } else if (service.unit == plasmashellUnit && service.activeState != "active"_L1) {
            result.append(u"Plasma shell is not running: panels and desktop are missing"_s);
        }
        if (service.restarts > 0) {
            result.append(u"Service %1 was restarted %2 times after a crash (see list_recent_crashes)"_s.arg(service.unit).arg(service.restarts));
        }
    }
    if (!status.compositor.available) {
        result.append(u"KWin doesn't answer: window manager is not running or is frozen"_s);
    } else {
        if (status.compositor.openGLIsBroken) {
            result.append(u"KWin disabled OpenGL compositing after a crash of graphic driver"_s);
        }
        if (!status.compositor.active && !status.compositor.platformRequiresCompositing) {
            QString hint = u"Compositing is disabled: no transparency, no effects, windows may tear"_s;
            if (!status.compositor.notPossibleReason.isEmpty()) {
                hint += u" (%1)"_s.arg(status.compositor.notPossibleReason);
            }
            result.append(hint);
        }
    }
    return result;
}

void DesktopModule::registerTools(McpProtocolServerProtocolManager *manager, CommandRunner *runner)
{
    const ToolHelpers::ToolGroup group{u"desktop"_s, i18nc("@title tools group", "Desktop")};

    ToolHelpers::addFunctionTool(
        manager,
        ToolHelpers::createTool(u"get_desktop_status"_s,
                                i18nc("@title tool", "Desktop Status"),
                                u"Get state of Plasma session: services (plasmashell, KWin, kded…) with their restarts after crashes, and KWin "
                                "compositor (active, OpenGL disabled, loaded effects). Result contains hints about obvious problems. Use it when "
                                "panels, desktop, windows or effects don't work, or when the desktop is slow or freezes."_s,
                                ToolHelpers::ToolKind::Diagnostic,
                                group),
        [runner](McpProtocolServerToolCall *call) {
            auto request = std::make_shared<StatusRequest>();
            request->status.sessionType = qEnvironmentVariable("XDG_SESSION_TYPE");
            const auto done = [call, request]() {
                if (--request->pending > 0) {
                    return;
                }
                const DesktopStatus &status = request->status;
                QString summary = u"%1 session"_s.arg(status.sessionType.isEmpty() ? u"Unknown"_s : status.sessionType);
                if (status.compositor.available) {
                    summary += status.compositor.active ? u", compositing active"_s : u", compositing disabled"_s;
                }
                if (const QStringList problems = hints(status); !problems.isEmpty()) {
                    summary += u". "_s + problems.join(u". "_s);
                }
                ToolHelpers::finishWithJson(call, statusToJson(status), summary);
            };

            // Read only: systemctl show doesn't change units. Errors are ignored: session can be started without systemd
            QStringList arguments{u"--user"_s,
                                  u"show"_s,
                                  u"--timestamp=unix"_s,
                                  u"-p"_s,
                                  u"Id,LoadState,ActiveState,SubState,NRestarts,ActiveEnterTimestamp"_s};
            arguments += serviceUnits();
            runner->run(CommandRunner::Command::Systemctl, arguments, call, [request, done](const QByteArray &output, const QString &error) {
                if (error.isEmpty()) {
                    request->status.services = parseServices(output);
                }
                done();
            });

            callDBus(propertiesMessage(u"/Compositor"_s, u"org.kde.kwin.Compositing"_s), call, [request, done](const QDBusMessage &reply) {
                if (reply.type() == QDBusMessage::ReplyMessage) {
                    const QVariantMap properties = qdbus_cast<QVariantMap>(reply.arguments().value(0));
                    CompositorStatus &compositor = request->status.compositor;
                    compositor.available = true;
                    compositor.active = properties.value(u"active"_s).toBool();
                    compositor.possible = properties.value(u"compositingPossible"_s, true).toBool();
                    compositor.notPossibleReason = properties.value(u"compositingNotPossibleReason"_s).toString();
                    compositor.type = properties.value(u"compositingType"_s).toString();
                    compositor.openGLIsBroken = properties.value(u"openGLIsBroken"_s).toBool();
                    compositor.platformRequiresCompositing = properties.value(u"platformRequiresCompositing"_s).toBool();
                }
                done();
            });

            callDBus(propertiesMessage(u"/Effects"_s, u"org.kde.kwin.Effects"_s, u"loadedEffects"_s), call, [request, done](const QDBusMessage &reply) {
                if (reply.type() == QDBusMessage::ReplyMessage) {
                    QStringList effects = reply.arguments().value(0).value<QDBusVariant>().variant().toStringList();
                    effects.sort();
                    request->status.compositor.loadedEffects = effects;
                }
                done();
            });
        });
}

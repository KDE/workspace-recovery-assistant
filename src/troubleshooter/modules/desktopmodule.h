/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <QStringList>

class CommandRunner;
namespace TextAutoGenerateTextMcpProtocolCore
{
class McpProtocolServerProtocolManager;
}

// systemd unit of user session (systemctl --user show)
struct DesktopService {
    QString unit;
    QString loadState; // loaded, not-found…
    QString activeState; // active, inactive, failed…
    QString subState; // running, dead…
    int restarts = 0; // automatic restarts after a crash
    qint64 activeSinceSec = 0; // seconds since epoch, 0 if unknown
};

// KWin compositor (D-Bus org.kde.KWin)
struct CompositorStatus {
    bool available = false; // KWin answered
    bool active = false;
    bool possible = true;
    QString notPossibleReason;
    QString type; // gl2, qpainter…
    bool openGLIsBroken = false;
    bool platformRequiresCompositing = false; // Wayland: compositing can't be disabled
    QStringList loadedEffects;
};

struct DesktopStatus {
    QString sessionType; // wayland or x11
    QList<DesktopService> services;
    CompositorStatus compositor;
};

// Tool get_desktop_status: Plasma services and KWin compositor
namespace DesktopModule
{
void registerTools(TextAutoGenerateTextMcpProtocolCore::McpProtocolServerProtocolManager *manager, CommandRunner *runner);

// Units of Plasma session which are checked
[[nodiscard]] const QStringList &serviceUnits();
// Output of "systemctl show": blocks of key=value separated by empty lines. Units not found are ignored.
[[nodiscard]] QList<DesktopService> parseServices(const QByteArray &output);
[[nodiscard]] QJsonObject statusToJson(const DesktopStatus &status);
// Obvious problems (Plasma shell stopped, crashed services, compositing disabled…)
[[nodiscard]] QStringList hints(const DesktopStatus &status);
}

/*
  SPDX-FileCopyrightText: 2026-2027 Laurent Montel <montel@kde.org>

  SPDX-License-Identifier: GPL-2.0-or-later
*/
#include "desktopmoduletest.h"
#include "modules/desktopmodule.h"
#include <QJsonArray>
#include <QTest>

using namespace Qt::Literals::StringLiterals;
QTEST_GUILESS_MAIN(DesktopModuleTest)

DesktopModuleTest::DesktopModuleTest(QObject *parent)
    : QObject{parent}
{
}

void DesktopModuleTest::shouldParseServices()
{
    const QByteArray output =
        "Id=plasma-plasmashell.service\n"
        "LoadState=loaded\n"
        "ActiveState=active\n"
        "SubState=running\n"
        "ActiveEnterTimestamp=@1793720441\n"
        "NRestarts=2\n"
        "\n"
        // Unit of X11 session is not installed or not used
        "Id=plasma-kwin_x11.service\n"
        "LoadState=not-found\n"
        "ActiveState=inactive\n"
        "SubState=dead\n"
        "ActiveEnterTimestamp=\n"
        "NRestarts=0\n"
        "\n"
        "Id=plasma-kded6.service\n"
        "LoadState=loaded\n"
        "ActiveState=failed\n"
        "SubState=failed\n"
        "ActiveEnterTimestamp=\n"
        "NRestarts=0\n";
    const QList<DesktopService> services = DesktopModule::parseServices(output);
    QCOMPARE(services.count(), 2);
    QCOMPARE(services.at(0).unit, u"plasma-plasmashell.service"_s);
    QCOMPARE(services.at(0).activeState, u"active"_s);
    QCOMPARE(services.at(0).restarts, 2);
    QCOMPARE(services.at(0).activeSinceSec, 1793720441);
    QCOMPARE(services.at(1).unit, u"plasma-kded6.service"_s);
    QCOMPARE(services.at(1).activeSinceSec, 0);

    QVERIFY(DesktopModule::parseServices({}).isEmpty());
}

void DesktopModuleTest::shouldReportServiceProblems()
{
    DesktopStatus status;
    status.sessionType = u"wayland"_s;
    status.compositor.available = true;
    status.compositor.active = true;
    status.compositor.platformRequiresCompositing = true;
    status.services = {
        {.unit = u"plasma-plasmashell.service"_s, .loadState = u"loaded"_s, .activeState = u"inactive"_s, .subState = u"dead"_s, .restarts = 3},
        {.unit = u"plasma-kded6.service"_s, .loadState = u"loaded"_s, .activeState = u"failed"_s, .subState = u"failed"_s},
        {.unit = u"plasma-kwin_wayland.service"_s, .loadState = u"loaded"_s, .activeState = u"active"_s, .subState = u"running"_s},
    };
    const QStringList hints = DesktopModule::hints(status);
    QCOMPARE(hints.count(), 3);
    QVERIFY(hints.at(0).startsWith("Plasma shell is not running"_L1));
    QVERIFY(hints.at(1).contains("restarted 3 times"_L1));
    QVERIFY(hints.at(2).startsWith("Service plasma-kded6.service failed"_L1));

    const QJsonObject result = DesktopModule::statusToJson(status);
    QCOMPARE(result.value("services"_L1).toArray().count(), 3);
    QVERIFY(!result.value("services"_L1).toArray().first().toObject().contains("activeSince"_L1));
    QCOMPARE(result.value("hints"_L1).toArray().count(), 3);
}

void DesktopModuleTest::shouldReportCompositorProblems()
{
    DesktopStatus status;
    QCOMPARE(DesktopModule::hints(status), QStringList{u"KWin doesn't answer: window manager is not running or is frozen"_s});
    QCOMPARE(DesktopModule::statusToJson(status).value("compositor"_L1).toObject().count(), 1);

    // X11: compositing can be disabled
    status.sessionType = u"x11"_s;
    status.compositor.available = true;
    status.compositor.possible = false;
    status.compositor.notPossibleReason = u"No OpenGL"_s;
    status.compositor.openGLIsBroken = true;
    const QStringList hints = DesktopModule::hints(status);
    QCOMPARE(hints.count(), 2);
    QVERIFY(hints.at(0).contains("OpenGL"_L1));
    QVERIFY(hints.at(1).endsWith("(No OpenGL)"_L1));
    QCOMPARE(DesktopModule::statusToJson(status).value("compositor"_L1).toObject().value("notPossibleReason"_L1).toString(), u"No OpenGL"_s);

    // Wayland: compositing is always active
    status.compositor = CompositorStatus();
    status.compositor.available = true;
    status.compositor.active = true;
    status.compositor.type = u"gl2"_s;
    status.compositor.platformRequiresCompositing = true;
    status.compositor.loadedEffects = {u"blur"_s};
    QVERIFY(DesktopModule::hints(status).isEmpty());
    QCOMPARE(DesktopModule::statusToJson(status).value("compositor"_L1).toObject().value("loadedEffects"_L1).toArray().count(), 1);
}

#include "moc_desktopmoduletest.cpp"

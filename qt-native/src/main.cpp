#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QFontDatabase>
#include <QDebug>
#include <QFileInfo>
#include <QQuickWindow>
#include <QTimer>
#include "AgentClient.h"

static QString loadFont(const QString &path) {
    const int id = QFontDatabase::addApplicationFont(path);
    if (id < 0) { qWarning() << "[font] failed:" << path; return {}; }
    const auto fams = QFontDatabase::applicationFontFamilies(id);
    return fams.isEmpty() ? QString() : fams.first();
}

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("Logi Options+ (native)");

    const QString base = ":/qt/qml/LogiNative/fonts/";
    const QString ui = loadFont(base + "BrownPro-Regular.ttf");
    loadFont(base + "BrownPro-Bold.ttf");
    loadFont(base + "BrownPro-Light.ttf");
    const QString icon = loadFont(base + "iconfont.ttf");
    qInfo() << "[font] ui=" << ui << " icon=" << icon;

    AgentClient agent;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("agent", &agent);
    engine.rootContext()->setContextProperty("uiFont", ui.isEmpty() ? QStringLiteral("Helvetica Neue") : ui);
    engine.rootContext()->setContextProperty("iconFont", icon);
    // test hook: LOGIQT_OPEN=<deviceId> auto-navigates to that device on startup
    engine.rootContext()->setContextProperty("autoOpen", qEnvironmentVariable("LOGIQT_OPEN"));
    engine.rootContext()->setContextProperty("autoTab", qEnvironmentVariableIntValue("LOGIQT_TAB"));
    engine.rootContext()->setContextProperty("autoLight", qEnvironmentVariableIsSet("LOGIQT_LIGHT"));
    engine.rootContext()->setContextProperty("autoDialog", qEnvironmentVariableIsSet("LOGIQT_DIALOG"));
    engine.loadFromModule("LogiNative", "Main");
    if (engine.rootObjects().isEmpty())
        return -1;

    // socket: argv[1], else $LOGICONNECT_SOCKET, else a running hidagent, else the mock agent
    QString sockPath = (argc > 1) ? QString::fromLocal8Bit(argv[1])
                                  : qEnvironmentVariable("LOGICONNECT_SOCKET");
    if (sockPath.isEmpty()) {
        const QString rt = qEnvironmentVariable("XDG_RUNTIME_DIR");
        const QString hidagent = rt.isEmpty()
            ? QStringLiteral("/tmp/logiconnect-%1.sock").arg(qEnvironmentVariable("USER"))
            : rt + QStringLiteral("/logiconnect.sock");
        sockPath = QFileInfo::exists(hidagent) ? hidagent : QStringLiteral("/tmp/logiconn_mock.sock");
    }
    agent.start(sockPath);

    // test hook: LOGIQT_GRAB=<file.png> renders the window to a file after 2.5 s and exits
    const QString grab = qEnvironmentVariable("LOGIQT_GRAB");
    if (!grab.isEmpty()) {
        QTimer::singleShot(2500, &app, [&engine, grab] {
            if (auto *w = qobject_cast<QQuickWindow *>(engine.rootObjects().first()))
                w->grabWindow().save(grab);
            QCoreApplication::quit();
        });
    }
    return app.exec();
}

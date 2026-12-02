// hidagent: talks HID++ directly to Logitech devices (hidraw on Linux, hidapi on
// macOS / Windows) and serves the
// LogiConn protocol, so the Qt client works without the Logi agent.
//   hidagent [--simulate] [--socket PATH] [--settings FILE]
#include "../LogiConnFrame.h"
#include "../SocketPath.h"
#include "HidBackend.h"
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDebug>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalServer>
#include <QLocalSocket>
#include <QStandardPaths>


static QJsonValue handle(HidBackend &backend, const QJsonObject &req) {
    const QString verb = req.value("verb").toString("GET");
    QString path = req.value("path").toString();
    while (path.endsWith('/')) path.chop(1);
    if (path.endsWith("/devices")) return backend.devices();
    if (path.contains("/devices/")) {
        const QString id = path.section('/', -1);
        if (verb == "SET" || verb == "PATCH" || verb == "POST")
            return backend.apply(id, req.value("payload").toObject());
        return backend.device(id);
    }
    // --simulate only: press/release controls on the simulated mouse (or keyboard),
    // payload {"cids": ["0x0053"], "device": "mouse" | "keyboard"} (empty list = all released)
    if (path == QLatin1String("/simulate/press") && backend.simMouse()) {
        const QJsonObject pl = req.value("payload").toObject();
        std::vector<uint16_t> cids;
        for (const QJsonValue &v : pl.value("cids").toArray())
            cids.push_back(uint16_t(v.toString().toUInt(nullptr, 0)));
        hid::SimDevice *target = backend.simMouse();
        if (pl.value("device").toString() == QLatin1String("keyboard") && backend.simKeyboard())
            target = backend.simKeyboard();
        // {"rawxy": [dx, dy]}: movement while a gesture button is held
        const QJsonArray xy = pl.value("rawxy").toArray();
        if (xy.size() == 2) target->moveRawXY(xy[0].toInt(), xy[1].toInt());
        else target->pressButtons(cids);
        return QJsonObject{{"queued", int(cids.size())}};
    }
    if (path.endsWith("/permissions"))
        return QJsonObject{{"accessibility", "GRANTED"}, {"inputMonitoring", "GRANTED"}};
    return QJsonObject{};
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    app.setApplicationName("logiconnect");

    QCommandLineParser cli;
    cli.setApplicationDescription("HID++ device backend for the logiconnect client");
    cli.addHelpOption();
    QCommandLineOption simOpt("simulate", "Serve a simulated MX Anywhere 3S and MX Keys S instead of hidraw devices.");
    QCommandLineOption sockOpt("socket", "LogiConn socket path.", "path", logiconn::hidagentSocket());
    QCommandLineOption setOpt("settings", "Settings file.", "file",
                              QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) +
                                  "/hidagent.json");
    cli.addOptions({simOpt, sockOpt, setOpt});
    cli.process(app);

    HidBackend backend(cli.isSet(simOpt), cli.value(setOpt));
    QList<QLocalSocket *> clients;

    const QString sock = cli.value(sockOpt);
    QLocalServer::removeServer(sock);
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    if (!server.listen(sock)) {
        qCritical().noquote() << "[hidagent] listen failed:" << server.errorString();
        return 1;
    }
    qInfo().noquote() << "[hidagent] listening on" << server.fullServerName()
                      << "settings" << cli.value(setOpt);

    QObject::connect(&server, &QLocalServer::newConnection, [&] {
        while (QLocalSocket *c = server.nextPendingConnection()) {
            clients.append(c);
            QObject::connect(c, &QLocalSocket::readyRead, c, [&backend, c] {
                QByteArray buf = c->property("buf").toByteArray() + c->readAll();
                for (const QByteArray &payload : logiconn::takeFrames(buf)) {
                    const QJsonObject req = QJsonDocument::fromJson(payload).object();
                    const QJsonObject resp{{"msg_id", req.value("msg_id")},
                                           {"verb", req.value("verb")},
                                           {"path", req.value("path")},
                                           {"result", QJsonObject{{"code", "SUCCESS"}}},
                                           {"payload", handle(backend, req)}};
                    c->write(logiconn::frame(QJsonDocument(resp).toJson(QJsonDocument::Compact)));
                }
                c->setProperty("buf", buf);
            });
            QObject::connect(c, &QLocalSocket::disconnected, c, [&clients, c] {
                clients.removeAll(c);
                c->deleteLater();
            });
        }
    });

    QObject::connect(&backend, &HidBackend::deviceChanged, [&clients](const QJsonObject &dev) {
        const QJsonObject note{{"verb", "NOTIFY"},
                               {"path", QStringLiteral("/devices/") + dev.value("id").toString()},
                               {"result", QJsonObject{{"code", "SUCCESS"}}},
                               {"payload", dev}};
        const QByteArray f = logiconn::frame(QJsonDocument(note).toJson(QJsonDocument::Compact));
        for (QLocalSocket *c : std::as_const(clients)) c->write(f);
    });

    backend.start();
    return app.exec();
}

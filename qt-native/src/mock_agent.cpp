// Mock Logi agent — pure C++ (Qt Core/Network). Serves the reverse-engineered
// LogiConn framing + REST/JSON envelope over a UNIX socket, so the native client
// can talk to it exactly like the real main.js <-> agent link.
//   frame = [4B total LE][4B protoLen BE]["json"][4B payloadLen BE][payload]
//   success envelope: {"result":{"code":"SUCCESS"}, "payload": ...}
#include <QCoreApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QtEndian>
#include <QTimer>
#include <QList>
#include <QDebug>

static const QString SOCK = QStringLiteral("/tmp/logiconn_mock.sock");
static QJsonArray g_devices;
static QList<QLocalSocket*> g_clients;

static QJsonObject mouseDevice() {
    QJsonArray buttons;
    const char* b[][2] = {
        {"left","Left Click"}, {"right","Right Click"}, {"middle","Middle Click"},
        {"back","Back"}, {"forward","Forward"}, {"gesture","Gestures"}
    };
    const char* labels[] = {"Left Click","Right Click","Wheel Button","Back","Forward","Gesture Button"};
    for (int i = 0; i < 6; ++i)
        buttons.append(QJsonObject{{"id", b[i][0]}, {"label", labels[i]}, {"action", b[i][1]}});
    return QJsonObject{
        {"id","mouse1"}, {"name","MX Anywhere 3S"}, {"type","mouse"}, {"connection","bluetooth"},
        {"busType",3}, {"deviceType",2},                         // BLE, Mouse
        {"battery", QJsonObject{{"percentage",60},{"charging",false}}},
        {"dpi", QJsonObject{{"min",200},{"max",8000},{"current",1000}}},
        {"pointerSpeed",6}, {"scrollSpeed",5}, {"buttons",buttons}
    };
}

static QJsonObject keyboardDevice() {
    QJsonArray buttons;
    const char* fk[][2] = {
        {"f1","Brightness Down"}, {"f2","Brightness Up"},
        {"f3","Mission Control"}, {"f4","Launchpad"}
    };
    const char* labels[] = {"F1","F2","F3","F4"};
    for (int i = 0; i < 4; ++i)
        buttons.append(QJsonObject{{"id", fk[i][0]}, {"label", labels[i]}, {"action", fk[i][1]}});
    return QJsonObject{
        {"id","kb1"}, {"name","MX Keys S"}, {"type","keyboard"}, {"connection","bolt"},
        {"busType",1}, {"protocolType",16}, {"deviceType",1},   // receiver, BlePro link, Keyboard
        {"battery", QJsonObject{{"percentage",85},{"charging",true}}},
        {"backlight", QJsonObject{{"level",60},{"max",100}}},
        {"buttons",buttons}
    };
}

static void mergeInto(QJsonObject &dst, const QJsonObject &src) {
    for (auto it = src.begin(); it != src.end(); ++it) {
        if (it.value().isObject() && dst.value(it.key()).isObject()) {
            QJsonObject sub = dst.value(it.key()).toObject();
            mergeInto(sub, it.value().toObject());
            dst[it.key()] = sub;
        } else {
            dst[it.key()] = it.value();
        }
    }
}

static int deviceIndex(const QString &id) {
    for (int i = 0; i < g_devices.size(); ++i)
        if (g_devices[i].toObject().value("id").toString() == id) return i;
    return -1;
}

static QJsonValue handleRequest(const QJsonObject &req) {
    const QString verb = req.value("verb").toString("GET");
    QString path = req.value("path").toString();
    while (path.endsWith('/')) path.chop(1);
    const QJsonObject body = req.value("payload").toObject();

    if (path.endsWith("/devices"))
        return g_devices;
    if (path.contains("/devices/")) {
        const QString id = path.section('/', -1);
        const int idx = deviceIndex(id);
        if (idx < 0) return QJsonObject{};
        if (verb == "SET" || verb == "PATCH" || verb == "POST") {
            QJsonObject dev = g_devices[idx].toObject();
            QJsonObject rest = body;
            if (body.contains("setButton")) {                 // reassign one button's action
                const QJsonObject sb = body.value("setButton").toObject();
                const QString bid = sb.value("id").toString();
                QJsonArray btns = dev.value("buttons").toArray();
                for (int i = 0; i < btns.size(); ++i) {
                    QJsonObject b = btns[i].toObject();
                    if (b.value("id").toString() == bid) { b["action"] = sb.value("action"); btns[i] = b; }
                }
                dev["buttons"] = btns;
                rest.remove("setButton");
            }
            mergeInto(dev, rest);
            g_devices[idx] = dev;
            qInfo().noquote() << "[mock] updated" << id << QString::fromUtf8(QJsonDocument(body).toJson(QJsonDocument::Compact));
        }
        return g_devices[idx];
    }
    if (path.endsWith("/permissions"))
        return QJsonObject{{"accessibility","GRANTED"},{"inputMonitoring","GRANTED"}};
    return QJsonObject{};
}

static QByteArray frame(const QByteArray &payload) {
    const QByteArray proto = "json";
    auto be = [](quint32 v){ quint32 b = qToBigEndian(v); return QByteArray(reinterpret_cast<const char*>(&b),4); };
    auto le = [](quint32 v){ quint32 l = qToLittleEndian(v); return QByteArray(reinterpret_cast<const char*>(&l),4); };
    QByteArray f;
    f += le(quint32(proto.size()) + quint32(payload.size()) + 8);
    f += be(quint32(proto.size()));
    f += proto;
    f += be(quint32(payload.size()));
    f += payload;
    return f;
}

static void onReadyRead(QLocalSocket *sock) {
    QByteArray buf = sock->property("buf").toByteArray();
    buf += sock->readAll();
    for (;;) {
        quint32 avail = quint32(buf.size());
        if (avail < 4) break;
        quint32 pos = 4; // total (LE), skipped
        if (avail < pos + 4) break;
        const uchar *d = reinterpret_cast<const uchar*>(buf.constData());
        quint32 protoLen = qFromBigEndian<quint32>(d + pos); pos += 4;
        if (avail < pos + protoLen) break;
        pos += protoLen; // proto tag ("json")
        if (avail < pos + 4) break;
        quint32 payLen = qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(buf.constData()) + pos); pos += 4;
        if (avail < pos + payLen) break;
        const QByteArray payload = buf.mid(int(pos), int(payLen)); pos += payLen;
        buf.remove(0, int(pos));

        const QJsonObject req = QJsonDocument::fromJson(payload).object();
        qInfo().noquote() << "[mock] REQ" << req.value("verb").toString() << req.value("path").toString();
        QJsonObject resp{
            {"msg_id", req.value("msg_id")},
            {"verb", req.value("verb")},
            {"path", req.value("path")},
            {"result", QJsonObject{{"code","SUCCESS"}}},
            {"payload", handleRequest(req)}
        };
        sock->write(frame(QJsonDocument(resp).toJson(QJsonDocument::Compact)));
    }
    sock->setProperty("buf", buf);
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    g_devices = QJsonArray{ mouseDevice(), keyboardDevice() };

    QLocalServer::removeServer(SOCK);
    QLocalServer server;
    server.setSocketOptions(QLocalServer::UserAccessOption);
    if (!server.listen(SOCK)) {
        qCritical().noquote() << "[mock] listen failed:" << server.errorString();
        return 1;
    }
    qInfo().noquote() << "[mock] listening on" << server.fullServerName();

    QObject::connect(&server, &QLocalServer::newConnection, [&server]() {
        while (QLocalSocket *sock = server.nextPendingConnection()) {
            qInfo() << "[mock] client connected";
            g_clients.append(sock);
            QObject::connect(sock, &QLocalSocket::readyRead, sock, [sock]() { onReadyRead(sock); });
            QObject::connect(sock, &QLocalSocket::disconnected, sock, [sock]() {
                g_clients.removeAll(sock); sock->deleteLater();
            });
        }
    });

    // live battery updates: drain the mouse and push an unsolicited NOTIFY (subscribe/push path)
    QTimer batteryTick;
    QObject::connect(&batteryTick, &QTimer::timeout, []() {
        const int idx = deviceIndex("mouse1");
        if (idx < 0 || g_clients.isEmpty()) return;
        QJsonObject dev = g_devices[idx].toObject();
        QJsonObject bat = dev.value("battery").toObject();
        int p = bat.value("percentage").toInt();
        p = (p <= 5) ? 100 : p - 1;           // drain, wrap around for a never-ending demo
        bat["percentage"] = p; dev["battery"] = bat; g_devices[idx] = dev;
        const QJsonObject notif{
            {"verb","NOTIFY"}, {"path","/devices/mouse1"},
            {"result", QJsonObject{{"code","SUCCESS"}}}, {"payload", dev}
        };
        const QByteArray f = frame(QJsonDocument(notif).toJson(QJsonDocument::Compact));
        for (QLocalSocket *c : std::as_const(g_clients)) c->write(f);
        qInfo().noquote() << "[mock] push battery" << p << "%";
    });
    batteryTick.start(6000);

    return app.exec();
}

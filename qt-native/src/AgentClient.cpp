#include "AgentClient.h"
#include "DevioEnums.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QtEndian>
#include <QTime>
#include <QTimer>
#include <QDebug>

AgentClient::AgentClient(QObject *parent) : QObject(parent) {
    connect(&m_sock, &QLocalSocket::connected,    this, &AgentClient::onConnected);
    connect(&m_sock, &QLocalSocket::disconnected, this, &AgentClient::onDisconnected);
    connect(&m_sock, &QLocalSocket::readyRead,    this, &AgentClient::onReadyRead);
    connect(&m_sock, &QLocalSocket::errorOccurred, this, [this](QLocalSocket::LocalSocketError){
        QTimer::singleShot(500, this, [this]{ m_sock.connectToServer(m_path); });
    });
}

QString AgentClient::greeting() const {
    const int h = QTime::currentTime().hour();
    if (h < 12) return QStringLiteral("Good Morning");
    if (h < 18) return QStringLiteral("Good Afternoon");
    return QStringLiteral("Good Evening");
}

QVariantMap AgentClient::currentDevice() const {
    for (const QVariant &v : m_devices) {
        const QVariantMap m = v.toMap();
        if (m.value("id").toString() == m_currentId) return m;
    }
    return {};
}

void AgentClient::start(const QString &socketPath) {
    m_path = socketPath;
    qInfo() << "[agent] connecting to" << socketPath;
    m_sock.connectToServer(socketPath);
}

void AgentClient::selectDevice(const QString &id) {
    m_currentId = id;
    emit currentChanged();
}

void AgentClient::updateCurrent(const QVariantMap &patch) {
    if (m_currentId.isEmpty()) return;
    sendRequest(QStringLiteral("SET"), QStringLiteral("/devices/") + m_currentId,
                QJsonObject::fromVariantMap(patch));
}

void AgentClient::setButtonAction(const QString &buttonId, const QString &action) {
    QVariantMap sb; sb["id"] = buttonId; sb["action"] = action;
    QVariantMap patch; patch["setButton"] = sb;
    updateCurrent(patch);
}

void AgentClient::setGestureAction(const QString &buttonId, const QString &direction,
                                   const QString &action) {
    QVariantMap sg; sg["id"] = buttonId; sg["direction"] = direction; sg["action"] = action;
    QVariantMap patch; patch["setGesture"] = sg;
    updateCurrent(patch);
}

void AgentClient::onConnected() {
    qInfo() << "[agent] connected";
    m_linkUp = true;
    emit linkChanged();
    sendRequest(QStringLiteral("GET"), QStringLiteral("/permissions"));
    sendRequest(QStringLiteral("GET"), QStringLiteral("/devices"));
}

void AgentClient::onDisconnected() { m_linkUp = false; emit linkChanged(); }

// ---- LogiConn framing ----
void AgentClient::sendRequest(const QString &verb, const QString &path, const QJsonObject &body) {
    QJsonObject req;
    req["msg_id"] = QString::number(++m_msgId);
    req["verb"] = verb;
    req["path"] = path;
    if (!body.isEmpty()) req["payload"] = body;
    const QByteArray payload = QJsonDocument(req).toJson(QJsonDocument::Compact);
    const QByteArray proto = "json";

    auto be = [](quint32 v){ quint32 b = qToBigEndian(v); return QByteArray(reinterpret_cast<const char*>(&b), 4); };
    auto le = [](quint32 v){ quint32 l = qToLittleEndian(v); return QByteArray(reinterpret_cast<const char*>(&l), 4); };
    QByteArray frame;
    frame += le(quint32(proto.size()) + quint32(payload.size()) + 8);
    frame += be(quint32(proto.size()));
    frame += proto;
    frame += be(quint32(payload.size()));
    frame += payload;
    m_sock.write(frame);
    qInfo().noquote() << "[agent] ->" << verb << path;
}

void AgentClient::onReadyRead() {
    m_buf += m_sock.readAll();
    for (;;) {
        quint32 avail = quint32(m_buf.size());
        if (avail < 4) return;
        quint32 pos = 4; // skip total (LE)
        if (avail < pos + 4) return;
        const uchar *d = reinterpret_cast<const uchar*>(m_buf.constData());
        quint32 protoLen = qFromBigEndian<quint32>(d + pos); pos += 4;
        if (avail < pos + protoLen) return;
        QByteArray proto = m_buf.mid(int(pos), int(protoLen)); pos += protoLen;
        if (avail < pos + 4) return;
        quint32 payLen = qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(m_buf.constData()) + pos); pos += 4;
        if (avail < pos + payLen) return;
        QByteArray payload = m_buf.mid(int(pos), int(payLen)); pos += payLen;
        m_buf.remove(0, int(pos));
        if (proto == "json") handleMessage(payload);
    }
}

// Adds readable names for the agent's numeric transport fields:
// busType -> busName (+ bluetooth flag), protocolType -> linkName, deviceType -> deviceTypeName.
QVariantMap AgentClient::enrich(QVariantMap dev) {
    if (dev.contains("busType")) {
        const int bus = dev.value("busType").toInt();
        dev["busName"] = QString::fromLatin1(devio::busTypeName(bus));
        dev["bluetooth"] = devio::isBluetoothBus(bus);
    }
    if (dev.contains("protocolType"))
        dev["linkName"] = QString::fromLatin1(devio::protocolTypeName(dev.value("protocolType").toInt()));
    if (dev.contains("deviceType")) {
        const QString name = QString::fromLatin1(devio::deviceTypeName(dev.value("deviceType").toInt()));
        dev["deviceTypeName"] = name;
        if (!dev.contains("type")) dev["type"] = name.toLower();
    }
    return dev;
}

void AgentClient::upsertDevice(const QVariantMap &rawDev) {
    const QVariantMap dev = enrich(rawDev);
    const QString id = dev.value("id").toString();
    for (int i = 0; i < m_devices.size(); ++i) {
        if (m_devices[i].toMap().value("id").toString() == id) {
            m_devices[i] = dev;
            emit devicesChanged();
            if (id == m_currentId) emit currentChanged();
            return;
        }
    }
    m_devices.append(dev);
    emit devicesChanged();
}

void AgentClient::handleMessage(const QByteArray &jsonPayload) {
    const QJsonObject msg = QJsonDocument::fromJson(jsonPayload).object();
    const QString path = msg.value("path").toString();
    if (msg.value("result").toObject().value("code").toString() != "SUCCESS") {
        qWarning().noquote() << "[agent] <- non-success for" << path;
        return;
    }
    qInfo().noquote() << "[agent] <-" << path << "SUCCESS";

    if (path.endsWith("/devices")) {
        m_devices.clear();
        for (const QVariant &v : msg.value("payload").toArray().toVariantList())
            m_devices.append(enrich(v.toMap()));
        emit devicesChanged();
        qInfo().noquote() << "[agent] devices:" << m_devices.size();
    } else if (path.contains("/devices/")) {
        upsertDevice(msg.value("payload").toObject().toVariantMap());
    }
}

#pragma once
#include <QObject>
#include <QLocalSocket>
#include <QByteArray>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
#include <QJsonObject>

// Native LogiConn client: UNIX socket + reverse-engineered framing/JSON envelope.
// Exposes a device list and the selected device to QML, and sends SET commands.
class AgentClient : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString      greeting      READ greeting      NOTIFY staticChanged)
    Q_PROPERTY(bool         linkUp        READ linkUp        NOTIFY linkChanged)
    Q_PROPERTY(QVariantList devices       READ devices       NOTIFY devicesChanged)
    Q_PROPERTY(QVariantMap  currentDevice READ currentDevice NOTIFY currentChanged)
public:
    explicit AgentClient(QObject *parent = nullptr);

    QString greeting() const;
    bool    linkUp() const { return m_linkUp; }
    QVariantList devices() const { return m_devices; }
    QVariantMap  currentDevice() const;

    Q_INVOKABLE void start(const QString &socketPath);
    Q_INVOKABLE void selectDevice(const QString &id);
    Q_INVOKABLE void updateCurrent(const QVariantMap &patch);              // sends SET /devices/<id>
    Q_INVOKABLE void setButtonAction(const QString &buttonId, const QString &action);
    // action for one gesture direction (click, up, down, left, right) of a "Gestures" button
    Q_INVOKABLE void setGestureAction(const QString &buttonId, const QString &direction,
                                      const QString &action);

signals:
    void staticChanged();
    void linkChanged();
    void devicesChanged();
    void currentChanged();

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();

private:
    void sendRequest(const QString &verb, const QString &path, const QJsonObject &body = {});
    void handleMessage(const QByteArray &jsonPayload);
    void upsertDevice(const QVariantMap &dev);
    static QVariantMap enrich(QVariantMap dev);

    QLocalSocket m_sock;
    QByteArray   m_buf;
    QString      m_path;
    int          m_msgId = 0;
    bool         m_linkUp = false;
    QVariantList m_devices;
    QString      m_currentId;
};

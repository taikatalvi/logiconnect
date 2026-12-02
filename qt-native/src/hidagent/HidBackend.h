#pragma once
// Direct device backend: finds Logitech HID++ devices on hidraw (or a simulated
// mouse and keyboard), exposes them in the same JSON shape the client gets from the Logi agent and
// applies SET requests to the hardware. Settings are saved and re-applied whenever a
// device (re)connects, because diverts and remaps do not survive a power cycle.
#include "../hid/Actions.h"
#include "../hid/Hidpp.h"
#include "../hid/HidEnum.h"
#include "../hid/SimDevice.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QSocketNotifier>
#include <QTimer>
#include <map>
#include <memory>
#include <set>

class HidBackend : public QObject {
    Q_OBJECT
public:
    explicit HidBackend(bool simulate, const QString &settingsPath, QObject *parent = nullptr);
    ~HidBackend() override;
    void start();

    QJsonArray devices() const;
    QJsonObject device(const QString &id) const;
    // Applies a SET payload and returns the refreshed device (empty if unknown).
    QJsonObject apply(const QString &id, const QJsonObject &patch);

    hid::SimMouse *simMouse() const { return m_sim; }
    hid::SimKeyboard *simKeyboard() const { return m_simKb; }

signals:
    void deviceChanged(const QJsonObject &device);

private:
    struct Node {
        QString key;                       // /dev/hidrawN or "sim"
        hid::HidDeviceInfo info;
        std::shared_ptr<hid::HidppNode> node;
        std::unique_ptr<QSocketNotifier> notifier;   // when the I/O has a file descriptor
        std::unique_ptr<QTimer> poller;              // otherwise (hidapi, simulation)
    };
    struct Entry {
        QString id;
        QString nodeKey;
        uint8_t index = hid::kDirectIndex;
        std::unique_ptr<hid::HidppDevice> dev;
        bool online = false;
        QJsonObject state;
        std::set<uint16_t> pressed;        // diverted controls currently held
        // gesture buttons currently held: raw XY movement summed since the press
        std::map<uint16_t, std::pair<int, int>> gestureMotion;
    };

    void rescan();
    void openNode(const hid::HidDeviceInfo &info, std::unique_ptr<hid::HidIo> io, const QString &key);
    void closeNode(const QString &key);
    void probeIndex(Node &n, uint8_t index);
    void attach(Node &n, std::unique_ptr<hid::HidppDevice> dev);
    void setOffline(Entry &e);
    void releaseHeld(Entry &e);              // key-up for every diverted control still held
    void schedulePump(const QString &key);   // handle events read during a request
    bool kernelManagesHiRes(const Entry &e) const;
    void pumpNode(const QString &key);
    void handleEvent(Entry &e, const hid::DeviceEvent &ev);
    Entry *entryFor(const QString &nodeKey, uint8_t index);

    void refresh(Entry &e);
    void applySaved(Entry &e);
    bool applyPatch(Entry &e, const QJsonObject &patch);
    bool assignButton(Entry &e, uint16_t cid, const QString &action);
    void runAction(Entry &e, uint16_t cid, bool down);
    QString assignedAction(const Entry &e, uint16_t cid) const;
    QString gestureAction(const Entry &e, uint16_t cid, hid::GestureDirection dir) const;
    void performOnce(Entry &e, const QString &action);   // press + release, for gestures

    void loadSettings();
    void saveSettings();
    QJsonObject savedFor(const QString &id) const;
    void storeSetting(const QString &id, const QString &key, const QJsonValue &value);

    bool m_simulate;
    QString m_settingsPath;
    QJsonObject m_settings;
    std::map<QString, Node> m_nodes;
    std::map<QString, std::unique_ptr<Entry>> m_entries;
    QTimer m_rescan, m_battery;
    std::unique_ptr<hid::InputSink> m_input;
    hid::SimMouse *m_sim = nullptr;        // owned by its HidppNode
    hid::SimKeyboard *m_simKb = nullptr;   // owned by its HidppNode
    bool m_pumping = false;
};

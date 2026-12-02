#pragma once
// LogiConn framing shared by the agents:
//   [4B total length LE][4B protoLen BE]["json"][4B payloadLen BE][payload]
#include <QByteArray>
#include <QList>
#include <QtEndian>

namespace logiconn {

inline QByteArray frame(const QByteArray &payload) {
    const QByteArray proto = "json";
    auto be = [](quint32 v) { const quint32 b = qToBigEndian(v); return QByteArray(reinterpret_cast<const char *>(&b), 4); };
    auto le = [](quint32 v) { const quint32 l = qToLittleEndian(v); return QByteArray(reinterpret_cast<const char *>(&l), 4); };
    QByteArray f;
    f += le(quint32(proto.size() + payload.size() + 8));
    f += be(quint32(proto.size()));
    f += proto;
    f += be(quint32(payload.size()));
    f += payload;
    return f;
}

// Removes every complete frame from buf and returns their payloads.
inline QList<QByteArray> takeFrames(QByteArray &buf) {
    QList<QByteArray> out;
    for (;;) {
        const auto avail = quint32(buf.size());
        quint32 pos = 4;                                   // total length (LE), not needed
        if (avail < pos + 4) break;
        const auto *d = reinterpret_cast<const uchar *>(buf.constData());
        const quint32 protoLen = qFromBigEndian<quint32>(d + pos);
        pos += 4 + protoLen;
        if (avail < pos + 4) break;
        const quint32 payLen = qFromBigEndian<quint32>(d + pos);
        pos += 4;
        if (avail < pos + payLen) break;
        out.append(buf.mid(int(pos), int(payLen)));
        buf.remove(0, int(pos + payLen));
    }
    return out;
}

} // namespace logiconn

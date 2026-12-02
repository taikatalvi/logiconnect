#pragma once
// Default LogiConn endpoint of hidagent, shared by hidagent and the client.
// Unix: a socket in $XDG_RUNTIME_DIR (or /tmp); Windows: the named pipe
// "logiconnect-<user>" (pipe names are machine-wide, so each user gets their own).
#include <QString>
#include <QtGlobal>

namespace logiconn {

inline QString hidagentSocket() {
#ifdef Q_OS_WIN
    return QStringLiteral("logiconnect-%1").arg(qEnvironmentVariable("USERNAME"));
#else
    const QString rt = qEnvironmentVariable("XDG_RUNTIME_DIR");
    return rt.isEmpty() ? QStringLiteral("/tmp/logiconnect-%1.sock").arg(qEnvironmentVariable("USER"))
                        : rt + QStringLiteral("/logiconnect.sock");
#endif
}

} // namespace logiconn

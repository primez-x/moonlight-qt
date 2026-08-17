#pragma once

#include <QByteArray>
#include <QString>
#include <QUrl>

namespace ClientDisplayNegotiation
{
constexpr int kSupportedVersion = 1;

// Returns the exact capability version advertised by a host, or zero when the
// host is silent, malformed, or advertises a version this client does not
// understand.
int advertisedVersion(const QString& serverInfo);

bool shouldSend(int advertisedVersion, bool effectiveHdrSession,
                const QByteArray& encodedCapabilities);

// URL query values can contain calibrated display data. Keep the request
// useful for diagnostics while ensuring the capability value never appears in
// normal, timeout, or error URL logs.
QString redactUrlForLog(const QUrl& url);
}

#include "clientdisplaynegotiation.h"

#include <QXmlStreamReader>

namespace
{
const QString kCapabilityTag = QStringLiteral("ClientDisplayCapabilitiesVersion");
const QString kCapabilityQueryKey = QStringLiteral("clientDisplayCapabilities");
}

int ClientDisplayNegotiation::advertisedVersion(const QString& serverInfo)
{
    QXmlStreamReader reader(serverInfo);

    while (!reader.atEnd()) {
        reader.readNext();
        if (!reader.isStartElement() || reader.name() != kCapabilityTag) {
            continue;
        }

        const QString value = reader.readElementText(QXmlStreamReader::SkipChildElements);
        bool ok = false;
        const int version = value.toInt(&ok);
        return ok && value == QString::number(kSupportedVersion) ? version : 0;
    }

    return 0;
}

bool ClientDisplayNegotiation::shouldSend(const int advertisedVersion,
                                          const bool effectiveHdrSession,
                                          const QByteArray& encodedCapabilities)
{
    return advertisedVersion == kSupportedVersion && effectiveHdrSession &&
           !encodedCapabilities.isEmpty();
}

QString ClientDisplayNegotiation::redactUrlForLog(const QUrl& url)
{
    QUrl redacted(url);
    QString query = url.query(QUrl::FullyEncoded);
    QStringList segments = query.split('&', Qt::KeepEmptyParts);

    for (QString& segment : segments) {
        const qsizetype equals = segment.indexOf('=');
        const QString encodedKey = equals < 0 ? segment : segment.left(equals);
        const QString key = QUrl::fromPercentEncoding(encodedKey.toLatin1());
        if (key.compare(kCapabilityQueryKey, Qt::CaseInsensitive) == 0) {
            segment = encodedKey + QStringLiteral("=[REDACTED]");
        }
    }

    redacted.setQuery(segments.join('&'), QUrl::TolerantMode);
    return redacted.toString(QUrl::FullyEncoded);
}

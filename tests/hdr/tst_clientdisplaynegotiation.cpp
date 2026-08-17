#include <QtTest>

#include <QUrl>

#include "../../app/backend/clientdisplaynegotiation.h"

class ClientDisplayNegotiationTest : public QObject
{
    Q_OBJECT

private slots:
    void parsesOnlyExactAdvertisedVersion();
    void sendGateRequiresWindowsHdrSessionAndPayload();
    void redactsCapabilityValueFromEncodedUrl();
};

void ClientDisplayNegotiationTest::parsesOnlyExactAdvertisedVersion()
{
    QCOMPARE(ClientDisplayNegotiation::advertisedVersion(
                  QStringLiteral("<root><ClientDisplayCapabilitiesVersion>1</ClientDisplayCapabilitiesVersion></root>")), 1);
    QCOMPARE(ClientDisplayNegotiation::advertisedVersion(
                  QStringLiteral("<root><ClientDisplayCapabilitiesVersion>2</ClientDisplayCapabilitiesVersion></root>")), 0);
    QCOMPARE(ClientDisplayNegotiation::advertisedVersion(
                  QStringLiteral("<root><ClientDisplayCapabilitiesVersion>01</ClientDisplayCapabilitiesVersion></root>")), 0);
    QCOMPARE(ClientDisplayNegotiation::advertisedVersion(QStringLiteral("<root/>")), 0);
}

void ClientDisplayNegotiationTest::sendGateRequiresWindowsHdrSessionAndPayload()
{
    const QByteArray payload("eyJ2ZXJzaW9uIjoxfQ");

    QVERIFY(ClientDisplayNegotiation::shouldSend(1, true, payload));
    QVERIFY(!ClientDisplayNegotiation::shouldSend(0, true, payload));
    QVERIFY(!ClientDisplayNegotiation::shouldSend(2, true, payload));
    QVERIFY(!ClientDisplayNegotiation::shouldSend(1, false, payload));
    QVERIFY(!ClientDisplayNegotiation::shouldSend(1, true, QByteArray()));
}

void ClientDisplayNegotiationTest::redactsCapabilityValueFromEncodedUrl()
{
    const QByteArray secret("eyJ2ZXJzaW9uIjoxLCJjYWxpYnJhdGVkIjp7InBlYWtfbHVtaW5hbmNlX25pdHMiOjEwMDB9fQ");
    QUrl url(QStringLiteral("https://example.test/launch?appid=1&ClientDisplayCapabilities=%1&mode=2560x1600")
                 .arg(QString::fromLatin1(secret)));

    const QString redacted = ClientDisplayNegotiation::redactUrlForLog(url);

    QVERIFY(redacted.contains(QStringLiteral("appid=1")));
    QVERIFY(redacted.contains(QStringLiteral("mode=2560x1600")));
    QVERIFY(redacted.contains(QStringLiteral("ClientDisplayCapabilities=[REDACTED]")));
    QVERIFY(!redacted.contains(QString::fromLatin1(secret)));
}

QTEST_APPLESS_MAIN(ClientDisplayNegotiationTest)

#include "tst_clientdisplaynegotiation.moc"

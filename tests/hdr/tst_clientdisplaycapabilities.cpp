#include <QtTest>

#include <QJsonDocument>

#include <cmath>
#include <limits>
#include <optional>

#include "../../app/backend/clientdisplaycapabilities.h"

class ClientDisplayCapabilitiesTest : public QObject
{
    Q_OBJECT

private slots:
    void deterministicJson();
    void base64UrlAlphabetAndPadding();
    void absentSourceIsOmitted();
    void fractionalPeakValuesRoundToWholeNits();
    void maxEncodedLengthIsFailClosed();
    void invalidAndEmptyValuesAreFailClosed();
    void selectedDisplayResolutionMustBeResolved();
};

namespace
{
ClientDisplayCapabilities capabilities(
    std::optional<double> calibrated,
    std::optional<double> edid,
    const ClientDisplayResolution& selected = ClientDisplayResolution::resolved(2560, 1600))
{
    ClientDisplayCapabilities value;
    value.selectedDisplayResolution = selected;
    if (calibrated.has_value()) {
        value.calibrated = ClientDisplayCapabilitySource {
            QStringLiteral("windows-icc-mhc2"), *calibrated};
    }
    if (edid.has_value()) {
        value.edid = ClientDisplayCapabilitySource {
            QStringLiteral("dxgi-output"), *edid};
    }
    return value;
}
}

void ClientDisplayCapabilitiesTest::deterministicJson()
{
    const ClientDisplayCapabilities value = capabilities(1000.0, 1000.0);
    const QByteArray expected =
        R"({"calibrated":{"peak_luminance_nits":1000,"source":"windows-icc-mhc2"},"edid":{"peak_luminance_nits":1000,"source":"dxgi-output"},"platform":"windows-desktop","version":1})";

    QCOMPARE(value.toJson(), expected);
    QCOMPARE(value.toJson(), expected);
    QCOMPARE(value.toBase64Url(), ClientDisplayCapabilities::encodeBase64Url(expected));
}

void ClientDisplayCapabilitiesTest::base64UrlAlphabetAndPadding()
{
    const QByteArray encoded =
        ClientDisplayCapabilities::encodeBase64Url(QByteArray::fromHex("fbff"));

    QCOMPARE(encoded, QByteArray("-_8"));
    QVERIFY(!encoded.contains('+'));
    QVERIFY(!encoded.contains('/'));
    QVERIFY(!encoded.contains('='));
    QCOMPARE(QByteArray::fromBase64(encoded, QByteArray::Base64UrlEncoding),
             QByteArray::fromHex("fbff"));
}

void ClientDisplayCapabilitiesTest::absentSourceIsOmitted()
{
    const QByteArray expected =
        R"({"calibrated":{"peak_luminance_nits":1000,"source":"windows-icc-mhc2"},"platform":"windows-desktop","version":1})";

    QCOMPARE(capabilities(1000.0, std::nullopt).toJson(), expected);
    QVERIFY(!capabilities(1000.0, std::nullopt).toJson().contains("\"edid\""));
    QVERIFY(capabilities(std::nullopt, 1000.0).toJson().contains("\"edid\""));
}

void ClientDisplayCapabilitiesTest::fractionalPeakValuesRoundToWholeNits()
{
    const struct
    {
        double input;
        int expected;
    } cases[] = {
        {999.4, 999},
        {999.5, 1000},
        {999.6, 1000},
    };

    for (const auto& testCase : cases) {
        const QJsonDocument json = QJsonDocument::fromJson(
            capabilities(testCase.input, std::nullopt).toJson());
        QCOMPARE(json.object().value("calibrated").toObject()
                     .value("peak_luminance_nits").toInt(),
                 testCase.expected);
    }
}

void ClientDisplayCapabilitiesTest::maxEncodedLengthIsFailClosed()
{
    const QByteArray paddedAtLimit =
        ClientDisplayCapabilities::encodeBase64Url(QByteArray(3071, 'x'));
    const QByteArray exactAtLimit =
        ClientDisplayCapabilities::encodeBase64Url(QByteArray(3072, 'x'));

    QVERIFY(!paddedAtLimit.isEmpty());
    QCOMPARE(paddedAtLimit.size(), 4095);
    QCOMPARE(exactAtLimit.size(), 4096);
    QVERIFY(ClientDisplayCapabilities::encodeBase64Url(QByteArray(3073, 'x')).isEmpty());
}

void ClientDisplayCapabilitiesTest::invalidAndEmptyValuesAreFailClosed()
{
    const double invalidValues[] = {
        0.0,
        -1.0,
        100000.1,
        std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(),
    };

    for (const double value : invalidValues) {
        const ClientDisplayCapabilities invalid = capabilities(value, std::nullopt);
        QVERIFY(invalid.toJson().isEmpty());
        QVERIFY(invalid.toBase64Url().isEmpty());
    }

    QVERIFY(capabilities(std::nullopt, std::nullopt).toJson().isEmpty());
    QVERIFY(ClientDisplayCapabilities::encodeBase64Url(QByteArray()).isEmpty());

    const ClientDisplayCapabilities oneValid =
        capabilities(1000.0, std::numeric_limits<double>::quiet_NaN());
    QVERIFY(!oneValid.toJson().isEmpty());
    QVERIFY(!oneValid.toJson().contains("\"edid\""));
}

void ClientDisplayCapabilitiesTest::selectedDisplayResolutionMustBeResolved()
{
    const ClientDisplayResolution resolved =
        ClientDisplayResolution::resolved(2560, 1600);
    QVERIFY(resolved.isResolved());
    QCOMPARE(resolved.width, 2560);
    QCOMPARE(resolved.height, 1600);
    QVERIFY(!capabilities(1000.0, std::nullopt, resolved).toJson().isEmpty());

    const ClientDisplayResolution rejected[] = {
        ClientDisplayResolution::unresolved(),
        ClientDisplayResolution::ambiguous(),
        ClientDisplayResolution::mismatch(),
        ClientDisplayResolution::resolved(0, 1600),
        ClientDisplayResolution::resolved(2560, 0),
    };

    for (const ClientDisplayResolution& selection : rejected) {
        QVERIFY(!selection.isResolved());
        QVERIFY(capabilities(1000.0, std::nullopt, selection).toJson().isEmpty());
        QVERIFY(capabilities(1000.0, std::nullopt, selection).toBase64Url().isEmpty());
    }
}

QTEST_APPLESS_MAIN(ClientDisplayCapabilitiesTest)

#include "tst_clientdisplaycapabilities.moc"

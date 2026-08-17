#include "clientdisplaycapabilities.h"

#include <QJsonDocument>
#include <QJsonObject>

#include <cmath>

namespace
{
constexpr qsizetype kMaxEncodedBytes = 4096;
constexpr double kMinPeakLuminanceNits = 1.0;
constexpr double kMaxPeakLuminanceNits = 100000.0;

std::optional<int> normalizedSourcePeak(
    const std::optional<ClientDisplayCapabilitySource>& source,
    const QString& expectedSource)
{
    if (!source.has_value() || source->source != expectedSource) {
        return std::nullopt;
    }

    return ClientDisplayCapabilities::normalizePeakLuminance(
        source->peakLuminanceNits);
}
}

ClientDisplayResolution ClientDisplayResolution::resolved(const int width, const int height)
{
    if (width <= 0 || height <= 0) {
        return unresolved();
    }

    return {State::Resolved, width, height};
}

ClientDisplayResolution ClientDisplayResolution::unresolved()
{
    return {State::Unresolved, 0, 0};
}

ClientDisplayResolution ClientDisplayResolution::ambiguous()
{
    return {State::Ambiguous, 0, 0};
}

ClientDisplayResolution ClientDisplayResolution::mismatch()
{
    return {State::Mismatch, 0, 0};
}

bool ClientDisplayResolution::isResolved() const
{
    return state == State::Resolved && width > 0 && height > 0;
}

std::optional<int> ClientDisplayCapabilities::normalizePeakLuminance(const double nits)
{
    if (!std::isfinite(nits) || nits < kMinPeakLuminanceNits ||
            nits > kMaxPeakLuminanceNits) {
        return std::nullopt;
    }

    return static_cast<int>(std::round(nits));
}

QByteArray ClientDisplayCapabilities::toJson() const
{
    if (!selectedDisplayResolution.isResolved()) {
        return {};
    }

    const std::optional<int> calibrated = normalizedSourcePeak(
        this->calibrated, QStringLiteral("windows-icc-mhc2"));
    const std::optional<int> edid = normalizedSourcePeak(
        this->edid, QStringLiteral("dxgi-output"));

    if (!calibrated.has_value() && !edid.has_value()) {
        return {};
    }

    QJsonObject object;
    object.insert(QStringLiteral("version"), 1);
    object.insert(QStringLiteral("platform"), QStringLiteral("windows-desktop"));

    if (calibrated.has_value()) {
        QJsonObject source;
        source.insert(QStringLiteral("source"), QStringLiteral("windows-icc-mhc2"));
        source.insert(QStringLiteral("peak_luminance_nits"), *calibrated);
        object.insert(QStringLiteral("calibrated"), source);
    }

    if (edid.has_value()) {
        QJsonObject source;
        source.insert(QStringLiteral("source"), QStringLiteral("dxgi-output"));
        source.insert(QStringLiteral("peak_luminance_nits"), *edid);
        object.insert(QStringLiteral("edid"), source);
    }

    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

QByteArray ClientDisplayCapabilities::toBase64Url() const
{
    return encodeBase64Url(toJson());
}

QByteArray ClientDisplayCapabilities::encodeBase64Url(const QByteArray& payload)
{
    if (payload.isEmpty()) {
        return {};
    }

    const QByteArray padded = payload.toBase64(QByteArray::Base64UrlEncoding);
    if (padded.size() > kMaxEncodedBytes) {
        return {};
    }

    return payload.toBase64(QByteArray::Base64UrlEncoding |
                            QByteArray::OmitTrailingEquals);
}

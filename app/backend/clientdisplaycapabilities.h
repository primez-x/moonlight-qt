#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

struct ClientDisplayResolution
{
    enum class State
    {
        Unresolved,
        Ambiguous,
        Mismatch,
        Resolved,
    };

    State state = State::Unresolved;
    int width = 0;
    int height = 0;

    static ClientDisplayResolution resolved(int width, int height);
    static ClientDisplayResolution unresolved();
    static ClientDisplayResolution ambiguous();
    static ClientDisplayResolution mismatch();

    bool isResolved() const;
};

struct ClientDisplayCapabilitySource
{
    QString source;
    double peakLuminanceNits = 0.0;
};

struct ClientDisplayCapabilities
{
    ClientDisplayResolution selectedDisplayResolution;
    std::optional<ClientDisplayCapabilitySource> calibrated;
    std::optional<ClientDisplayCapabilitySource> edid;

    QByteArray toJson() const;
    QByteArray toBase64Url() const;

    static std::optional<int> normalizePeakLuminance(double nits);
    static QByteArray encodeBase64Url(const QByteArray& payload);
};

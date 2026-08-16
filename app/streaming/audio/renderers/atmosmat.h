#pragma once

#include <QByteArray>

class AtmosMatRenderer
{
public:
    AtmosMatRenderer();
    ~AtmosMatRenderer();

    // Performs a live default-render-endpoint preflight. It does not retain an
    // endpoint identifier and therefore follows HDMI/eARC changes per session.
    static bool preflight(QByteArray* canonicalDescriptor);
    bool start();
    bool submit(const unsigned char* record, unsigned int bytes);
    void stop();

private:
    class Impl;
    Impl* m_Impl;
};

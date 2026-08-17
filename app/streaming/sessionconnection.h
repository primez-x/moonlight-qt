#pragma once

#include <QByteArray>
#include <QSemaphore>
#include <QSharedPointer>
#include <QSslCertificate>

#include <atomic>

#include <Limelight.h>
#include <opus_multistream.h>

#include "backend/nvhttp.h"

struct SessionConnectionStartRequest
{
    const quint64 generation;
    const QString hostUuid;
    const NvAddress hostAddress;
    const quint16 hostHttpsPort;
    const QSslCertificate hostServerCertificate;
    const int currentGameId;
    const int appId;
    const bool isNvidiaServerSoftware;
    const QVector<NvDisplayMode> hostDisplayModes;
    const QByteArray serverInfoAppVersion;
    const QByteArray serverInfoGfeVersion;
    const int serverCodecModeSupport;
    const int clientDisplayCapabilitiesVersion;
    const bool effectiveHdrSession;
    const quint64 clientDisplayPreparationGeneration;
    const STREAM_CONFIGURATION streamConfig;
    const CONNECTION_LISTENER_CALLBACKS connectionCallbacks;
    const DECODER_RENDERER_CALLBACKS videoCallbacks;
    const AUDIO_RENDERER_CALLBACKS audioCallbacks;
    const bool enableGameOptimizations;
    const bool playAudioOnHost;
    const int gamepadMask;
    const bool persistGameControllersOnDisconnect;
    const QByteArray clientDisplayCapabilities;
};

class SessionConnectionStartAttemptState
{
public:
    explicit SessionConnectionStartAttemptState(quint64 generation) :
        m_Generation(generation)
    {
    }

    quint64 generation() const
    {
        return m_Generation;
    }

    bool matchesGeneration(quint64 generation) const
    {
        return m_Generation == generation;
    }

    bool acceptsEventOrResult(quint64 generation) const
    {
        return matchesGeneration(generation) && !isInterruptionRequested();
    }

    bool requestInterruption()
    {
        return !m_InterruptionRequested.exchange(true, std::memory_order_acq_rel);
    }

    bool isInterruptionRequested() const
    {
        return m_InterruptionRequested.load(std::memory_order_acquire);
    }

    bool claimConnectionCleanup()
    {
        return !m_ConnectionCleanupClaimed.exchange(true, std::memory_order_acq_rel);
    }

    bool isConnectionCleanupClaimed() const
    {
        return m_ConnectionCleanupClaimed.load(std::memory_order_acquire);
    }

    bool claimActiveSessionRelease()
    {
        return !m_ActiveSessionReleaseClaimed.exchange(true, std::memory_order_acq_rel);
    }

    void markSessionAbandoned()
    {
        m_SessionOwnerAlive.store(false, std::memory_order_release);
    }

    void markWorkerFinished()
    {
        m_WorkerFinished.store(true, std::memory_order_release);
    }

    bool shouldFinalizeAbandonedAttempt() const
    {
        return !m_SessionOwnerAlive.load(std::memory_order_acquire) &&
                m_WorkerFinished.load(std::memory_order_acquire);
    }

private:
    const quint64 m_Generation;
    std::atomic_bool m_InterruptionRequested {false};
    std::atomic_bool m_ConnectionCleanupClaimed {false};
    std::atomic_bool m_ActiveSessionReleaseClaimed {false};
    std::atomic_bool m_SessionOwnerAlive {true};
    std::atomic_bool m_WorkerFinished {false};
};

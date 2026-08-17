#include <QCoreApplication>
#include <QDebug>

#include <atomic>
#include <cstdlib>
#include <thread>
#include <type_traits>
#include <vector>

#include "../../app/streaming/sessionconnection.h"

namespace
{
void require(bool condition, const char* message)
{
    if (!condition) {
        qCritical().noquote() << message;
        std::exit(EXIT_FAILURE);
    }
}

void immutableRequestOwnsEveryStartInput()
{
    STREAM_CONFIGURATION streamConfig = {};
    streamConfig.width = 3840;
    streamConfig.height = 2160;
    streamConfig.fps = 120;
    streamConfig.packetSize = 1392;

    CONNECTION_LISTENER_CALLBACKS connectionCallbacks = {};
    DECODER_RENDERER_CALLBACKS videoCallbacks = {};
    AUDIO_RENDERER_CALLBACKS audioCallbacks = {};
    QVector<NvDisplayMode> displayModes {{3840, 2160, 120}};
    QByteArray displayCapabilities("encoded-client-display");

    const SessionConnectionStartRequest request {
        17,
        QStringLiteral("host-uuid"),
        NvAddress(QStringLiteral("192.0.2.10"), 47989),
        47984,
        QSslCertificate(),
        0,
        42,
        false,
        displayModes,
        QByteArray("7.1.0"),
        QByteArray("3.27.0"),
        SCM_HEVC | SCM_HEVC_MAIN10,
        1,
        true,
        9,
        streamConfig,
        connectionCallbacks,
        videoCallbacks,
        audioCallbacks,
        true,
        false,
        0x5,
        true,
        displayCapabilities,
    };

    streamConfig.width = 1280;
    displayModes[0].width = 1280;
    displayCapabilities.fill('x');

    static_assert(std::is_const_v<decltype(request.streamConfig)>,
                  "The worker request must expose immutable stream configuration");
    require(request.generation == 17, "request lost its generation");
    require(request.hostUuid == QStringLiteral("host-uuid"), "request lost the host identifier");
    require(request.appId == 42, "request lost the app identifier");
    require(request.streamConfig.width == 3840, "request aliases mutable stream configuration");
    require(request.hostDisplayModes[0].width == 3840, "request aliases mutable server modes");
    require(request.serverCodecModeSupport == (SCM_HEVC | SCM_HEVC_MAIN10),
            "request lost the server capability advertisement");
    require(request.clientDisplayCapabilitiesVersion == 1,
            "request lost the client display capability advertisement");
    require(request.clientDisplayPreparationGeneration == 9,
            "request lost the client display preparation generation");
    require(request.gamepadMask == 0x5, "request lost the input mask");
    require(request.clientDisplayCapabilities == QByteArray("encoded-client-display"),
            "request aliases mutable client display capabilities");
}

void cancellationIsMonotonicAndGenerationTagged()
{
    SessionConnectionStartAttemptState state(23);

    require(state.matchesGeneration(23), "current generation was rejected");
    require(!state.matchesGeneration(22), "stale generation was accepted");
    require(state.acceptsEventOrResult(23), "current result was rejected");
    require(!state.acceptsEventOrResult(22), "stale result was accepted");
    require(!state.isInterruptionRequested(), "new attempt started interrupted");
    require(state.requestInterruption(), "first interruption request was not accepted");
    require(!state.requestInterruption(), "repeated interruption request was accepted twice");
    require(state.isInterruptionRequested(), "interruption request was not retained");
    require(!state.acceptsEventOrResult(23), "cancelled result was accepted");
}

void activeSessionLeaseHasExactlyOneReleaseClaimant()
{
    SessionConnectionStartAttemptState state(31);
    std::atomic_int claimants {0};
    std::vector<std::thread> threads;

    for (int i = 0; i < 16; ++i) {
        threads.emplace_back([&state, &claimants]() {
            if (state.claimActiveSessionRelease()) {
                claimants.fetch_add(1, std::memory_order_relaxed);
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }

    require(claimants.load(std::memory_order_relaxed) == 1,
            "active-session lease had multiple release claimants");
    require(!state.claimActiveSessionRelease(),
            "active-session lease became releasable again");
}

void connectionCleanupHasExactlyOneClaimant()
{
    SessionConnectionStartAttemptState state(37);

    require(state.claimConnectionCleanup(), "first connection cleanup was rejected");
    require(!state.claimConnectionCleanup(), "connection cleanup was claimed twice");
}

void abandonedAttemptWaitsForWorkerCompletion()
{
    SessionConnectionStartAttemptState sessionFirst(41);
    sessionFirst.markSessionAbandoned();
    require(!sessionFirst.shouldFinalizeAbandonedAttempt(),
            "abandoned attempt finalized while its worker was running");
    sessionFirst.markWorkerFinished();
    require(sessionFirst.shouldFinalizeAbandonedAttempt(),
            "abandoned attempt did not finalize after worker completion");

    SessionConnectionStartAttemptState workerFirst(43);
    workerFirst.markWorkerFinished();
    require(!workerFirst.shouldFinalizeAbandonedAttempt(),
            "live Session lost its lease when the worker finished");
    workerFirst.markSessionAbandoned();
    require(workerFirst.shouldFinalizeAbandonedAttempt(),
            "worker-finished attempt did not finalize when Session was abandoned");
}
}

int main(int argc, char* argv[])
{
    QCoreApplication application(argc, argv);

    immutableRequestOwnsEveryStartInput();
    cancellationIsMonotonicAndGenerationTagged();
    activeSessionLeaseHasExactlyOneReleaseClaimant();
    connectionCleanupHasExactlyOneClaimant();
    abandonedAttemptWaitsForWorkerCompletion();

    qInfo() << "Session connection handoff tests passed";
    return EXIT_SUCCESS;
}

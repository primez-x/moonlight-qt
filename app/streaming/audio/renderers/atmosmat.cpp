#include "atmosmat.h"

#ifdef Q_OS_WIN
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <ksmedia.h>
#include <avrt.h>

class AtmosMatRenderer::Impl
{
public:
    IMMDevice* device = nullptr;
    IAudioClient* client = nullptr;
    IAudioRenderClient* render = nullptr;
    HANDLE event = nullptr;
    UINT32 bufferFrames = 0;
    bool comInitialized = false;
};

static bool initializeComForCurrentThread(bool* shouldUninitialize)
{
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (hr == RPC_E_CHANGED_MODE) {
        // The caller already chose a compatible COM apartment. Do not undo
        // its initialization when the renderer is torn down.
        *shouldUninitialize = false;
        return true;
    }
    if (FAILED(hr)) {
        *shouldUninitialize = false;
        return false;
    }
    *shouldUninitialize = true;
    return true;
}

static WAVEFORMATEXTENSIBLE mat10Format()
{
    WAVEFORMATEXTENSIBLE format = {};
    format.Format.wFormatTag = WAVE_FORMAT_EXTENSIBLE;
    format.Format.nChannels = 8;
    format.Format.nSamplesPerSec = 192000;
    format.Format.wBitsPerSample = 16;
    format.Format.nBlockAlign = 16;
    format.Format.nAvgBytesPerSec = 3072000;
    format.Format.cbSize = sizeof(WAVEFORMATEXTENSIBLE) - sizeof(WAVEFORMATEX);
    format.Samples.wValidBitsPerSample = 16;
    format.dwChannelMask = KSAUDIO_SPEAKER_7POINT1;
    format.SubFormat = KSDATAFORMAT_SUBTYPE_IEC61937_DOLBY_MLP;
    return format;
}

AtmosMatRenderer::AtmosMatRenderer() : m_Impl(new Impl) {}
AtmosMatRenderer::~AtmosMatRenderer() { stop(); delete m_Impl; }

bool AtmosMatRenderer::preflight(QByteArray* canonicalDescriptor)
{
    if (canonicalDescriptor == nullptr) return false;
    canonicalDescriptor->clear();
    bool shouldUninitialize = false;
    if (!initializeComForCurrentThread(&shouldUninitialize)) return false;
    IMMDeviceEnumerator* enumerator = nullptr;
    IMMDevice* device = nullptr;
    IAudioClient* client = nullptr;
    WAVEFORMATEXTENSIBLE format = mat10Format();
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                  __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&enumerator));
    if (SUCCEEDED(hr)) hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &device);
    if (SUCCEEDED(hr)) hr = device->Activate(__uuidof(IAudioClient), CLSCTX_INPROC_SERVER, nullptr, reinterpret_cast<void**>(&client));
    if (SUCCEEDED(hr)) hr = client->IsFormatSupported(AUDCLNT_SHAREMODE_EXCLUSIVE, &format.Format, nullptr);
    if (SUCCEEDED(hr)) {
        // Canonical 52-byte MAT10 descriptor: native exact WFX plus transport
        // version and reserved format-contract bytes. It identifies no monitor.
        QByteArray descriptor(reinterpret_cast<const char*>(&format), sizeof(format));
        descriptor.append("MAT1", 4);
        descriptor.append(char(1)); descriptor.append(7, char(0));
        *canonicalDescriptor = descriptor.toHex();
    }
    if (client) client->Release();
    if (device) device->Release();
    if (enumerator) enumerator->Release();
    if (shouldUninitialize) CoUninitialize();
    return SUCCEEDED(hr) && canonicalDescriptor->size() == 104;
}

bool AtmosMatRenderer::start()
{
    if (!m_Impl || m_Impl->client) return false;
    if (!initializeComForCurrentThread(&m_Impl->comInitialized)) return false;
    IMMDeviceEnumerator* enumerator = nullptr;
    WAVEFORMATEXTENSIBLE format = mat10Format();
    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_INPROC_SERVER,
                                  __uuidof(IMMDeviceEnumerator), reinterpret_cast<void**>(&enumerator));
    if (SUCCEEDED(hr)) hr = enumerator->GetDefaultAudioEndpoint(eRender, eConsole, &m_Impl->device);
    if (SUCCEEDED(hr)) hr = m_Impl->device->Activate(__uuidof(IAudioClient), CLSCTX_INPROC_SERVER, nullptr, reinterpret_cast<void**>(&m_Impl->client));
    if (SUCCEEDED(hr)) hr = m_Impl->client->Initialize(AUDCLNT_SHAREMODE_EXCLUSIVE,
        AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 200000, 200000, &format.Format, nullptr);
    if (SUCCEEDED(hr)) { m_Impl->event = CreateEvent(nullptr, FALSE, FALSE, nullptr); hr = m_Impl->event ? S_OK : HRESULT_FROM_WIN32(GetLastError()); }
    if (SUCCEEDED(hr)) hr = m_Impl->client->SetEventHandle(m_Impl->event);
    if (SUCCEEDED(hr)) hr = m_Impl->client->GetBufferSize(&m_Impl->bufferFrames);
    if (SUCCEEDED(hr)) hr = m_Impl->client->GetService(__uuidof(IAudioRenderClient), reinterpret_cast<void**>(&m_Impl->render));
    if (SUCCEEDED(hr)) hr = m_Impl->client->Start();
    if (enumerator) enumerator->Release();
    if (FAILED(hr)) { stop(); return false; }
    return true;
}

bool AtmosMatRenderer::submit(const unsigned char* record, unsigned int bytes)
{
    if (!m_Impl || !m_Impl->client || !m_Impl->render || !record || bytes == 0 || bytes % 16 != 0) return false;
    const UINT32 frames = bytes / 16;
    if (frames > m_Impl->bufferFrames || WaitForSingleObject(m_Impl->event, 100) != WAIT_OBJECT_0) return false;
    UINT32 padding = 0; BYTE* buffer = nullptr;
    if (FAILED(m_Impl->client->GetCurrentPadding(&padding)) || frames > m_Impl->bufferFrames - padding ||
        FAILED(m_Impl->render->GetBuffer(frames, &buffer))) return false;
    memcpy(buffer, record, bytes);
    return SUCCEEDED(m_Impl->render->ReleaseBuffer(frames, 0));
}

void AtmosMatRenderer::stop()
{
    if (!m_Impl) return;
    if (m_Impl->client) m_Impl->client->Stop();
    if (m_Impl->render) { m_Impl->render->Release(); m_Impl->render = nullptr; }
    if (m_Impl->client) { m_Impl->client->Release(); m_Impl->client = nullptr; }
    if (m_Impl->device) { m_Impl->device->Release(); m_Impl->device = nullptr; }
    if (m_Impl->event) { CloseHandle(m_Impl->event); m_Impl->event = nullptr; }
    m_Impl->bufferFrames = 0;
    if (m_Impl->comInitialized) {
        CoUninitialize();
        m_Impl->comInitialized = false;
    }
}
#else
class AtmosMatRenderer::Impl {};
AtmosMatRenderer::AtmosMatRenderer() : m_Impl(new Impl) {}
AtmosMatRenderer::~AtmosMatRenderer() { delete m_Impl; }
bool AtmosMatRenderer::preflight(QByteArray*) { return false; }
bool AtmosMatRenderer::start() { return false; }
bool AtmosMatRenderer::submit(const unsigned char*, unsigned int) { return false; }
void AtmosMatRenderer::stop() {}
#endif

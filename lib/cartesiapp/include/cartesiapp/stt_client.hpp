#pragma once

#include <cartesiapp/types.hpp>
#include <cartesiapp/transport/http_transport.hpp>
#include <cartesiapp/transport/websocket_transport.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace cartesiapp {

struct SttWordTiming {
    std::string word;
    double start{0.0};
    double end{0.0};
};

// ---------------------------------------------------------------------------
// REST batch: POST /stt
// ---------------------------------------------------------------------------

struct SttBatchRequest {
    std::string model = stt::models::INK_WHISPER;
    std::optional<std::string> language;
    std::optional<std::string> encoding;   ///< required only for headerless raw PCM
    std::optional<int> sample_rate;        ///< required alongside `encoding`
    std::vector<std::string> timestamp_granularities = {stt::timestamp_granularity::WORD};
};

struct SttTranscriptionResult {
    std::string type;
    std::string request_id;
    std::string text;
    std::string language;
    double duration{0.0};
    std::vector<SttWordTiming> words;
};

/* REST client for Cartesia batch STT (POST /stt, multipart/form-data).
   All methods throw CartesiaApiException on HTTP >= 400. */
class SttRestClient {
public:
    explicit SttRestClient(
        std::string api_key,
        std::string api_version = api_versions::LATEST,
        std::shared_ptr<transport::IHttpTransport> http_transport = nullptr,
        std::string base_url = CARTESIA_BASE_URL);

    std::string transcribeFile(const std::string& file_path, const SttBatchRequest& request = {});
    SttTranscriptionResult transcribeFileTyped(const std::string& file_path, const SttBatchRequest& request = {});

    std::string transcribeBytes(const std::vector<std::uint8_t>& audio, const std::string& file_name,
                                 const SttBatchRequest& request = {});
    SttTranscriptionResult transcribeBytesTyped(const std::vector<std::uint8_t>& audio, const std::string& file_name,
                                                 const SttBatchRequest& request = {});

private:
    transport::HttpRequest makeRequest(const SttBatchRequest& request) const;

    std::string _apiKey;
    std::string _apiVersion;
    std::string _baseUrl;
    std::shared_ptr<transport::IHttpTransport> _httpTransport;
};

// ---------------------------------------------------------------------------
// Realtime (manual): wss://api.cartesia.ai/stt/websocket
// ---------------------------------------------------------------------------

struct SttRealtimeConfig {
    std::string model = stt::models::INK_WHISPER;
    std::string encoding = stt::encoding::PCM_S16LE;
    int sample_rate = sample_rate::SR_16000;
    std::optional<std::string> language; ///< ISO-639-1, defaults to "en" server-side
    std::optional<double> min_volume;                  ///< 0.0-1.0, ink-whisper only
    std::optional<double> max_silence_duration_secs;    ///< auto-finalize threshold, ink-whisper only
    std::optional<std::vector<std::string>> keyterms;   ///< up to 100 terms/1200 chars, ink-2 only
};

struct SttTranscriptEvent {
    std::string type; ///< "transcript"
    bool is_final{false};
    std::string request_id;
    std::string text;
    std::optional<double> duration;
    std::vector<SttWordTiming> words;
};

/// flush_done / done control messages, both {type, request_id}.
struct SttControlEvent {
    std::string type;
    std::string request_id;
};

struct SttErrorEvent {
    std::string type; ///< "error"
    int status_code{0};
    std::string title;
    std::string message;
    std::string error_code;
    std::string doc_url;
    std::string request_id;
};

/* Event-driven WebSocket client for Cartesia manual real-time STT: the caller
   decides when to finalize (sendFinalize) rather than relying on server-side
   turn detection — see SttTurnsRealtimeClient for the latter. */
class SttRealtimeClient {
public:
    using TranscriptCallback = std::function<void(const SttTranscriptEvent&)>;
    using ControlCallback = std::function<void(const SttControlEvent&)>;
    using ErrorCallback = std::function<void(const SttErrorEvent&)>;
    using TransportErrorCallback = std::function<void(const std::string&)>;
    using ClosedCallback = std::function<void()>;

    /// ca_file_path is ignored when ws_transport is supplied explicitly.
    explicit SttRealtimeClient(
        std::string api_key,
        std::string api_version = api_versions::LATEST,
        std::shared_ptr<transport::IWebSocketTransport> ws_transport = nullptr,
        std::string endpoint = std::string(CARTESIA_WS_BASE_URL) + "/stt/websocket",
        std::string ca_file_path = {});

    void setOnTranscript(TranscriptCallback callback);
    void setOnFlushDone(ControlCallback callback);
    void setOnDone(ControlCallback callback);
    void setOnError(ErrorCallback callback);
    void setOnTransportError(TransportErrorCallback callback);
    void setOnClosed(ClosedCallback callback);

    /// @throws std::runtime_error on connection failure.
    void connect(const SttRealtimeConfig& config);

    void sendAudio(const std::vector<std::uint8_t>& chunk);

    /// Ask the server to emit a transcript for buffered audio without closing.
    void sendFinalize();

    /// Flush remaining audio and end the session gracefully.
    void sendClose();

    void close();
    bool isOpen() const;

private:
    std::string _apiKey;
    std::string _apiVersion;
    std::string _endpoint;
    std::shared_ptr<transport::IWebSocketTransport> _wsTransport;

    TranscriptCallback _onTranscript;
    ControlCallback _onFlushDone;
    ControlCallback _onDone;
    ErrorCallback _onError;
    TransportErrorCallback _onTransportError;
    ClosedCallback _onClosed;
};

// ---------------------------------------------------------------------------
// Realtime (auto turn-detection): wss://api.cartesia.ai/stt/turns/websocket
// ---------------------------------------------------------------------------

struct SttTurnsConfig {
    std::string model = stt::models::INK_2;
    std::string encoding = stt::encoding::PCM_S16LE;
    int sample_rate = sample_rate::SR_16000;
    std::optional<double> turn_start_threshold;       ///< 0.5-0.9, default 0.8
    std::optional<double> turn_eager_end_threshold;   ///< 0.3-0.6, default 0.4
    std::optional<double> turn_end_threshold;         ///< 0.05-0.5, default 0.2
    std::optional<int> turn_end_timeout_ms;           ///< 640-11200, default 5600
    std::optional<std::vector<std::string>> keyterms; ///< up to 100 terms/1200 chars
};

/// connected | turn.start | turn.update | turn.eager_end | turn.resume | turn.end
struct SttTurnEvent {
    std::string type;
    std::string request_id;
    std::optional<std::string> transcript; ///< present on turn.update/eager_end/end
};

/// Dynamically adjust turn-detection thresholds mid-session; all fields optional.
struct SttTurnThresholdUpdate {
    std::optional<double> start_threshold;
    std::optional<double> eager_end_threshold;
    std::optional<double> end_threshold;
    std::optional<int> end_timeout_ms;
};

/* Event-driven WebSocket client for Cartesia real-time STT with built-in turn
   detection: the server decides when the user has started/paused/finished
   speaking instead of the caller calling sendFinalize(). */
class SttTurnsRealtimeClient {
public:
    using TurnEventCallback = std::function<void(const SttTurnEvent&)>;
    using ErrorCallback = std::function<void(const SttErrorEvent&)>;
    using TransportErrorCallback = std::function<void(const std::string&)>;
    using ClosedCallback = std::function<void()>;

    /// ca_file_path is ignored when ws_transport is supplied explicitly.
    explicit SttTurnsRealtimeClient(
        std::string api_key,
        std::string api_version = api_versions::LATEST,
        std::shared_ptr<transport::IWebSocketTransport> ws_transport = nullptr,
        std::string endpoint = std::string(CARTESIA_WS_BASE_URL) + "/stt/turns/websocket",
        std::string ca_file_path = {});

    void setOnTurnEvent(TurnEventCallback callback);
    void setOnError(ErrorCallback callback);
    void setOnTransportError(TransportErrorCallback callback);
    void setOnClosed(ClosedCallback callback);

    /// @throws std::runtime_error on connection failure.
    void connect(const SttTurnsConfig& config);

    void sendAudio(const std::vector<std::uint8_t>& chunk);
    void updateConfig(const SttTurnThresholdUpdate& update);

    /// Flush remaining audio and end the session gracefully.
    void sendClose();

    void close();
    bool isOpen() const;

private:
    std::string _apiKey;
    std::string _apiVersion;
    std::string _endpoint;
    std::shared_ptr<transport::IWebSocketTransport> _wsTransport;

    TurnEventCallback _onTurnEvent;
    ErrorCallback _onError;
    TransportErrorCallback _onTransportError;
    ClosedCallback _onClosed;
};

} // namespace cartesiapp

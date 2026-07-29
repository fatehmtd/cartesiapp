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

// ---------------------------------------------------------------------------
// REST: POST /tts/bytes
// ---------------------------------------------------------------------------

struct TtsBytesRequest {
    std::string model_id = tts::models::SONIC_3_5;
    std::string transcript;
    VoiceSpec voice;
    std::optional<std::string> language;
    OutputFormat output_format;
    std::optional<GenerationConfig> generation_config;
    std::optional<std::string> pronunciation_dict_id;
    std::optional<std::string> speed; ///< deprecated by Cartesia; prefer generation_config.speed
};

// ---------------------------------------------------------------------------
// Shared streaming event shape (used by both /tts/sse and /tts/websocket,
// which emit identical payloads)
// ---------------------------------------------------------------------------

struct TtsStreamEvent {
    std::string type; ///< "chunk" | "flush_done" | "done" | "timestamps" | "phoneme_timestamps" | "error"
    std::optional<std::string> context_id;
    bool done{false};
    int status_code{0};

    // type == "chunk"
    std::vector<std::uint8_t> audio; ///< decoded from the wire's base64 `data` field
    double step_time{0.0};

    // type == "flush_done"
    int flush_id{0};

    // type == "timestamps"
    std::vector<std::string> words;
    std::vector<double> word_start_times;
    std::vector<double> word_end_times;

    // type == "phoneme_timestamps"
    std::vector<std::string> phonemes;
    std::vector<double> phoneme_start_times;
    std::vector<double> phoneme_end_times;

    // type == "error"
    std::string error_code;
    std::string title;
    std::string message;
    std::string doc_url;
    std::string request_id;

    std::string raw_message;
};

/// Same request schema as the WebSocket's generation message; used for /tts/sse too.
struct TtsGenerationRequest {
    std::string model_id = tts::models::SONIC_3_5;
    std::string transcript;
    VoiceSpec voice;
    OutputFormat output_format;
    std::optional<GenerationConfig> generation_config;
    std::optional<std::string> language;

    /// Continue a previous generation under the same context (multi-turn streaming).
    std::optional<std::string> context_id;
    std::optional<bool> continue_;

    std::optional<int> max_buffer_delay_ms; ///< 0-5000ms, default 3000ms
    std::optional<bool> flush;
    std::optional<bool> add_timestamps;
    std::optional<bool> add_phoneme_timestamps;
    std::optional<bool> use_normalized_timestamps;
    std::optional<std::string> pronunciation_dict_id;
};

// ---------------------------------------------------------------------------
// TtsRestClient
// ---------------------------------------------------------------------------

/* REST client for Cartesia TTS (/tts/bytes, /tts/sse).
   All methods throw CartesiaApiException on HTTP >= 400. */
class TtsRestClient {
public:
    explicit TtsRestClient(
        std::string api_key,
        std::string api_version = api_versions::LATEST,
        std::shared_ptr<transport::IHttpTransport> http_transport = nullptr,
        std::string base_url = CARTESIA_BASE_URL);

    /// Blocking call; returns the full synthesized audio.
    std::vector<std::uint8_t> bytes(const TtsBytesRequest& request);

    /* Blocking call that parses the text/event-stream response and invokes on_event
       for each event as it arrives (chunk/timestamps/phoneme_timestamps/done/error),
       returning once the stream ends. */
    using EventCallback = std::function<void(const TtsStreamEvent&)>;
    void sse(const TtsGenerationRequest& request, const EventCallback& on_event);

private:
    transport::HttpRequest makeRequest(const std::string& path) const;

    std::string _apiKey;
    std::string _apiVersion;
    std::string _baseUrl;
    std::shared_ptr<transport::IHttpTransport> _httpTransport;
};

// ---------------------------------------------------------------------------
// TtsRealtimeClient  (wss://api.cartesia.ai/tts/websocket)
// ---------------------------------------------------------------------------

/* Event-driven WebSocket client for Cartesia real-time TTS. Multiple concurrent
   generations can share one connection by using distinct context_id values. */
class TtsRealtimeClient {
public:
    using EventCallback = std::function<void(const TtsStreamEvent&)>;
    using ErrorCallback = std::function<void(const std::string&)>;
    using ClosedCallback = std::function<void()>;

    /// ca_file_path is ignored when ws_transport is supplied explicitly.
    explicit TtsRealtimeClient(
        std::string api_key,
        std::string api_version = api_versions::LATEST,
        std::shared_ptr<transport::IWebSocketTransport> ws_transport = nullptr,
        std::string endpoint = std::string(CARTESIA_WS_BASE_URL) + "/tts/websocket",
        std::string ca_file_path = {});

    void setOnEvent(EventCallback callback);
    void setOnError(ErrorCallback callback);
    void setOnClosed(ClosedCallback callback);

    /// @throws std::runtime_error on connection failure.
    void connect();

    void sendGeneration(const TtsGenerationRequest& request);

    /// Force-flush a context's buffered text for immediate synthesis.
    void flushContext(const std::string& context_id);

    /// Cancel and discard an in-progress context.
    void cancelContext(const std::string& context_id);

    void close();
    bool isOpen() const;

    TtsStreamEvent parseEvent(const std::string& message) const;

private:
    std::string _apiKey;
    std::string _apiVersion;
    std::string _endpoint;
    std::shared_ptr<transport::IWebSocketTransport> _wsTransport;

    EventCallback _onEvent;
    ErrorCallback _onError;
    ClosedCallback _onClosed;
};

} // namespace cartesiapp

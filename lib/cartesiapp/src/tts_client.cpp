#include <cartesiapp/tts_client.hpp>
#include <cartesiapp/transport/curl_http_transport.hpp>
#ifdef _WIN32
#include <cartesiapp/transport/winhttp_websocket_transport.hpp>
#else
#include <cartesiapp/transport/lws_websocket_transport.hpp>
#endif

#include <nlohmann/json.hpp>
#include <cppcodec/base64_rfc4648.hpp>

#include <sstream>

namespace cartesiapp {
namespace {

using json = nlohmann::json;

std::string stringOrEmpty(const json& obj, const char* key)
{
    if (!obj.contains(key) || obj[key].is_null()) {
        return "";
    }
    if (obj[key].is_string()) {
        return obj[key].get<std::string>();
    }
    return obj[key].dump();
}

json outputFormatToJson(const OutputFormat& format)
{
    json out = {
        {"container", format.container},
        {"encoding", format.encoding},
        {"sample_rate", format.sample_rate},
    };
    if (format.bit_rate) {
        out["bit_rate"] = *format.bit_rate;
    }
    return out;
}

json generationConfigToJson(const GenerationConfig& config)
{
    json out = json::object();
    if (config.volume) out["volume"] = *config.volume;
    if (config.speed) out["speed"] = *config.speed;
    if (config.emotion) out["emotion"] = *config.emotion;
    return out;
}

json generationRequestToJson(const TtsGenerationRequest& request)
{
    json body;
    body["model_id"] = request.model_id;
    body["transcript"] = request.transcript;
    body["voice"] = {{"mode", request.voice.mode}, {"id", request.voice.id}};
    body["output_format"] = outputFormatToJson(request.output_format);

    if (request.generation_config) body["generation_config"] = generationConfigToJson(*request.generation_config);
    if (request.language) body["language"] = *request.language;
    if (request.context_id) body["context_id"] = *request.context_id;
    if (request.continue_) body["continue"] = *request.continue_;
    if (request.max_buffer_delay_ms) body["max_buffer_delay_ms"] = *request.max_buffer_delay_ms;
    if (request.flush) body["flush"] = *request.flush;
    if (request.add_timestamps) body["add_timestamps"] = *request.add_timestamps;
    if (request.add_phoneme_timestamps) body["add_phoneme_timestamps"] = *request.add_phoneme_timestamps;
    if (request.use_normalized_timestamps) body["use_normalized_timestamps"] = *request.use_normalized_timestamps;
    if (request.pronunciation_dict_id) body["pronunciation_dict_id"] = *request.pronunciation_dict_id;

    return body;
}

void throwIfError(const transport::HttpResponse& response, const std::string& operation)
{
    if (response.status_code >= 400) {
        const std::string body(response.body.begin(), response.body.end());
        ApiErrorDetail detail;
        detail.status_code = static_cast<int>(response.status_code);
        detail.raw_body = body;

        const auto payload = json::parse(body, nullptr, false);
        if (!payload.is_discarded()) {
            detail.error_code = stringOrEmpty(payload, "error_code");
            detail.title = stringOrEmpty(payload, "title");
            detail.message = stringOrEmpty(payload, "message");
            detail.doc_url = stringOrEmpty(payload, "doc_url");
            detail.request_id = stringOrEmpty(payload, "request_id");
        }

        throw CartesiaApiException(operation, std::move(detail));
    }
}

TtsStreamEvent parseTtsStreamEvent(const std::string& message)
{
    TtsStreamEvent event;
    event.raw_message = message;

    const json payload = json::parse(message, nullptr, false);
    if (payload.is_discarded()) {
        return event;
    }

    event.type = stringOrEmpty(payload, "type");
    if (payload.contains("context_id") && payload["context_id"].is_string()) {
        event.context_id = payload["context_id"].get<std::string>();
    }
    event.done = payload.value("done", false);
    event.status_code = payload.value("status_code", 0);

    if (event.type == "chunk") {
        const std::string encoded = stringOrEmpty(payload, "data");
        if (!encoded.empty()) {
            try {
                event.audio = cppcodec::base64_rfc4648::decode(encoded);
            } catch (const std::exception&) {
                // malformed base64 — leave audio empty rather than throw from a parser
            }
        }
        event.step_time = payload.value("step_time", 0.0);
    } else if (event.type == "flush_done") {
        event.flush_id = payload.value("flush_id", 0);
    } else if (event.type == "timestamps") {
        if (payload.contains("word_timestamps") && payload["word_timestamps"].is_object()) {
            const auto& wt = payload["word_timestamps"];
            if (wt.contains("words") && wt["words"].is_array()) {
                for (const auto& w : wt["words"]) {
                    event.words.push_back(w.is_string() ? w.get<std::string>() : w.dump());
                }
            }
            if (wt.contains("start") && wt["start"].is_array()) {
                for (const auto& s : wt["start"]) {
                    event.word_start_times.push_back(s.is_number() ? s.get<double>() : 0.0);
                }
            }
            if (wt.contains("end") && wt["end"].is_array()) {
                for (const auto& e : wt["end"]) {
                    event.word_end_times.push_back(e.is_number() ? e.get<double>() : 0.0);
                }
            }
        }
    } else if (event.type == "phoneme_timestamps") {
        if (payload.contains("phoneme_timestamps") && payload["phoneme_timestamps"].is_object()) {
            const auto& pt = payload["phoneme_timestamps"];
            if (pt.contains("phonemes") && pt["phonemes"].is_array()) {
                for (const auto& p : pt["phonemes"]) {
                    event.phonemes.push_back(p.is_string() ? p.get<std::string>() : p.dump());
                }
            }
            if (pt.contains("start") && pt["start"].is_array()) {
                for (const auto& s : pt["start"]) {
                    event.phoneme_start_times.push_back(s.is_number() ? s.get<double>() : 0.0);
                }
            }
            if (pt.contains("end") && pt["end"].is_array()) {
                for (const auto& e : pt["end"]) {
                    event.phoneme_end_times.push_back(e.is_number() ? e.get<double>() : 0.0);
                }
            }
        }
    } else if (event.type == "error") {
        event.error_code = stringOrEmpty(payload, "error_code");
        event.title = stringOrEmpty(payload, "title");
        event.message = stringOrEmpty(payload, "message");
        event.doc_url = stringOrEmpty(payload, "doc_url");
        event.request_id = stringOrEmpty(payload, "request_id");
    }

    return event;
}

/// Incrementally splits a text/event-stream body into blank-line-delimited blocks,
/// extracts the `data:` field(s), and parses each as a TtsStreamEvent.
class SseParser {
public:
    explicit SseParser(TtsRestClient::EventCallback on_event) : _onEvent(std::move(on_event)) {}

    void feed(const std::uint8_t* data, std::size_t len)
    {
        _buffer.append(reinterpret_cast<const char*>(data), len);

        std::size_t pos;
        while ((pos = _buffer.find("\n\n")) != std::string::npos) {
            const std::string block = _buffer.substr(0, pos);
            _buffer.erase(0, pos + 2);
            dispatch(block);
        }
    }

    void finish()
    {
        if (!_buffer.empty()) {
            dispatch(_buffer);
            _buffer.clear();
        }
    }

private:
    void dispatch(const std::string& block)
    {
        std::string data;
        std::istringstream stream(block);
        std::string line;
        while (std::getline(stream, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (line.rfind("data:", 0) == 0) {
                std::string value = line.substr(5);
                if (!value.empty() && value.front() == ' ') {
                    value.erase(0, 1);
                }
                if (!data.empty()) {
                    data += '\n';
                }
                data += value;
            }
        }
        if (!data.empty() && _onEvent) {
            _onEvent(parseTtsStreamEvent(data));
        }
    }

    TtsRestClient::EventCallback _onEvent;
    std::string _buffer;
};

} // namespace

// ---------------------------------------------------------------------------
// TtsRestClient
// ---------------------------------------------------------------------------

TtsRestClient::TtsRestClient(
    std::string api_key,
    std::string api_version,
    std::shared_ptr<transport::IHttpTransport> http_transport,
    std::string base_url)
    : _apiKey(std::move(api_key)),
      _apiVersion(std::move(api_version)),
      _baseUrl(std::move(base_url)),
      _httpTransport(std::move(http_transport))
{
    if (!_httpTransport) {
        _httpTransport = std::make_shared<transport::CurlHttpTransport>();
    }
}

transport::HttpRequest TtsRestClient::makeRequest(const std::string& path) const
{
    transport::HttpRequest request;
    request.method = transport::HttpMethod::Post;
    request.url = _baseUrl + path;
    request.headers["Authorization"] = "Bearer " + _apiKey;
    request.headers[HEADER_CARTESIA_VERSION] = _apiVersion;
    request.headers["User-Agent"] = USER_AGENT;
    return request;
}

std::vector<std::uint8_t> TtsRestClient::bytes(const TtsBytesRequest& request)
{
    json body;
    body["model_id"] = request.model_id;
    body["transcript"] = request.transcript;
    body["voice"] = {{"mode", request.voice.mode}, {"id", request.voice.id}};
    body["output_format"] = outputFormatToJson(request.output_format);
    if (request.language) body["language"] = *request.language;
    if (request.generation_config) body["generation_config"] = generationConfigToJson(*request.generation_config);
    if (request.pronunciation_dict_id) body["pronunciation_dict_id"] = *request.pronunciation_dict_id;
    if (request.speed) body["speed"] = *request.speed;

    auto http_request = makeRequest("/tts/bytes");
    http_request.content_type = "application/json";
    http_request.body = body.dump();

    const auto response = _httpTransport->send(http_request);
    throwIfError(response, "tts bytes");
    return response.body;
}

void TtsRestClient::sse(const TtsGenerationRequest& request, const EventCallback& on_event)
{
    auto http_request = makeRequest("/tts/sse");
    http_request.content_type = "application/json";
    http_request.body = generationRequestToJson(request).dump();
    http_request.headers["Accept"] = "text/event-stream";

    SseParser parser(on_event);
    http_request.on_data = [&parser](const std::uint8_t* data, std::size_t len) {
        parser.feed(data, len);
    };

    const auto response = _httpTransport->send(http_request);
    parser.finish();
    throwIfError(response, "tts sse");
}

// ---------------------------------------------------------------------------
// TtsRealtimeClient
// ---------------------------------------------------------------------------

TtsRealtimeClient::TtsRealtimeClient(
    std::string api_key,
    std::string api_version,
    std::shared_ptr<transport::IWebSocketTransport> ws_transport,
    std::string endpoint,
    std::string ca_file_path)
    : _apiKey(std::move(api_key)),
      _apiVersion(std::move(api_version)),
      _endpoint(std::move(endpoint)),
      _wsTransport(std::move(ws_transport))
{
    if (!_wsTransport) {
#ifdef _WIN32
        _wsTransport = std::make_shared<transport::WinHttpWebSocketTransport>();
        (void)ca_file_path;
#else
        // An empty ca_file_path means "use the library default", not "no CA bundle" —
        // passing it through unconditionally would shadow LwsWebSocketTransport's own
        // default argument with an explicit empty string.
        _wsTransport = ca_file_path.empty()
            ? std::make_shared<transport::LwsWebSocketTransport>()
            : std::make_shared<transport::LwsWebSocketTransport>(std::move(ca_file_path));
#endif
    }

    _wsTransport->setOnTextMessage([this](const std::string& message) {
        if (_onEvent) {
            _onEvent(parseEvent(message));
        }
    });
    _wsTransport->setOnError([this](const std::string& message) {
        if (_onError) {
            _onError(message);
        }
    });
    _wsTransport->setOnClose([this] {
        if (_onClosed) {
            _onClosed();
        }
    });
}

void TtsRealtimeClient::setOnEvent(EventCallback callback) { _onEvent = std::move(callback); }
void TtsRealtimeClient::setOnError(ErrorCallback callback) { _onError = std::move(callback); }
void TtsRealtimeClient::setOnClosed(ClosedCallback callback) { _onClosed = std::move(callback); }

void TtsRealtimeClient::connect()
{
    transport::WebSocketConnectOptions options;
    options.url = _endpoint + "?cartesia_version=" + _apiVersion;
    options.headers["X-API-Key"] = _apiKey;
    options.headers[HEADER_CARTESIA_VERSION] = _apiVersion;
    options.headers["User-Agent"] = USER_AGENT;
    _wsTransport->connect(options);
}

void TtsRealtimeClient::sendGeneration(const TtsGenerationRequest& request)
{
    _wsTransport->sendText(generationRequestToJson(request).dump());
}

void TtsRealtimeClient::flushContext(const std::string& context_id)
{
    json payload = {{"context_id", context_id}, {"flush", true}};
    _wsTransport->sendText(payload.dump());
}

void TtsRealtimeClient::cancelContext(const std::string& context_id)
{
    json payload = {{"context_id", context_id}, {"cancel", true}};
    _wsTransport->sendText(payload.dump());
}

void TtsRealtimeClient::close()
{
    _wsTransport->close();
}

bool TtsRealtimeClient::isOpen() const
{
    return _wsTransport->isOpen();
}

TtsStreamEvent TtsRealtimeClient::parseEvent(const std::string& message) const
{
    return parseTtsStreamEvent(message);
}

} // namespace cartesiapp

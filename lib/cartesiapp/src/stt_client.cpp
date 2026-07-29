#include <cartesiapp/stt_client.hpp>
#include <cartesiapp/transport/curl_http_transport.hpp>
#ifdef _WIN32
#include <cartesiapp/transport/winhttp_websocket_transport.hpp>
#else
#include <cartesiapp/transport/lws_websocket_transport.hpp>
#endif

#include <nlohmann/json.hpp>

#include <cctype>
#include <iomanip>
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

std::string urlEncode(const std::string& value)
{
    std::ostringstream encoded;
    encoded.fill('0');
    encoded << std::hex << std::uppercase;
    for (unsigned char c : value) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            encoded << static_cast<char>(c);
        } else {
            encoded << '%' << std::setw(2) << static_cast<int>(c);
        }
    }
    return encoded.str();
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

SttTranscriptionResult parseTranscription(const json& payload)
{
    SttTranscriptionResult result;
    result.type = stringOrEmpty(payload, "type");
    result.request_id = stringOrEmpty(payload, "request_id");
    result.text = stringOrEmpty(payload, "text");
    result.language = stringOrEmpty(payload, "language");
    result.duration = payload.value("duration", 0.0);

    if (payload.contains("words") && payload["words"].is_array()) {
        for (const auto& w : payload["words"]) {
            SttWordTiming word;
            word.word = stringOrEmpty(w, "word");
            word.start = w.value("start", 0.0);
            word.end = w.value("end", 0.0);
            result.words.push_back(std::move(word));
        }
    }

    return result;
}

std::string makeBatchQueryString(const SttBatchRequest& request)
{
    std::ostringstream out;
    bool first = true;
    auto append = [&](const std::string& key, const std::string& value) {
        out << (first ? "?" : "&") << key << "=" << urlEncode(value);
        first = false;
    };
    if (request.encoding) append("encoding", *request.encoding);
    if (request.sample_rate) append("sample_rate", std::to_string(*request.sample_rate));
    return out.str();
}

std::vector<transport::MultipartField> makeBatchFormFields(const SttBatchRequest& request)
{
    std::vector<transport::MultipartField> fields;
    fields.push_back({"model", request.model});
    if (request.language) {
        fields.push_back({"language", *request.language});
    }
    for (const auto& granularity : request.timestamp_granularities) {
        fields.push_back({"timestamp_granularities[]", granularity});
    }
    return fields;
}

SttTranscriptEvent parseTranscriptEvent(const json& payload)
{
    SttTranscriptEvent event;
    event.type = stringOrEmpty(payload, "type");
    event.is_final = payload.value("is_final", false);
    event.request_id = stringOrEmpty(payload, "request_id");
    event.text = stringOrEmpty(payload, "text");
    if (payload.contains("duration") && payload["duration"].is_number()) {
        event.duration = payload["duration"].get<double>();
    }
    if (payload.contains("words") && payload["words"].is_array()) {
        for (const auto& w : payload["words"]) {
            SttWordTiming word;
            word.word = stringOrEmpty(w, "word");
            word.start = w.value("start", 0.0);
            word.end = w.value("end", 0.0);
            event.words.push_back(std::move(word));
        }
    }
    return event;
}

SttErrorEvent parseErrorEvent(const json& payload)
{
    SttErrorEvent event;
    event.type = stringOrEmpty(payload, "type");
    event.status_code = payload.value("status_code", 0);
    event.title = stringOrEmpty(payload, "title");
    event.message = stringOrEmpty(payload, "message");
    event.error_code = stringOrEmpty(payload, "error_code");
    event.doc_url = stringOrEmpty(payload, "doc_url");
    event.request_id = stringOrEmpty(payload, "request_id");
    return event;
}

std::string appendKeytermParams(const std::optional<std::vector<std::string>>& keyterms)
{
    if (!keyterms) {
        return "";
    }
    std::ostringstream out;
    for (const auto& term : *keyterms) {
        out << "&keyterm=" << urlEncode(term);
    }
    return out.str();
}

} // namespace

// ---------------------------------------------------------------------------
// SttRestClient
// ---------------------------------------------------------------------------

SttRestClient::SttRestClient(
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

transport::HttpRequest SttRestClient::makeRequest(const SttBatchRequest& request) const
{
    transport::HttpRequest http_request;
    http_request.method = transport::HttpMethod::Post;
    http_request.url = _baseUrl + "/stt" + makeBatchQueryString(request);
    http_request.headers["Authorization"] = "Bearer " + _apiKey;
    http_request.headers[HEADER_CARTESIA_VERSION] = _apiVersion;
    http_request.headers["User-Agent"] = USER_AGENT;
    http_request.multipart_fields = makeBatchFormFields(request);
    return http_request;
}

std::string SttRestClient::transcribeFile(const std::string& file_path, const SttBatchRequest& request)
{
    auto http_request = makeRequest(request);
    http_request.multipart_files.push_back({"file", file_path, ""});

    const auto response = _httpTransport->send(http_request);
    throwIfError(response, "stt transcribe file");
    return std::string(response.body.begin(), response.body.end());
}

SttTranscriptionResult SttRestClient::transcribeFileTyped(const std::string& file_path, const SttBatchRequest& request)
{
    return parseTranscription(json::parse(transcribeFile(file_path, request)));
}

std::string SttRestClient::transcribeBytes(const std::vector<std::uint8_t>& audio, const std::string& file_name,
                                            const SttBatchRequest& request)
{
    auto http_request = makeRequest(request);
    http_request.multipart_bytes.push_back({"file", file_name, "", audio});

    const auto response = _httpTransport->send(http_request);
    throwIfError(response, "stt transcribe bytes");
    return std::string(response.body.begin(), response.body.end());
}

SttTranscriptionResult SttRestClient::transcribeBytesTyped(const std::vector<std::uint8_t>& audio,
                                                             const std::string& file_name,
                                                             const SttBatchRequest& request)
{
    return parseTranscription(json::parse(transcribeBytes(audio, file_name, request)));
}

// ---------------------------------------------------------------------------
// SttRealtimeClient
// ---------------------------------------------------------------------------

SttRealtimeClient::SttRealtimeClient(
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
        const auto payload = json::parse(message, nullptr, false);
        if (payload.is_discarded()) {
            return;
        }
        const std::string type = payload.value("type", "");
        if (type == "transcript") {
            if (_onTranscript) _onTranscript(parseTranscriptEvent(payload));
        } else if (type == "flush_done") {
            if (_onFlushDone) _onFlushDone({type, payload.value("request_id", "")});
        } else if (type == "done") {
            if (_onDone) _onDone({type, payload.value("request_id", "")});
        } else if (type == "error") {
            if (_onError) _onError(parseErrorEvent(payload));
        }
    });
    _wsTransport->setOnError([this](const std::string& message) {
        if (_onTransportError) _onTransportError(message);
    });
    _wsTransport->setOnClose([this] {
        if (_onClosed) _onClosed();
    });
}

void SttRealtimeClient::setOnTranscript(TranscriptCallback callback) { _onTranscript = std::move(callback); }
void SttRealtimeClient::setOnFlushDone(ControlCallback callback) { _onFlushDone = std::move(callback); }
void SttRealtimeClient::setOnDone(ControlCallback callback) { _onDone = std::move(callback); }
void SttRealtimeClient::setOnError(ErrorCallback callback) { _onError = std::move(callback); }
void SttRealtimeClient::setOnTransportError(TransportErrorCallback callback) { _onTransportError = std::move(callback); }
void SttRealtimeClient::setOnClosed(ClosedCallback callback) { _onClosed = std::move(callback); }

void SttRealtimeClient::connect(const SttRealtimeConfig& config)
{
    std::ostringstream url;
    url << _endpoint
        << "?model=" << urlEncode(config.model)
        << "&encoding=" << urlEncode(config.encoding)
        << "&sample_rate=" << config.sample_rate
        << "&cartesia_version=" << urlEncode(_apiVersion);
    if (config.language) url << "&language=" << urlEncode(*config.language);
    if (config.min_volume) url << "&min_volume=" << *config.min_volume;
    if (config.max_silence_duration_secs) url << "&max_silence_duration_secs=" << *config.max_silence_duration_secs;
    url << appendKeytermParams(config.keyterms);

    transport::WebSocketConnectOptions options;
    options.url = url.str();
    options.headers["X-API-Key"] = _apiKey;
    options.headers[HEADER_CARTESIA_VERSION] = _apiVersion;
    options.headers["User-Agent"] = USER_AGENT;
    _wsTransport->connect(options);
}

void SttRealtimeClient::sendAudio(const std::vector<std::uint8_t>& chunk)
{
    _wsTransport->sendBinary(chunk);
}

void SttRealtimeClient::sendFinalize()
{
    _wsTransport->sendText("finalize");
}

void SttRealtimeClient::sendClose()
{
    _wsTransport->sendText("close");
}

void SttRealtimeClient::close()
{
    _wsTransport->close();
}

bool SttRealtimeClient::isOpen() const
{
    return _wsTransport->isOpen();
}

// ---------------------------------------------------------------------------
// SttTurnsRealtimeClient
// ---------------------------------------------------------------------------

SttTurnsRealtimeClient::SttTurnsRealtimeClient(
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
        const auto payload = json::parse(message, nullptr, false);
        if (payload.is_discarded()) {
            return;
        }
        const std::string type = payload.value("type", "");
        if (type == "error") {
            if (_onError) _onError(parseErrorEvent(payload));
            return;
        }
        if (_onTurnEvent) {
            SttTurnEvent event;
            event.type = type;
            event.request_id = payload.value("request_id", "");
            if (payload.contains("transcript") && payload["transcript"].is_string()) {
                event.transcript = payload["transcript"].get<std::string>();
            }
            _onTurnEvent(event);
        }
    });
    _wsTransport->setOnError([this](const std::string& message) {
        if (_onTransportError) _onTransportError(message);
    });
    _wsTransport->setOnClose([this] {
        if (_onClosed) _onClosed();
    });
}

void SttTurnsRealtimeClient::setOnTurnEvent(TurnEventCallback callback) { _onTurnEvent = std::move(callback); }
void SttTurnsRealtimeClient::setOnError(ErrorCallback callback) { _onError = std::move(callback); }
void SttTurnsRealtimeClient::setOnTransportError(TransportErrorCallback callback) { _onTransportError = std::move(callback); }
void SttTurnsRealtimeClient::setOnClosed(ClosedCallback callback) { _onClosed = std::move(callback); }

void SttTurnsRealtimeClient::connect(const SttTurnsConfig& config)
{
    std::ostringstream url;
    url << _endpoint
        << "?model=" << urlEncode(config.model)
        << "&encoding=" << urlEncode(config.encoding)
        << "&sample_rate=" << config.sample_rate
        << "&cartesia_version=" << urlEncode(_apiVersion);
    if (config.turn_start_threshold) url << "&turn_start_threshold=" << *config.turn_start_threshold;
    if (config.turn_eager_end_threshold) url << "&turn_eager_end_threshold=" << *config.turn_eager_end_threshold;
    if (config.turn_end_threshold) url << "&turn_end_threshold=" << *config.turn_end_threshold;
    if (config.turn_end_timeout_ms) url << "&turn_end_timeout_ms=" << *config.turn_end_timeout_ms;
    url << appendKeytermParams(config.keyterms);

    transport::WebSocketConnectOptions options;
    options.url = url.str();
    options.headers["X-API-Key"] = _apiKey;
    options.headers[HEADER_CARTESIA_VERSION] = _apiVersion;
    options.headers["User-Agent"] = USER_AGENT;
    _wsTransport->connect(options);
}

void SttTurnsRealtimeClient::sendAudio(const std::vector<std::uint8_t>& chunk)
{
    _wsTransport->sendBinary(chunk);
}

void SttTurnsRealtimeClient::updateConfig(const SttTurnThresholdUpdate& update)
{
    json turn = json::object();
    if (update.start_threshold) turn["start_threshold"] = *update.start_threshold;
    if (update.eager_end_threshold) turn["eager_end_threshold"] = *update.eager_end_threshold;
    if (update.end_threshold) turn["end_threshold"] = *update.end_threshold;
    if (update.end_timeout_ms) turn["end_timeout_ms"] = *update.end_timeout_ms;

    json payload = {{"type", "config"}, {"turn", turn}};
    _wsTransport->sendText(payload.dump());
}

void SttTurnsRealtimeClient::sendClose()
{
    json payload = {{"type", "close"}};
    _wsTransport->sendText(payload.dump());
}

void SttTurnsRealtimeClient::close()
{
    _wsTransport->close();
}

bool SttTurnsRealtimeClient::isOpen() const
{
    return _wsTransport->isOpen();
}

} // namespace cartesiapp

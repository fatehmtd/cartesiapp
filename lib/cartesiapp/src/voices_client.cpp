#include <cartesiapp/voices_client.hpp>
#include <cartesiapp/transport/curl_http_transport.hpp>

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

std::string makeQueryString(const VoiceListRequest& request)
{
    std::ostringstream out;
    bool first = true;
    auto append = [&](const std::string& key, const std::string& value) {
        out << (first ? "?" : "&") << key << "=" << urlEncode(value);
        first = false;
    };

    if (request.limit) append("limit", std::to_string(*request.limit));
    if (request.starting_after) append("starting_after", *request.starting_after);
    if (request.ending_before) append("ending_before", *request.ending_before);
    if (request.q) append("q", *request.q);
    if (request.is_owner) append("is_owner", *request.is_owner ? "true" : "false");
    if (request.gender) append("gender", *request.gender);
    if (request.language) append("language", *request.language);
    if (request.expand) {
        for (const auto& field : *request.expand) {
            append("expand[]", field);
        }
    }
    return out.str();
}

Voice parseVoice(const json& payload)
{
    Voice voice;
    voice.id = stringOrEmpty(payload, "id");
    voice.name = stringOrEmpty(payload, "name");
    voice.tagline = stringOrEmpty(payload, "tagline");
    voice.description = stringOrEmpty(payload, "description");
    if (payload.contains("gender") && payload["gender"].is_string()) {
        voice.gender = payload["gender"].get<std::string>();
    }
    voice.language = stringOrEmpty(payload, "language");

    if (payload.contains("locales") && payload["locales"].is_array()) {
        for (const auto& locale : payload["locales"]) {
            VoiceLocale entry;
            entry.code = stringOrEmpty(locale, "code");
            entry.native = locale.value("native", false);
            voice.locales.push_back(std::move(entry));
        }
    }

    if (payload.contains("country") && payload["country"].is_string()) {
        voice.country = payload["country"].get<std::string>();
    }
    voice.is_owner = payload.value("is_owner", false);

    if (payload.contains("access") && payload["access"].is_object()) {
        voice.access.type = stringOrEmpty(payload["access"], "type");
        voice.access.visibility = stringOrEmpty(payload["access"], "visibility");
    }
    voice.is_public = payload.value("is_public", false);
    voice.created_at = stringOrEmpty(payload, "created_at");
    voice.is_pro = payload.value("is_pro", false);

    if (payload.contains("preview_file_url") && payload["preview_file_url"].is_string()) {
        voice.preview_file_url = payload["preview_file_url"].get<std::string>();
    }

    return voice;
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

} // namespace

VoicesClient::VoicesClient(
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

transport::HttpRequest VoicesClient::makeRequest(transport::HttpMethod method, const std::string& path) const
{
    transport::HttpRequest request;
    request.method = method;
    request.url = _baseUrl + path;
    request.headers["Authorization"] = "Bearer " + _apiKey;
    request.headers[HEADER_CARTESIA_VERSION] = _apiVersion;
    request.headers["User-Agent"] = USER_AGENT;
    return request;
}

std::string VoicesClient::list(const VoiceListRequest& request)
{
    const auto response = _httpTransport->send(
        makeRequest(transport::HttpMethod::Get, "/voices" + makeQueryString(request)));
    throwIfError(response, "list voices");
    return std::string(response.body.begin(), response.body.end());
}

VoiceListResult VoicesClient::listTyped(const VoiceListRequest& request)
{
    const auto payload = json::parse(list(request));
    VoiceListResult result;
    result.has_more = payload.value("has_more", false);
    if (payload.contains("next_page") && payload["next_page"].is_string()) {
        result.next_page = payload["next_page"].get<std::string>();
    }
    if (payload.contains("data") && payload["data"].is_array()) {
        for (const auto& voice : payload["data"]) {
            result.data.push_back(parseVoice(voice));
        }
    }
    return result;
}

std::string VoicesClient::get(const std::string& voice_id)
{
    const auto response = _httpTransport->send(
        makeRequest(transport::HttpMethod::Get, "/voices/" + voice_id));
    throwIfError(response, "get voice");
    return std::string(response.body.begin(), response.body.end());
}

Voice VoicesClient::getTyped(const std::string& voice_id)
{
    return parseVoice(json::parse(get(voice_id)));
}

} // namespace cartesiapp

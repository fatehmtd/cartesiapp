#include <cartesiapp/auth_client.hpp>
#include <cartesiapp/transport/curl_http_transport.hpp>

#include <nlohmann/json.hpp>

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

AuthClient::AuthClient(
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

std::string AuthClient::createAccessToken(const AccessTokenRequest& request)
{
    json body = json::object();
    if (request.grants) {
        body["grants"] = {
            {"tts", request.grants->tts},
            {"stt", request.grants->stt},
            {"agent", request.grants->agent},
        };
    }
    if (request.expires_in) {
        body["expires_in"] = *request.expires_in;
    }

    transport::HttpRequest http_request;
    http_request.method = transport::HttpMethod::Post;
    http_request.url = _baseUrl + "/access-token";
    http_request.content_type = "application/json";
    http_request.body = body.dump();
    http_request.headers["Authorization"] = "Bearer " + _apiKey;
    http_request.headers[HEADER_CARTESIA_VERSION] = _apiVersion;
    http_request.headers["User-Agent"] = USER_AGENT;

    const auto response = _httpTransport->send(http_request);
    throwIfError(response, "create access token");
    return std::string(response.body.begin(), response.body.end());
}

AccessTokenResult AuthClient::createAccessTokenTyped(const AccessTokenRequest& request)
{
    const auto payload = json::parse(createAccessToken(request));
    AccessTokenResult result;
    result.token = stringOrEmpty(payload, "token");
    return result;
}

} // namespace cartesiapp

#pragma once

#include <cartesiapp/types.hpp>
#include <cartesiapp/transport/http_transport.hpp>

#include <memory>
#include <optional>
#include <string>

namespace cartesiapp {

/// Which endpoints a minted access token may be used against.
struct AccessTokenGrants {
    bool tts{false};
    bool stt{false};
    bool agent{false};
};

/// Request body for `POST /access-token`.
struct AccessTokenRequest {
    std::optional<AccessTokenGrants> grants;
    std::optional<int> expires_in; ///< seconds, max 3600
};

struct AccessTokenResult {
    std::string token;
};

/* Mints short-lived access tokens for client-side use (browser/mobile), so the
   long-lived API key never has to be embedded in untrusted clients. Pass the
   resulting token as the `access_token` query parameter when connecting to a
   TTS/STT WebSocket endpoint instead of an X-API-Key header. */
class AuthClient {
public:
    explicit AuthClient(
        std::string api_key,
        std::string api_version = api_versions::LATEST,
        std::shared_ptr<transport::IHttpTransport> http_transport = nullptr,
        std::string base_url = CARTESIA_BASE_URL);

    /// @throws CartesiaApiException on HTTP >= 400.
    std::string createAccessToken(const AccessTokenRequest& request = {});
    AccessTokenResult createAccessTokenTyped(const AccessTokenRequest& request = {});

private:
    std::string _apiKey;
    std::string _apiVersion;
    std::string _baseUrl;
    std::shared_ptr<transport::IHttpTransport> _httpTransport;
};

} // namespace cartesiapp

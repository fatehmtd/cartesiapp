#pragma once

#include <cartesiapp/types.hpp>
#include <cartesiapp/transport/http_transport.hpp>

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace cartesiapp {

// ---------------------------------------------------------------------------
// Voice
// ---------------------------------------------------------------------------

struct VoiceLocale {
    std::string code; ///< BCP-47 locale tag, e.g. "en-GB"
    bool native{false};
};

/// A voice's sharing/visibility settings.
struct VoiceAccess {
    std::string type;       ///< "private" or "public"
    std::string visibility; ///< "owner" or "all"
};

struct Voice {
    std::string id;
    std::string name;
    std::string tagline;
    std::string description;
    std::optional<std::string> gender;
    std::string language;
    std::vector<VoiceLocale> locales;
    std::optional<std::string> country;
    bool is_owner{false};
    VoiceAccess access;
    bool is_public{false}; ///< deprecated by Cartesia; prefer `access`
    std::string created_at;
    bool is_pro{false};
    std::optional<std::string> preview_file_url; ///< only present when requested via `expand`
};

struct VoiceListRequest {
    std::optional<int> limit;
    std::optional<std::string> starting_after;
    std::optional<std::string> ending_before;
    std::optional<std::string> q; ///< search by name, description, or voice ID
    std::optional<bool> is_owner;
    std::optional<std::string> gender;
    std::optional<std::string> language;
    std::optional<std::vector<std::string>> expand; ///< e.g. {"preview_file_url"}
};

struct VoiceListResult {
    std::vector<Voice> data;
    bool has_more{false};
    std::optional<std::string> next_page;
};

// ---------------------------------------------------------------------------
// VoicesClient
// ---------------------------------------------------------------------------

/* REST client for the Cartesia Voices API (GET /voices, GET /voices/{id}).
   Each operation has a raw (JSON string) and a Typed (struct) variant.
   All methods throw CartesiaApiException on HTTP >= 400. */
class VoicesClient {
public:
    explicit VoicesClient(
        std::string api_key,
        std::string api_version = api_versions::LATEST,
        std::shared_ptr<transport::IHttpTransport> http_transport = nullptr,
        std::string base_url = CARTESIA_BASE_URL);

    std::string list(const VoiceListRequest& request = {});
    VoiceListResult listTyped(const VoiceListRequest& request = {});

    std::string get(const std::string& voice_id);
    Voice getTyped(const std::string& voice_id);

private:
    transport::HttpRequest makeRequest(transport::HttpMethod method, const std::string& path) const;

    std::string _apiKey;
    std::string _apiVersion;
    std::string _baseUrl;
    std::shared_ptr<transport::IHttpTransport> _httpTransport;
};

} // namespace cartesiapp

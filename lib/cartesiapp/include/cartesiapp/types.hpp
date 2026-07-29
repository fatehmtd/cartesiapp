#pragma once

#include <cartesiapp/api_constants.hpp>

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace cartesiapp {

constexpr const char* USER_AGENT = "cartesiapp/0.2";
constexpr const char* CARTESIA_BASE_URL = "https://api.cartesia.ai";
constexpr const char* CARTESIA_WS_BASE_URL = "wss://api.cartesia.ai";
constexpr const char* HEADER_CARTESIA_VERSION = "Cartesia-Version";

// ---------------------------------------------------------------------------
// Shared request types
// ---------------------------------------------------------------------------

/// Selects which voice a TTS request should use.
struct VoiceSpec {
    std::string mode = voice_mode::ID;
    std::string id;
};

/// Output audio container/encoding/sample rate for a TTS request.
struct OutputFormat {
    std::string container = tts::container::RAW;
    std::string encoding = tts::encoding::PCM_S16LE;
    int sample_rate = sample_rate::SR_24000;
    std::optional<int> bit_rate; ///< mp3 container only
};

/// Fine-grained generation controls for a TTS request.
struct GenerationConfig {
    std::optional<float> volume;  ///< 0.5-2.0, default 1.0
    std::optional<float> speed;   ///< 0.6-1.5, default 1.0
    std::optional<std::string> emotion;
};

// ---------------------------------------------------------------------------
// Error handling
// ---------------------------------------------------------------------------

/// Cartesia's REST/WebSocket error payload shape.
struct ApiErrorDetail {
    int status_code{0};
    std::string error_code;
    std::string title;
    std::string message;
    std::string doc_url;
    std::string request_id;
    std::string context_id;
    std::string raw_body;
};

/// Thrown for Cartesia API errors (HTTP >= 400, or a `type: "error"` WebSocket message).
class CartesiaApiException : public std::runtime_error {
public:
    CartesiaApiException(std::string operation, ApiErrorDetail detail)
        : std::runtime_error(makeWhat(operation, detail)),
          _operation(std::move(operation)),
          _detail(std::move(detail))
    {
    }

    const std::string& operation() const noexcept { return _operation; }
    const ApiErrorDetail& detail() const noexcept { return _detail; }

private:
    static std::string makeWhat(const std::string& operation, const ApiErrorDetail& detail)
    {
        std::string out = "[cartesiapp] " + operation + " failed with status " + std::to_string(detail.status_code);
        if (!detail.error_code.empty()) {
            out += ", error_code=" + detail.error_code;
        }
        if (!detail.title.empty()) {
            out += ", title=" + detail.title;
        }
        if (!detail.message.empty()) {
            out += ", message=" + detail.message;
        }
        if (!detail.request_id.empty()) {
            out += ", request_id=" + detail.request_id;
        }
        return out;
    }

    std::string _operation;
    ApiErrorDetail _detail;
};

} // namespace cartesiapp

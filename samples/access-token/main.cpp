// Demonstrates minting a short-lived access token via POST /access-token, so a
// long-lived API key never needs to be embedded in an untrusted client.
//
//   CARTESIA_API_KEY=sk_car_... ./CartesiaPP_Sample_Access_Token

#include <cartesiapp/cartesiapp.hpp>

#include <CLI/CLI.hpp>
#include <spdlog/spdlog.h>

#include <cstdlib>

int main(int argc, char** argv)
{
    CLI::App app{"CartesiaPP access token sample"};

    std::string apiKey;
    int expiresIn = 60;
    bool debug = false;

    app.add_option("--api-key", apiKey, "Cartesia API key (defaults to $CARTESIA_API_KEY)");
    app.add_option("--expires-in", expiresIn, "Token lifetime in seconds (max 3600)");
    app.add_flag("--debug", debug, "Enable debug logging");
    CLI11_PARSE(app, argc, argv);

    if (debug) spdlog::set_level(spdlog::level::debug);

    if (apiKey.empty()) {
        if (const char* env = std::getenv("CARTESIA_API_KEY")) {
            apiKey = env;
        }
    }
    if (apiKey.empty()) {
        spdlog::error("Set CARTESIA_API_KEY or pass --api-key");
        return EXIT_FAILURE;
    }

    try {
        cartesiapp::AuthClient auth(apiKey);

        cartesiapp::AccessTokenRequest request;
        request.expires_in = expiresIn;
        request.grants = cartesiapp::AccessTokenGrants{};
        request.grants->tts = true;
        request.grants->stt = true;

        const auto result = auth.createAccessTokenTyped(request);

        spdlog::info("Minted access token (expires in {}s): {}", expiresIn, result.token);
        spdlog::info("Use it as the 'access_token' query parameter when connecting to a");
        spdlog::info("TTS/STT WebSocket endpoint from a browser or mobile client instead of");
        spdlog::info("embedding the long-lived API key.");
    } catch (const cartesiapp::CartesiaApiException& e) {
        spdlog::error("Cartesia API error: {}", e.what());
        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        spdlog::error("Error: {}", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

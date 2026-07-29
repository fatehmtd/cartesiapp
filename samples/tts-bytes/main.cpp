// Demonstrates REST TTS: list voices, pick one, synthesize a full clip to a WAV file.
//
//   CARTESIA_API_KEY=sk_car_... ./CartesiaPP_Sample_TTS_Bytes [--voice-gender masculine]

#include <cartesiapp/cartesiapp.hpp>

#include <CLI/CLI.hpp>
#include <spdlog/spdlog.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>

int main(int argc, char** argv)
{
    CLI::App app{"CartesiaPP TTS bytes sample"};

    std::string apiKey;
    std::string voiceGender = cartesiapp::voices::gender::MASCULINE;
    bool debug = false;

    app.add_option("--api-key", apiKey, "Cartesia API key (defaults to $CARTESIA_API_KEY)");
    app.add_option("--voice-gender", voiceGender, "Voice gender filter (masculine/feminine/gender_neutral)");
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
        cartesiapp::VoicesClient voices(apiKey);

        cartesiapp::VoiceListRequest listRequest;
        listRequest.gender = voiceGender;
        listRequest.limit = 5;
        const auto page = voices.listTyped(listRequest);

        spdlog::info("Retrieved {} voices (has_more={})", page.data.size(), page.has_more);
        if (page.data.empty()) {
            spdlog::error("No voices matched gender '{}'", voiceGender);
            return EXIT_FAILURE;
        }

        for (const auto& voice : page.data) {
            spdlog::info("- {} ({}), language={}", voice.name, voice.id, voice.language);
        }

        cartesiapp::TtsRestClient tts(apiKey);

        cartesiapp::TtsBytesRequest request;
        request.model_id = cartesiapp::tts::models::SONIC_3_5;
        request.transcript = "Hello world, this is a test of the Cartesia Text to Speech byte synthesis feature.";
        request.voice.id = page.data.front().id;
        request.output_format.container = cartesiapp::tts::container::WAV;
        request.output_format.encoding = cartesiapp::tts::encoding::PCM_S16LE;
        request.output_format.sample_rate = cartesiapp::sample_rate::SR_44100;
        request.generation_config = cartesiapp::GenerationConfig{};
        request.generation_config->emotion = cartesiapp::tts::emotion::HAPPY;
        request.generation_config->speed = 1.0f;
        request.generation_config->volume = 1.0f;

        const auto audio = tts.bytes(request);

        const auto outPath = std::filesystem::absolute("tts_output.wav");
        std::ofstream out(outPath, std::ios::binary);
        out.write(reinterpret_cast<const char*>(audio.data()), static_cast<std::streamsize>(audio.size()));
        spdlog::info("Wrote {} bytes to {}", audio.size(), outPath.string());
    } catch (const cartesiapp::CartesiaApiException& e) {
        spdlog::error("Cartesia API error: {}", e.what());
        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        spdlog::error("Error: {}", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

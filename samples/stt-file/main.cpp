// Demonstrates batch STT transcription of an audio file via POST /stt.
//
//   CARTESIA_API_KEY=sk_car_... ./CartesiaPP_Sample_STT_File [--file ../data/tts_output.mp3]

#include <cartesiapp/cartesiapp.hpp>

#include <CLI/CLI.hpp>
#include <spdlog/spdlog.h>

#include <cstdlib>

int main(int argc, char** argv)
{
    CLI::App app{"CartesiaPP STT file sample"};

    std::string apiKey;
    std::string filePath = "../data/tts_output.mp3";
    bool debug = false;

    app.add_option("--api-key", apiKey, "Cartesia API key (defaults to $CARTESIA_API_KEY)");
    app.add_option("--file", filePath, "Audio file to transcribe");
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
        cartesiapp::SttRestClient stt(apiKey);

        cartesiapp::SttBatchRequest request;
        // encoding/sample_rate are only needed for headerless raw PCM; the mp3/wav
        // sample files carry their own container headers so we leave them unset.

        const auto result = stt.transcribeFileTyped(filePath, request);

        spdlog::info("Request ID: {}", result.request_id);
        spdlog::info("Language: {}", result.language.empty() ? "N/A" : result.language);
        spdlog::info("Duration: {} seconds", result.duration);
        spdlog::info("Transcribed text: {}", result.text);

        spdlog::info("Word timings:");
        for (const auto& word : result.words) {
            spdlog::info("  '{}' [{:.2f}s - {:.2f}s]", word.word, word.start, word.end);
        }
    } catch (const cartesiapp::CartesiaApiException& e) {
        spdlog::error("Cartesia API error: {}", e.what());
        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        spdlog::error("Error: {}", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

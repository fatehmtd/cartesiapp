// Demonstrates the /tts/sse endpoint: audio chunks arrive incrementally over a
// single POST response instead of a persistent WebSocket connection.
//
//   CARTESIA_API_KEY=sk_car_... ./CartesiaPP_Sample_TTS_SSE

#include <cartesiapp/cartesiapp.hpp>

#include <CLI/CLI.hpp>
#include <spdlog/spdlog.h>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>

int main(int argc, char** argv)
{
    CLI::App app{"CartesiaPP TTS SSE sample"};

    std::string apiKey;
    std::string voiceId;
    bool debug = false;

    app.add_option("--api-key", apiKey, "Cartesia API key (defaults to $CARTESIA_API_KEY)");
    app.add_option("--voice-id", voiceId, "Voice ID to use (defaults to the first available voice)");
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
        if (voiceId.empty()) {
            cartesiapp::VoicesClient voices(apiKey);
            cartesiapp::VoiceListRequest listRequest;
            listRequest.limit = 1;
            const auto page = voices.listTyped(listRequest);
            if (page.data.empty()) {
                spdlog::error("No voices available on this account");
                return EXIT_FAILURE;
            }
            voiceId = page.data.front().id;
        }

        cartesiapp::TtsGenerationRequest request;
        request.model_id = cartesiapp::tts::models::SONIC_3_5;
        request.transcript = "This clip is streamed over server-sent events instead of a WebSocket.";
        request.voice.id = voiceId;
        request.output_format.container = cartesiapp::tts::container::RAW;
        request.output_format.encoding = cartesiapp::tts::encoding::PCM_S16LE;
        request.output_format.sample_rate = cartesiapp::sample_rate::SR_44100;
        request.add_timestamps = true;

        const auto outPath = std::filesystem::absolute("tts_sse_output.raw");
        std::ofstream out(outPath, std::ios::binary);

        cartesiapp::TtsRestClient tts(apiKey);

        const auto start = std::chrono::steady_clock::now();
        bool firstChunk = true;
        std::size_t totalBytes = 0;

        tts.sse(request, [&](const cartesiapp::TtsStreamEvent& event) {
            if (event.type == "chunk") {
                if (firstChunk) {
                    firstChunk = false;
                    const auto ttfb = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - start);
                    spdlog::info("Time to first audio chunk: {} ms", ttfb.count());
                }
                out.write(reinterpret_cast<const char*>(event.audio.data()),
                          static_cast<std::streamsize>(event.audio.size()));
                totalBytes += event.audio.size();
            } else if (event.type == "timestamps") {
                spdlog::info("Received {} word timestamps", event.words.size());
            } else if (event.type == "done") {
                spdlog::info("Stream done (context_id={})", event.context_id.value_or("N/A"));
            } else if (event.type == "error") {
                spdlog::error("Stream error: {} - {}", event.error_code, event.message);
            }
        });

        spdlog::info("Wrote {} audio bytes to {}", totalBytes, outPath.string());
    } catch (const cartesiapp::CartesiaApiException& e) {
        spdlog::error("Cartesia API error: {}", e.what());
        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        spdlog::error("Error: {}", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

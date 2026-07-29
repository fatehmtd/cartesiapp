// Demonstrates real-time TTS over the /tts/websocket endpoint.
//
//   CARTESIA_API_KEY=sk_car_... ./CartesiaPP_Sample_TTS_Streaming

#include <cartesiapp/cartesiapp.hpp>

#include <CLI/CLI.hpp>
#include <spdlog/spdlog.h>

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>

namespace {

std::string generateContextId()
{
    const auto now = std::chrono::high_resolution_clock::now();
    const auto timestamp = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch()).count();
    return "context-" + std::to_string(timestamp);
}

} // namespace

int main(int argc, char** argv)
{
    CLI::App app{"CartesiaPP TTS streaming sample"};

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
            listRequest.gender = cartesiapp::voices::gender::FEMININE;
            listRequest.limit = 1;
            const auto page = voices.listTyped(listRequest);
            if (page.data.empty()) {
                spdlog::error("No voices available on this account");
                return EXIT_FAILURE;
            }
            voiceId = page.data.front().id;
        }

        const auto outPath = std::filesystem::absolute("tts_streaming_output.raw");
        std::ofstream out(outPath, std::ios::binary);

        std::mutex mutex;
        std::condition_variable cv;
        bool done = false;
        bool firstChunk = true;
        std::size_t totalBytes = 0;
        const auto start = std::chrono::steady_clock::now();

        cartesiapp::TtsRealtimeClient client(apiKey);
        client.setOnEvent([&](const cartesiapp::TtsStreamEvent& event) {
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
            } else if (event.type == "done") {
                spdlog::info("Generation done (context_id={})", event.context_id.value_or("N/A"));
                { std::lock_guard<std::mutex> lock(mutex); done = true; }
                cv.notify_one();
            } else if (event.type == "error") {
                spdlog::error("Stream error: {} - {}", event.error_code, event.message);
                { std::lock_guard<std::mutex> lock(mutex); done = true; }
                cv.notify_one();
            }
        });
        client.setOnError([&](const std::string& message) {
            spdlog::error("Transport error: {}", message);
            { std::lock_guard<std::mutex> lock(mutex); done = true; }
            cv.notify_one();
        });
        client.setOnClosed([&] {
            spdlog::info("WebSocket closed");
            { std::lock_guard<std::mutex> lock(mutex); done = true; }
            cv.notify_one();
        });

        client.connect();
        spdlog::info("Connected to {}/tts/websocket", cartesiapp::CARTESIA_WS_BASE_URL);

        cartesiapp::TtsGenerationRequest request;
        request.model_id = cartesiapp::tts::models::SONIC_3_5;
        request.transcript = "Hello, this is a test of the Cartesia Text to Speech streaming API.";
        request.voice.id = voiceId;
        request.output_format.container = cartesiapp::tts::container::RAW;
        request.output_format.encoding = cartesiapp::tts::encoding::PCM_S16LE;
        request.output_format.sample_rate = cartesiapp::sample_rate::SR_48000;
        request.context_id = generateContextId();
        request.continue_ = false;

        client.sendGeneration(request);

        std::unique_lock<std::mutex> lock(mutex);
        cv.wait(lock, [&] { return done; });

        client.close();
        spdlog::info("Wrote {} audio bytes to {}", totalBytes, outPath.string());
    } catch (const std::exception& e) {
        spdlog::error("Error: {}", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

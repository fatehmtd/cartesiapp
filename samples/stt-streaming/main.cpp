// Demonstrates manual real-time STT over /stt/websocket: the caller decides
// when to finalize by calling sendFinalize()/sendClose() rather than relying
// on server-side turn detection (see stt-turns-streaming for that).
//
//   CARTESIA_API_KEY=sk_car_... ./CartesiaPP_Sample_STT_Streaming [--file ../data/tts_output.wav]

#include <cartesiapp/cartesiapp.hpp>

#include <CLI/CLI.hpp>
#include <spdlog/spdlog.h>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <thread>
#include <vector>

int main(int argc, char** argv)
{
    CLI::App app{"CartesiaPP STT streaming sample"};

    std::string apiKey;
    std::string filePath = "../data/tts_output.wav";
    bool debug = false;

    app.add_option("--api-key", apiKey, "Cartesia API key (defaults to $CARTESIA_API_KEY)");
    app.add_option("--file", filePath, "16-bit PCM WAV file to stream");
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

    std::ifstream audioFile(filePath, std::ios::binary);
    if (!audioFile) {
        spdlog::error("Failed to open audio file: {}", filePath);
        return EXIT_FAILURE;
    }
    audioFile.seekg(0, std::ios::end);
    const std::streamsize fileSize = audioFile.tellg();
    constexpr std::streamsize kWavHeaderSize = 44;
    if (fileSize <= kWavHeaderSize) {
        spdlog::error("Audio file is too small to contain valid WAV data");
        return EXIT_FAILURE;
    }
    audioFile.seekg(kWavHeaderSize, std::ios::beg);
    std::vector<std::uint8_t> buffer(static_cast<std::size_t>(fileSize - kWavHeaderSize));
    audioFile.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
    audioFile.close();

    std::atomic<bool> stopRequested{false};

    try {
        cartesiapp::SttRealtimeClient client(apiKey);
        client.setOnTranscript([](const cartesiapp::SttTranscriptEvent& event) {
            spdlog::info("[{}] '{}'", event.is_final ? "final" : "partial", event.text);
            for (const auto& word : event.words) {
                spdlog::debug("  '{}' [{:.2f}s - {:.2f}s]", word.word, word.start, word.end);
            }
        });
        client.setOnDone([&](const cartesiapp::SttControlEvent& event) {
            spdlog::info("Done (request_id={})", event.request_id);
            stopRequested.store(true);
        });
        client.setOnFlushDone([](const cartesiapp::SttControlEvent& event) {
            spdlog::info("Flush done (request_id={})", event.request_id);
        });
        client.setOnError([&](const cartesiapp::SttErrorEvent& event) {
            spdlog::error("STT error: {} - {}", event.error_code, event.message);
            stopRequested.store(true);
        });
        client.setOnTransportError([&](const std::string& message) {
            spdlog::error("Transport error: {}", message);
            stopRequested.store(true);
        });
        client.setOnClosed([&] {
            spdlog::info("WebSocket closed");
            stopRequested.store(true);
        });

        cartesiapp::SttRealtimeConfig config;
        config.model = cartesiapp::stt::models::INK_WHISPER;
        config.encoding = cartesiapp::stt::encoding::PCM_S16LE;
        config.sample_rate = cartesiapp::sample_rate::SR_16000;
        config.language = "en";
        config.min_volume = 0.01;

        client.connect(config);
        spdlog::info("Connected; streaming {} bytes of audio", buffer.size());

        // ~100ms of audio per chunk at 16kHz/16-bit mono
        constexpr std::size_t kChunkSize = 3200;
        std::size_t offset = 0;
        while (offset < buffer.size()) {
            const std::size_t chunkLen = std::min(kChunkSize, buffer.size() - offset);
            client.sendAudio({buffer.begin() + static_cast<long>(offset),
                               buffer.begin() + static_cast<long>(offset + chunkLen)});
            offset += chunkLen;
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        spdlog::info("Finished sending audio; requesting finalize");
        client.sendFinalize();

        while (!stopRequested.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        client.close();
    } catch (const std::exception& e) {
        spdlog::error("Error: {}", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

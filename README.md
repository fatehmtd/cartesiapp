<p align="center">
  <img src="cartesiapp.png" alt="CartesiaPP Logo" width="800">
</p>

# CartesiaPP

C++ client for the [Cartesia.ai](https://cartesia.ai) API — text-to-speech and speech-to-text, over REST, Server-Sent Events, and WebSocket.

## Features

| Area | REST | Streaming |
|------|------|-----------|
| Text-to-Speech | `/tts/bytes`, `/tts/sse` | `/tts/websocket` |
| Speech-to-Text | `/stt` (batch) | `/stt/websocket` (manual), `/stt/turns/websocket` (auto turn detection) |
| Voices | list, get | — |
| Auth | short-lived access tokens (`/access-token`) | — |

- 35+ languages, `sonic-3.5`/`sonic-3`/`sonic-latest` TTS models, `ink-whisper`/`ink-2` STT models
- Word- and phoneme-level timestamps, 50+ emotion presets, pronunciation dictionaries
- Multiplexed TTS contexts and manual or server-driven (turn-detected) STT sessions
- See [docs/api_coverage.md](docs/api_coverage.md) for the exact endpoint/parameter checklist

## Requirements

| Dependency | Fetched automatically? |
|---|---|
| spdlog, nlohmann-json | Yes (CMake FetchContent, or reused if already on the system) |
| libcurl | Yes — built from source with mbedTLS (non-Windows) or Schannel (Windows) |
| libwebsockets | Yes, non-Windows only — Windows uses the native WinHTTP WebSocket API instead |
| mbedTLS | Yes, non-Windows only — shared TLS backend for curl and libwebsockets |
| CLI11, cppcodec | Yes, sample applications only |

No vcpkg, no Boost, no manually-installed system packages. Everything is resolved via `find_package` first (so a system-installed copy is reused if present) and falls back to building from source otherwise.

## Build

```bash
git clone https://github.com/fatehmtd/cartesiapp.git
cd cartesiapp
cmake -B build
cmake --build build
```

Library-only build (skip the sample applications):

```bash
cmake -B build -DCARTESIAPP_BUILD_SAMPLES=OFF
```

## Integrating into your project

### CMake FetchContent

```cmake
include(FetchContent)

FetchContent_Declare(
    cartesiapp
    GIT_REPOSITORY https://github.com/fatehmtd/cartesiapp.git
    GIT_TAG        main  # or a specific tag/commit
)
FetchContent_MakeAvailable(cartesiapp)

target_link_libraries(your_target PRIVATE cartesiapp)
```

### Git submodule

```bash
git submodule add https://github.com/fatehmtd/cartesiapp.git deps/cartesiapp
git submodule update --init --recursive
```

```cmake
add_subdirectory(deps/cartesiapp)
target_link_libraries(your_target PRIVATE cartesiapp)
```

## Quick start

Set your API key:

```bash
export CARTESIA_API_KEY=sk_car_...
```

Each client below is constructed independently — there's no monolithic "do everything" facade. All accept an optional injected transport (`shared_ptr<transport::IHttpTransport>` / `shared_ptr<transport::IWebSocketTransport>`), so you can substitute a fake for testing.

### Text-to-Speech (REST)

```cpp
#include <cartesiapp/cartesiapp.hpp>

cartesiapp::VoicesClient voices(apiKey);
auto page = voices.listTyped({});

cartesiapp::TtsRestClient tts(apiKey);
cartesiapp::TtsBytesRequest request;
request.transcript = "Hello world, this is a test message.";
request.voice.id = page.data.front().id;
request.output_format.container = cartesiapp::tts::container::WAV;
request.output_format.sample_rate = cartesiapp::sample_rate::SR_44100;

auto audio = tts.bytes(request); // std::vector<uint8_t>
```

See [`samples/tts-bytes/main.cpp`](samples/tts-bytes/main.cpp).

### Text-to-Speech (SSE)

```cpp
cartesiapp::TtsGenerationRequest request;
request.transcript = "Streamed over server-sent events.";
request.voice.id = voiceId;

tts.sse(request, [](const cartesiapp::TtsStreamEvent& event) {
    if (event.type == "chunk") writeAudio(event.audio);
});
```

See [`samples/tts-sse/main.cpp`](samples/tts-sse/main.cpp).

### Text-to-Speech (WebSocket)

```cpp
cartesiapp::TtsRealtimeClient client(apiKey);
client.setOnEvent([](const cartesiapp::TtsStreamEvent& event) {
    if (event.type == "chunk") writeAudio(event.audio);
});
client.connect();

cartesiapp::TtsGenerationRequest request;
request.transcript = "Your text here";
request.voice.id = "voice-id";
request.context_id = "context-1";
client.sendGeneration(request);
```

See [`samples/tts-streaming/main.cpp`](samples/tts-streaming/main.cpp).

### Speech-to-Text (batch)

```cpp
cartesiapp::SttRestClient stt(apiKey);
auto result = stt.transcribeFileTyped("audio.mp3", {});

std::cout << result.text << " (" << result.duration << "s)\n";
for (const auto& word : result.words) {
    std::cout << word.word << " [" << word.start << "-" << word.end << "s]\n";
}
```

See [`samples/stt-file/main.cpp`](samples/stt-file/main.cpp).

### Speech-to-Text (manual WebSocket)

```cpp
cartesiapp::SttRealtimeClient client(apiKey);
client.setOnTranscript([](const cartesiapp::SttTranscriptEvent& event) {
    std::cout << (event.is_final ? "[final] " : "[partial] ") << event.text << "\n";
});

cartesiapp::SttRealtimeConfig config;
config.sample_rate = cartesiapp::sample_rate::SR_16000;
client.connect(config);

client.sendAudio(audioChunk);
client.sendFinalize(); // caller decides when to finalize
```

See [`samples/stt-streaming/main.cpp`](samples/stt-streaming/main.cpp).

### Speech-to-Text (auto turn detection)

```cpp
cartesiapp::SttTurnsRealtimeClient client(apiKey);
client.setOnTurnEvent([](const cartesiapp::SttTurnEvent& event) {
    if (event.type == "turn.end") std::cout << *event.transcript << "\n";
});

cartesiapp::SttTurnsConfig config;
config.model = cartesiapp::stt::models::INK_2;
config.sample_rate = cartesiapp::sample_rate::SR_16000;
client.connect(config);

client.sendAudio(audioChunk); // the server decides when the turn ends
```

See [`samples/stt-turns-streaming/main.cpp`](samples/stt-turns-streaming/main.cpp).

### Access tokens (client-side auth)

```cpp
cartesiapp::AuthClient auth(apiKey);
cartesiapp::AccessTokenRequest request;
request.grants = cartesiapp::AccessTokenGrants{};
request.grants->tts = true;
request.expires_in = 60;

auto token = auth.createAccessTokenTyped(request).token;
// pass `token` as the `access_token` query parameter from a browser/mobile
// client instead of embedding the long-lived API key
```

See [`samples/access-token/main.cpp`](samples/access-token/main.cpp).

## Error handling

REST and WebSocket protocol-level errors (Cartesia's `{"type":"error", ...}` payload) throw `cartesiapp::CartesiaApiException`, carrying a structured `ApiErrorDetail` (`status_code`, `error_code`, `title`, `message`, `doc_url`, `request_id`). Transport-level failures (DNS, TLS, connection loss) throw `std::runtime_error` from REST calls, or are reported via each streaming client's `setOnTransportError`/`setOnError` callback instead of an exception, since those fire asynchronously off the transport's receive thread.

## Transport layer

TTS/STT clients talk to two small interfaces — `transport::IHttpTransport` and `transport::IWebSocketTransport` — backed by `CurlHttpTransport` and, depending on platform, `LwsWebSocketTransport` (libwebsockets, POSIX) or `WinHttpWebSocketTransport` (WinHTTP, Windows). Every client constructor accepts one of these as an optional argument, so you can inject a fake for testing. See [docs/transport.md](docs/transport.md).

## Project layout

```
lib/cartesiapp/
  include/cartesiapp/
    types.hpp, api_constants.hpp       shared types, constants, CartesiaApiException
    voices_client.hpp                  VoicesClient
    auth_client.hpp                    AuthClient
    tts_client.hpp                     TtsRestClient, TtsRealtimeClient
    stt_client.hpp                     SttRestClient, SttRealtimeClient, SttTurnsRealtimeClient
    transport/                         IHttpTransport, IWebSocketTransport + backends
    cartesiapp.hpp                     aggregator header
  src/                                 client + transport implementations
samples/                               one example per client, each its own CMake target
```

## Running the samples

```bash
export CARTESIA_API_KEY=sk_car_...
cd build/samples
./tts-bytes/CartesiaPP_Sample_TTS_Bytes
./tts-sse/CartesiaPP_Sample_TTS_SSE
./tts-streaming/CartesiaPP_Sample_TTS_Streaming
./stt-file/CartesiaPP_Sample_STT_File
./stt-streaming/CartesiaPP_Sample_STT_Streaming
./stt-turns-streaming/CartesiaPP_Sample_STT_Turns_Streaming
./access-token/CartesiaPP_Sample_Access_Token
```

(`.exe` on Windows, under `build\samples\<name>\<Config>\`.)

## Known limitations

- Voice cloning/upload/update/delete, the Infill API, Datasets, API key management, and Conversational Agents are out of scope for this library (it targets TTS/STT specifically) — Voices support is read-only (list/get).
- No automated test suite yet; the transport interfaces exist partly to make one possible.
- No CMake package config (`find_package(cartesiapp)`) yet — consume via `add_subdirectory` or `FetchContent`.

## License

See [LICENSE](LICENSE) file for details.
